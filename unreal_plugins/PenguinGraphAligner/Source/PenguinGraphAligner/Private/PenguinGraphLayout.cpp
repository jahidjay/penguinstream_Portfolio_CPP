// Copyright (c) PenguinGraphAligner contributors. MIT License.

/*
 * The layout engine. No Slate or editor code lives here: it only reads and writes node positions,
 * so it can be unit-tested on a graph built in memory (see Tests/PenguinGraphLayoutTests.cpp).
 *
 * FLayoutRun::Run() does these steps, in this order:
 *
 *   1. Gather                  Split the input into layout nodes and comment boxes; measure every node.
 *   2. BuildExecIslands        A "chain" (island) starts at an event, function entry, or any exec node with
 *                              no exec input. It grows along exec output wires. Roots are visited in band
 *                              order (RankOf), so a node reachable from two events joins the higher one.
 *      ComputeColumns          Column = longest exec path from the root. Wires that loop back are
 *                              remembered in BackEdges and ignored for layout.
 *   3. AssignValueTrees        Pure nodes (no exec pins) join the chain of the first node they feed and
 *                              hang to its left. Depth = how many steps left of that node.
 *      BuildValuesOnlyIslands  Pure nodes that feed no exec node (and graphs with no exec pins at all,
 *                              such as AnimGraphs) become chains rooted at their "sink" nodes.
 *   4. LayoutIsland            Inside each chain, in local coordinates starting at (0, 0):
 *        PlaceMain             Depth-first: the first exec output stays on the parent's row (straight wire),
 *                              later outputs fan out below. NextFreeY per column prevents overlaps.
 *        PlaceValueTree        Pure inputs go into columns left of their consumer, one column per depth.
 *   5. MatchExistingComments   A comment box that already holds most of a chain's nodes is reused for it.
 *   6. StackAndApply           Chains become bands stacked top to bottom (BeginPlay, Tick, other events,
 *                              custom events, loose chains, values-only chains), then node positions are
 *                              written and WrapInComment sizes or creates each chain's comment box.
 *
 * Words used in this file:
 *   main node   an exec node in a chain (or the sink of a values-only chain); these get columns.
 *   value tree  the pure nodes that feed one main node, laid out to its left.
 *   band        one chain plus its comment box, as a horizontal strip of the graph.
 */

#include "PenguinGraphLayout.h"

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphNode_Comment.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_Event.h"
#include "K2Node_FunctionEntry.h"
#include "Misc/EngineVersionComparison.h"

// UE 5.3 (primary target) takes a bool; 5.4+ takes EAllowShrinking.
#if UE_VERSION_OLDER_THAN(5, 4, 0)
#define PGA_NO_SHRINK false
#else
#define PGA_NO_SHRINK EAllowShrinking::No
#endif

namespace PenguinGraphAligner
{
namespace
{
	// Band order for chains that are not in the settings' priority list.
	constexpr int32 RankFunctionEntry = -1;
	constexpr int32 RankBuiltInEvent = 1000;
	constexpr int32 RankCustomEvent = 2000;
	constexpr int32 RankLooseChain = 3000;
	constexpr int32 RankValuesOnly = 4000;

	bool IsExecPin(const UEdGraphPin* Pin)
	{
		return Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Exec;
	}

	bool HasExecPins(const UEdGraphNode* Node)
	{
		for (const UEdGraphPin* Pin : Node->Pins)
		{
			if (Pin && IsExecPin(Pin))
			{
				return true;
			}
		}
		return false;
	}

	bool HasExecInput(const UEdGraphNode* Node)
	{
		for (const UEdGraphPin* Pin : Node->Pins)
		{
			if (Pin && Pin->Direction == EGPD_Input && IsExecPin(Pin))
			{
				return true;
			}
		}
		return false;
	}

	FString FirstLine(const FText& Text)
	{
		FString Line = Text.ToString();
		int32 NewLine = INDEX_NONE;
		if (Line.FindChar(TEXT('\n'), NewLine))
		{
			Line.LeftInline(NewLine);
		}
		return Line.TrimStartAndEnd();
	}

	struct FNodeInfo
	{
		FVector2D Size = FVector2D::ZeroVector;
		FVector2D OldPos = FVector2D::ZeroVector;
		FVector2D Pos = FVector2D::ZeroVector;
		int32 GraphIndex = 0;
		int32 Island = INDEX_NONE;
		int32 Column = 0;
		UEdGraphNode* Owner = nullptr; // main node whose value tree holds this pure node
		int32 Depth = 0;               // steps left of the owner
		bool bExec = false;
		bool bMain = false;            // exec node, or the sink of a values-only chain
		bool bPlaced = false;
	};

	struct FIsland
	{
		TArray<UEdGraphNode*> Roots;
		TArray<UEdGraphNode*> MainNodes;
		TArray<UEdGraphNode*> AllNodes;
		FString Title;
		int32 Rank = 0;
		int32 Order = 0;
		FBox2D Bounds = FBox2D(ForceInit);
		UEdGraphNode_Comment* Comment = nullptr;
		int32 CommentHits = 0;
	};

	class FLayoutRun
	{
	public:
		explicit FLayoutRun(const FLayoutInput& InInput) : Input(InInput), P(InInput.Params) {}

		FLayoutResult Run()
		{
			Gather();
			if (Info.Num() == 0)
			{
				return Result;
			}
			BuildExecIslands();
			AssignValueTrees();
			BuildValuesOnlyIslands();
			for (int32 Index = 0; Index < Islands.Num(); ++Index)
			{
				LayoutIsland(Index);
			}
			MatchExistingComments();
			StackAndApply();
			return Result;
		}

	private:
		const FLayoutInput& Input;
		const FLayoutParams& P;
		FLayoutResult Result;

		TArray<UEdGraphNode*> Order;                 // layout nodes in graph order
		TMap<UEdGraphNode*, FNodeInfo> Info;
		TArray<UEdGraphNode_Comment*> Comments;
		TArray<FIsland> Islands;
		TSet<TPair<UEdGraphNode*, UEdGraphNode*>> BackEdges;

		bool InScope(const UEdGraphNode* Node) const { return Node && Info.Contains(Node); }

		float PinY(const UEdGraphPin* Pin) const
		{
			return Input.GetPinOffsetY ? Input.GetPinOffsetY(Pin) : EstimatePinOffsetY(Pin);
		}

		// ---------------------------------------------------------------- gather

		void Gather()
		{
			TSet<UEdGraphNode*> Wanted(Input.Nodes);
			int32 GraphIndex = 0;
			for (UEdGraphNode* Node : Input.Graph->Nodes)
			{
				++GraphIndex;
				if (!Node || !Wanted.Contains(Node))
				{
					continue;
				}
				if (UEdGraphNode_Comment* Comment = Cast<UEdGraphNode_Comment>(Node))
				{
					Comments.Add(Comment);
					continue;
				}
				FNodeInfo& NodeInfo = Info.Add(Node);
				NodeInfo.GraphIndex = GraphIndex;
				NodeInfo.bExec = HasExecPins(Node);
				NodeInfo.OldPos = FVector2D(Node->NodePosX, Node->NodePosY);
				FVector2D Size = Input.GetNodeSize ? Input.GetNodeSize(Node) : EstimateNodeSize(Node);
				NodeInfo.Size = FVector2D(FMath::Max(Size.X, 32.0), FMath::Max(Size.Y, 24.0));
				Order.Add(Node);
			}
		}

		template <typename FuncType>
		void ForEachExecTarget(UEdGraphNode* Node, FuncType&& Func) const
		{
			for (UEdGraphPin* Pin : Node->Pins)
			{
				if (!Pin || Pin->Direction != EGPD_Output || !IsExecPin(Pin))
				{
					continue;
				}
				for (UEdGraphPin* Linked : Pin->LinkedTo)
				{
					UEdGraphNode* Target = Linked ? Linked->GetOwningNode() : nullptr;
					if (InScope(Target) && Target != Node)
					{
						Func(Target, Pin, Linked);
					}
				}
			}
		}

		template <typename FuncType>
		void ForEachValueSource(UEdGraphNode* Node, FuncType&& Func) const
		{
			for (UEdGraphPin* Pin : Node->Pins)
			{
				if (!Pin || Pin->Direction != EGPD_Input || IsExecPin(Pin))
				{
					continue;
				}
				for (UEdGraphPin* Linked : Pin->LinkedTo)
				{
					UEdGraphNode* Source = Linked ? Linked->GetOwningNode() : nullptr;
					if (InScope(Source) && Source != Node)
					{
						Func(Source, Pin, Linked);
					}
				}
			}
		}

		bool HasExecSourceInScope(UEdGraphNode* Node) const
		{
			for (UEdGraphPin* Pin : Node->Pins)
			{
				if (!Pin || Pin->Direction != EGPD_Input || !IsExecPin(Pin))
				{
					continue;
				}
				for (UEdGraphPin* Linked : Pin->LinkedTo)
				{
					if (Linked && InScope(Linked->GetOwningNode()))
					{
						return true;
					}
				}
			}
			return false;
		}

		// ---------------------------------------------------------------- chains

		int32 RankOf(UEdGraphNode* Root) const
		{
			if (UK2Node_Event* Event = Cast<UK2Node_Event>(Root))
			{
				const UK2Node_CustomEvent* Custom = Cast<UK2Node_CustomEvent>(Event);
				const FName Name = Custom ? Custom->CustomFunctionName : Event->EventReference.GetMemberName();
				const int32 Priority = P.EventPriority.IndexOfByKey(Name);
				if (Priority != INDEX_NONE)
				{
					return Priority;
				}
				return Custom ? RankCustomEvent : RankBuiltInEvent;
			}
			if (Root->IsA<UK2Node_FunctionEntry>())
			{
				return RankFunctionEntry;
			}
			// Input actions, timelines' owners and other entry-like nodes have no exec input at all.
			return HasExecInput(Root) ? RankLooseChain : RankBuiltInEvent;
		}

		void BuildExecIslands()
		{
			TArray<UEdGraphNode*> Roots;
			for (UEdGraphNode* Node : Order)
			{
				const FNodeInfo& NodeInfo = Info[Node];
				if (!NodeInfo.bExec)
				{
					continue;
				}
				if (Node->IsA<UK2Node_Event>() || Node->IsA<UK2Node_FunctionEntry>() || !HasExecSourceInScope(Node))
				{
					Roots.Add(Node);
				}
			}

			Roots.StableSort([this](UEdGraphNode& A, UEdGraphNode& B)
			{
				const int32 RankA = RankOf(&A);
				const int32 RankB = RankOf(&B);
				return RankA != RankB ? RankA < RankB : Info[&A].GraphIndex < Info[&B].GraphIndex;
			});

			for (UEdGraphNode* Root : Roots)
			{
				if (Info[Root].Island == INDEX_NONE)
				{
					GrowExecIsland(Root, RankOf(Root));
				}
			}

			// Exec loops with no entry point: start a chain at the first node left over.
			for (UEdGraphNode* Node : Order)
			{
				const FNodeInfo& NodeInfo = Info[Node];
				if (NodeInfo.bExec && NodeInfo.Island == INDEX_NONE)
				{
					GrowExecIsland(Node, RankLooseChain);
				}
			}
		}

		void GrowExecIsland(UEdGraphNode* Root, int32 Rank)
		{
			const int32 IslandIndex = Islands.AddDefaulted();
			FIsland& Island = Islands[IslandIndex];
			Island.Roots.Add(Root);
			Island.Rank = Rank;
			Island.Order = Info[Root].GraphIndex;
			Island.Title = FirstLine(Root->GetNodeTitle(ENodeTitleType::ListView));

			TArray<UEdGraphNode*> Queue;
			Queue.Add(Root);
			Info[Root].Island = IslandIndex;
			for (int32 Head = 0; Head < Queue.Num(); ++Head)
			{
				UEdGraphNode* Node = Queue[Head];
				Islands[IslandIndex].MainNodes.Add(Node);
				Info[Node].bMain = true;
				ForEachExecTarget(Node, [&](UEdGraphNode* Target, UEdGraphPin*, UEdGraphPin*)
				{
					FNodeInfo& TargetInfo = Info[Target];
					if (TargetInfo.bExec && TargetInfo.Island == INDEX_NONE)
					{
						TargetInfo.Island = IslandIndex;
						Queue.Add(Target);
					}
				});
			}
			ComputeColumns(IslandIndex);
		}

		/** Longest-path columns along exec wires, ignoring wires that loop back. */
		void ComputeColumns(int32 IslandIndex)
		{
			FIsland& Island = Islands[IslandIndex];
			TMap<UEdGraphNode*, uint8> State; // 0 new, 1 on stack, 2 done
			TArray<UEdGraphNode*> PostOrder;

			struct FFrame { UEdGraphNode* Node; TArray<UEdGraphNode*> Targets; int32 Next; };
			auto MakeFrame = [&](UEdGraphNode* Node)
			{
				FFrame Frame{ Node, {}, 0 };
				ForEachExecTarget(Node, [&](UEdGraphNode* Target, UEdGraphPin*, UEdGraphPin*)
				{
					if (Info[Target].Island == IslandIndex)
					{
						Frame.Targets.Add(Target);
					}
				});
				return Frame;
			};

			for (UEdGraphNode* Start : Island.MainNodes)
			{
				if (State.FindRef(Start) != 0)
				{
					continue;
				}
				TArray<FFrame> Stack;
				Stack.Add(MakeFrame(Start));
				State.Add(Start, 1);
				while (Stack.Num() > 0)
				{
					FFrame& Top = Stack.Last();
					if (Top.Next < Top.Targets.Num())
					{
						UEdGraphNode* Target = Top.Targets[Top.Next++];
						const uint8 TargetState = State.FindRef(Target);
						if (TargetState == 1)
						{
							BackEdges.Add(TPair<UEdGraphNode*, UEdGraphNode*>(Top.Node, Target));
						}
						else if (TargetState == 0)
						{
							State.Add(Target, 1);
							FFrame NewFrame = MakeFrame(Target);
							Stack.Add(MoveTemp(NewFrame));
						}
					}
					else
					{
						State.Add(Top.Node, 2);
						PostOrder.Add(Top.Node);
						Stack.Pop(PGA_NO_SHRINK);
					}
				}
			}

			for (int32 Index = PostOrder.Num() - 1; Index >= 0; --Index)
			{
				UEdGraphNode* Node = PostOrder[Index];
				const int32 Column = Info[Node].Column;
				ForEachExecTarget(Node, [&](UEdGraphNode* Target, UEdGraphPin*, UEdGraphPin*)
				{
					FNodeInfo& TargetInfo = Info[Target];
					if (TargetInfo.Island == IslandIndex && !BackEdges.Contains(TPair<UEdGraphNode*, UEdGraphNode*>(Node, Target)))
					{
						TargetInfo.Column = FMath::Max(TargetInfo.Column, Column + 1);
					}
				});
			}
		}

		// ---------------------------------------------------------------- value (pure) trees

		/** Breadth-first from a main node through its data inputs; claims pure nodes nobody owns yet. */
		void ClaimValueTree(UEdGraphNode* MainNode, int32 IslandIndex)
		{
			TArray<UEdGraphNode*> Queue;
			Queue.Add(MainNode);
			for (int32 Head = 0; Head < Queue.Num(); ++Head)
			{
				UEdGraphNode* Consumer = Queue[Head];
				const int32 ConsumerDepth = Consumer == MainNode ? 0 : Info[Consumer].Depth;
				ForEachValueSource(Consumer, [&](UEdGraphNode* Source, UEdGraphPin*, UEdGraphPin*)
				{
					FNodeInfo& SourceInfo = Info[Source];
					if (SourceInfo.bMain || SourceInfo.bExec || SourceInfo.Owner != nullptr)
					{
						return;
					}
					SourceInfo.Owner = MainNode;
					SourceInfo.Depth = ConsumerDepth + 1;
					SourceInfo.Island = IslandIndex;
					Islands[IslandIndex].AllNodes.Add(Source);
					Queue.Add(Source);
				});
			}
		}

		void AssignValueTrees()
		{
			for (int32 IslandIndex = 0; IslandIndex < Islands.Num(); ++IslandIndex)
			{
				TArray<UEdGraphNode*> MainNodes = Islands[IslandIndex].MainNodes;
				MainNodes.StableSort([this](UEdGraphNode& A, UEdGraphNode& B) { return Info[&A].Column < Info[&B].Column; });
				for (UEdGraphNode* MainNode : MainNodes)
				{
					Islands[IslandIndex].AllNodes.Add(MainNode);
					ClaimValueTree(MainNode, IslandIndex);
				}
			}
		}

		/** Pure nodes that feed no exec node (and whole non-Blueprint graphs) become chains of their own. */
		void BuildValuesOnlyIslands()
		{
			TArray<UEdGraphNode*> Loose;
			for (UEdGraphNode* Node : Order)
			{
				if (Info[Node].Island == INDEX_NONE)
				{
					Loose.Add(Node);
				}
			}

			TSet<UEdGraphNode*> Seen;
			for (UEdGraphNode* Start : Loose)
			{
				if (Seen.Contains(Start))
				{
					continue;
				}

				// Connected component over data wires among loose nodes.
				TArray<UEdGraphNode*> Component;
				Component.Add(Start);
				Seen.Add(Start);
				for (int32 Head = 0; Head < Component.Num(); ++Head)
				{
					for (UEdGraphPin* Pin : Component[Head]->Pins)
					{
						if (!Pin)
						{
							continue;
						}
						for (UEdGraphPin* Linked : Pin->LinkedTo)
						{
							UEdGraphNode* Other = Linked ? Linked->GetOwningNode() : nullptr;
							if (InScope(Other) && Info[Other].Island == INDEX_NONE && !Seen.Contains(Other))
							{
								Seen.Add(Other);
								Component.Add(Other);
							}
						}
					}
				}

				// Sinks: nodes whose outputs feed nothing else in the component.
				TSet<UEdGraphNode*> ComponentSet(Component);
				TArray<UEdGraphNode*> Sinks;
				for (UEdGraphNode* Node : Component)
				{
					bool bFeedsComponent = false;
					for (UEdGraphPin* Pin : Node->Pins)
					{
						if (Pin && Pin->Direction == EGPD_Output)
						{
							for (UEdGraphPin* Linked : Pin->LinkedTo)
							{
								if (Linked && ComponentSet.Contains(Linked->GetOwningNode()))
								{
									bFeedsComponent = true;
								}
							}
						}
					}
					if (!bFeedsComponent)
					{
						Sinks.Add(Node);
					}
				}
				if (Sinks.Num() == 0)
				{
					Sinks.Add(Component[0]);
				}

				const int32 IslandIndex = Islands.AddDefaulted();
				FIsland& Island = Islands[IslandIndex];
				Island.Roots = Sinks;
				Island.Rank = RankValuesOnly;
				Island.Order = Info[Sinks[0]].GraphIndex;
				Island.Title = FirstLine(Sinks[0]->GetNodeTitle(ENodeTitleType::ListView));

				for (UEdGraphNode* Sink : Sinks)
				{
					FNodeInfo& SinkInfo = Info[Sink];
					SinkInfo.bMain = true;
					SinkInfo.Island = IslandIndex;
					SinkInfo.Column = 0;
					Islands[IslandIndex].MainNodes.Add(Sink);
				}
				for (UEdGraphNode* Sink : Sinks)
				{
					Islands[IslandIndex].AllNodes.Add(Sink);
					ClaimValueTree(Sink, IslandIndex);
				}
				// Anything in a cycle the sinks could not reach.
				for (UEdGraphNode* Node : Component)
				{
					FNodeInfo& NodeInfo = Info[Node];
					if (!NodeInfo.bMain && NodeInfo.Owner == nullptr)
					{
						NodeInfo.bMain = true;
						NodeInfo.Island = IslandIndex;
						Islands[IslandIndex].MainNodes.Add(Node);
						Islands[IslandIndex].AllNodes.Add(Node);
					}
				}
			}
		}

		// ---------------------------------------------------------------- layout inside a chain

		struct FIslandLayout
		{
			TMap<UEdGraphNode*, TArray<float>> DepthWidths; // per main node, index = depth
			TMap<int32, float> ColumnWidth;
			TMap<int32, float> ColumnValueWidth;
			TMap<int32, float> ColumnX;
			TMap<int32, float> NextFreeY;
		};

		float ValueTreeWidth(const TArray<float>& Widths) const
		{
			float Width = 0.f;
			for (int32 Depth = 1; Depth < Widths.Num(); ++Depth)
			{
				Width += Widths[Depth] + P.NodeGap;
			}
			return Width;
		}

		void LayoutIsland(int32 IslandIndex)
		{
			FIsland& Island = Islands[IslandIndex];
			FIslandLayout L;
			int32 MaxColumn = 0;

			for (UEdGraphNode* MainNode : Island.MainNodes)
			{
				L.DepthWidths.Add(MainNode).Add(0.f);
			}
			for (UEdGraphNode* Node : Island.AllNodes)
			{
				const FNodeInfo& NodeInfo = Info[Node];
				if (NodeInfo.Owner)
				{
					TArray<float>& Widths = L.DepthWidths.FindOrAdd(NodeInfo.Owner);
					if (Widths.Num() <= NodeInfo.Depth)
					{
						Widths.SetNumZeroed(NodeInfo.Depth + 1);
					}
					Widths[NodeInfo.Depth] = FMath::Max(Widths[NodeInfo.Depth], float(NodeInfo.Size.X));
				}
			}
			for (UEdGraphNode* MainNode : Island.MainNodes)
			{
				const FNodeInfo& NodeInfo = Info[MainNode];
				MaxColumn = FMath::Max(MaxColumn, NodeInfo.Column);
				float& Width = L.ColumnWidth.FindOrAdd(NodeInfo.Column);
				Width = FMath::Max(Width, float(NodeInfo.Size.X));
				float& ValueWidth = L.ColumnValueWidth.FindOrAdd(NodeInfo.Column);
				ValueWidth = FMath::Max(ValueWidth, ValueTreeWidth(L.DepthWidths[MainNode]));
			}

			float X = 0.f;
			for (int32 Column = 0; Column <= MaxColumn; ++Column)
			{
				X += L.ColumnValueWidth.FindRef(Column);
				L.ColumnX.Add(Column, X);
				X += L.ColumnWidth.FindRef(Column) + P.NodeGap;
			}

			for (UEdGraphNode* Root : Island.Roots)
			{
				if (!Info[Root].bPlaced)
				{
					PlaceMain(Root, L.NextFreeY.FindRef(Info[Root].Column), L, IslandIndex);
				}
			}
			for (UEdGraphNode* MainNode : Island.MainNodes)
			{
				if (!Info[MainNode].bPlaced)
				{
					PlaceMain(MainNode, L.NextFreeY.FindRef(Info[MainNode].Column), L, IslandIndex);
				}
			}

			for (UEdGraphNode* Node : Island.AllNodes)
			{
				const FNodeInfo& NodeInfo = Info[Node];
				Island.Bounds += NodeInfo.Pos;
				Island.Bounds += NodeInfo.Pos + NodeInfo.Size;
			}
		}

		/** Depth-first: first exec output stays on the parent's row, later branches fan out below. */
		void PlaceMain(UEdGraphNode* Node, float DesiredY, FIslandLayout& L, int32 IslandIndex)
		{
			// Explicit stack so very long chains cannot overflow the call stack.
			struct FTask { UEdGraphNode* Node; float DesiredY; };
			TArray<FTask> Stack;
			Stack.Add({ Node, DesiredY });

			while (Stack.Num() > 0)
			{
				const FTask Task = Stack.Pop(PGA_NO_SHRINK);
				FNodeInfo& NodeInfo = Info[Task.Node];
				if (NodeInfo.bPlaced)
				{
					continue;
				}

				const int32 Column = NodeInfo.Column;
				const float Y = FMath::Max(Task.DesiredY, L.NextFreeY.FindRef(Column));
				NodeInfo.Pos = FVector2D(L.ColumnX[Column], Y);
				NodeInfo.bPlaced = true;

				const float ValueBottom = PlaceValueTree(Task.Node, L.DepthWidths[Task.Node]);
				L.NextFreeY.Add(Column, FMath::Max(Y + float(NodeInfo.Size.Y), ValueBottom) + P.NodeGap);

				TArray<FTask> Children;
				ForEachExecTarget(Task.Node, [&](UEdGraphNode* Target, UEdGraphPin* FromPin, UEdGraphPin* ToPin)
				{
					const FNodeInfo& TargetInfo = Info[Target];
					if (TargetInfo.Island != IslandIndex || TargetInfo.bPlaced
						|| BackEdges.Contains(TPair<UEdGraphNode*, UEdGraphNode*>(Task.Node, Target)))
					{
						return;
					}
					const float ChildY = P.bStraightenWires ? Y + PinY(FromPin) - PinY(ToPin) : Y;
					Children.Add({ Target, ChildY });
				});
				// Push in reverse so the first exec output is placed first.
				for (int32 Index = Children.Num() - 1; Index >= 0; --Index)
				{
					Stack.Add(Children[Index]);
				}
			}
		}

		/** Lays the main node's pure inputs out in columns to its left. Returns the lowest bottom edge. */
		float PlaceValueTree(UEdGraphNode* MainNode, const TArray<float>& DepthWidths)
		{
			const FNodeInfo& MainInfo = Info[MainNode];
			float Bottom = MainInfo.Pos.Y + MainInfo.Size.Y;
			if (DepthWidths.Num() <= 1)
			{
				return Bottom;
			}

			TArray<float> DepthX;
			TArray<float> NextY;
			DepthX.SetNumZeroed(DepthWidths.Num());
			NextY.Init(float(MainInfo.Pos.Y), DepthWidths.Num());
			float X = float(MainInfo.Pos.X);
			for (int32 Depth = 1; Depth < DepthWidths.Num(); ++Depth)
			{
				X -= DepthWidths[Depth] + P.NodeGap;
				DepthX[Depth] = X;
			}

			TArray<UEdGraphNode*> Stack;
			Stack.Add(MainNode);
			while (Stack.Num() > 0)
			{
				UEdGraphNode* Consumer = Stack.Pop(PGA_NO_SHRINK);
				const FNodeInfo& ConsumerInfo = Info[Consumer];
				const int32 ConsumerDepth = Consumer == MainNode ? 0 : ConsumerInfo.Depth;

				TArray<UEdGraphNode*> Placed;
				ForEachValueSource(Consumer, [&](UEdGraphNode* Source, UEdGraphPin* ToPin, UEdGraphPin* FromPin)
				{
					FNodeInfo& SourceInfo = Info[Source];
					if (SourceInfo.bPlaced || SourceInfo.Owner != MainNode || SourceInfo.Depth != ConsumerDepth + 1)
					{
						return;
					}
					const int32 Depth = SourceInfo.Depth;
					const float Desired = P.bStraightenWires
						? float(ConsumerInfo.Pos.Y) + PinY(ToPin) - PinY(FromPin)
						: float(ConsumerInfo.Pos.Y);
					const float Y = FMath::Max3(Desired, NextY[Depth], float(MainInfo.Pos.Y));
					// Right-align inside the depth column so the wire into the consumer stays short.
					SourceInfo.Pos = FVector2D(DepthX[Depth] + DepthWidths[Depth] - SourceInfo.Size.X, Y);
					SourceInfo.bPlaced = true;
					NextY[Depth] = Y + float(SourceInfo.Size.Y) + P.NodeGap * 0.5f;
					Bottom = FMath::Max(Bottom, Y + float(SourceInfo.Size.Y));
					Placed.Add(Source);
				});
				for (int32 Index = Placed.Num() - 1; Index >= 0; --Index)
				{
					Stack.Add(Placed[Index]);
				}
			}
			return Bottom;
		}

		// ---------------------------------------------------------------- comments and final placement

		void MatchExistingComments()
		{
			for (UEdGraphNode_Comment* Comment : Comments)
			{
				const FBox2D Rect(FVector2D(Comment->NodePosX, Comment->NodePosY),
					FVector2D(Comment->NodePosX + Comment->NodeWidth, Comment->NodePosY + Comment->NodeHeight));

				TMap<int32, int32> Hits;
				for (const TPair<UEdGraphNode*, FNodeInfo>& Pair : Info)
				{
					if (Pair.Value.Island != INDEX_NONE && Rect.IsInside(Pair.Value.OldPos))
					{
						++Hits.FindOrAdd(Pair.Value.Island);
					}
				}

				int32 BestIsland = INDEX_NONE;
				int32 BestHits = 0;
				for (const TPair<int32, int32>& Hit : Hits)
				{
					if (Hit.Value > BestHits)
					{
						BestIsland = Hit.Key;
						BestHits = Hit.Value;
					}
				}
				if (BestIsland != INDEX_NONE && BestHits > Islands[BestIsland].CommentHits)
				{
					Islands[BestIsland].Comment = Comment;
					Islands[BestIsland].CommentHits = BestHits;
				}
			}
		}

		void StackAndApply()
		{
			// Bands start where the laid-out nodes started (top-left of their old bounds).
			FVector2D Origin(TNumericLimits<double>::Max(), TNumericLimits<double>::Max());
			for (const TPair<UEdGraphNode*, FNodeInfo>& Pair : Info)
			{
				Origin.X = FMath::Min(Origin.X, Pair.Value.OldPos.X);
				Origin.Y = FMath::Min(Origin.Y, Pair.Value.OldPos.Y);
			}
			for (UEdGraphNode_Comment* Comment : Comments)
			{
				for (const FIsland& Island : Islands)
				{
					if (Island.Comment == Comment)
					{
						Origin.X = FMath::Min(Origin.X, double(Comment->NodePosX));
						Origin.Y = FMath::Min(Origin.Y, double(Comment->NodePosY));
					}
				}
			}

			TArray<int32> BandOrder;
			for (int32 Index = 0; Index < Islands.Num(); ++Index)
			{
				BandOrder.Add(Index);
			}
			BandOrder.StableSort([this](int32 A, int32 B)
			{
				const FIsland& IA = Islands[A];
				const FIsland& IB = Islands[B];
				return IA.Rank != IB.Rank ? IA.Rank < IB.Rank : IA.Order < IB.Order;
			});

			double CursorY = Origin.Y;
			for (int32 IslandIndex : BandOrder)
			{
				FIsland& Island = Islands[IslandIndex];
				if (!Island.Bounds.bIsValid)
				{
					continue;
				}
				const bool bWrap = Island.Comment != nullptr || P.bAddCommentBoxes;
				const double PadSide = bWrap ? P.CommentPadding : 0.0;
				const double PadTop = bWrap ? P.CommentPadding + P.CommentHeaderHeight : 0.0;
				const FVector2D Offset(Origin.X + PadSide - Island.Bounds.Min.X, CursorY + PadTop - Island.Bounds.Min.Y);

				for (UEdGraphNode* Node : Island.AllNodes)
				{
					const FVector2D NewPos = Info[Node].Pos + Offset;
					const int32 NewX = FMath::RoundToInt(NewPos.X);
					const int32 NewY = FMath::RoundToInt(NewPos.Y);
					if (Node->NodePosX != NewX || Node->NodePosY != NewY)
					{
						Node->Modify();
						Node->NodePosX = NewX;
						Node->NodePosY = NewY;
						++Result.NumNodesMoved;
					}
				}

				const FVector2D Size = Island.Bounds.GetSize();
				const double BandHeight = PadTop + Size.Y + PadSide;
				if (bWrap)
				{
					WrapInComment(Island, FVector2D(Origin.X, CursorY), FVector2D(Size.X + PadSide * 2.0, BandHeight));
				}
				CursorY += BandHeight + P.BandGap;
				++Result.NumChains;
			}
		}

		void WrapInComment(FIsland& Island, const FVector2D& TopLeft, const FVector2D& Size)
		{
			UEdGraphNode_Comment* Comment = Island.Comment;
			if (!Comment)
			{
				Input.Graph->Modify();
				FGraphNodeCreator<UEdGraphNode_Comment> Creator(*Input.Graph);
				Comment = Creator.CreateNode(false);
				Creator.Finalize();
				Comment->NodeComment = Island.Title;
				Comment->CommentColor = P.CommentColor;
				++Result.NumCommentsCreated;
			}
			else
			{
				Comment->Modify();
				++Result.NumCommentsUpdated;
			}

			Comment->NodePosX = FMath::RoundToInt(TopLeft.X);
			Comment->NodePosY = FMath::RoundToInt(TopLeft.Y);
			Comment->NodeWidth = FMath::RoundToInt(Size.X);
			Comment->NodeHeight = FMath::RoundToInt(Size.Y);

			if (P.bShowCommentBubble)
			{
				// Same fields the Details panel's "Show Bubble When Zoomed" and "Color Bubble" set.
				Comment->bCommentBubbleVisible_InDetailsPanel = true;
				Comment->bColorCommentBubble = true;
				Comment->bCommentBubbleVisible = true;
				Comment->bCommentBubblePinned = true;
			}
		}
	};
}

FLayoutResult RunLayout(const FLayoutInput& Input)
{
	if (!Input.Graph || Input.Nodes.Num() == 0)
	{
		return FLayoutResult();
	}
	FLayoutRun Run(Input);
	return Run.Run();
}

FVector2D EstimateNodeSize(const UEdGraphNode* Node)
{
	if (Node->NodeWidth > 0 && Node->NodeHeight > 0)
	{
		return FVector2D(Node->NodeWidth, Node->NodeHeight);
	}

	int32 Inputs = 0;
	int32 Outputs = 0;
	for (const UEdGraphPin* Pin : Node->Pins)
	{
		if (Pin && !Pin->bHidden)
		{
			(Pin->Direction == EGPD_Input ? Inputs : Outputs)++;
		}
	}
	const FString Title = FirstLine(Node->GetNodeTitle(ENodeTitleType::FullTitle));
	const double Width = FMath::Max(140.0, Title.Len() * 7.5 + 64.0);
	const double Height = 40.0 + 24.0 * FMath::Max(1, FMath::Max(Inputs, Outputs));
	return FVector2D(Width, Height);
}

float EstimatePinOffsetY(const UEdGraphPin* Pin)
{
	const UEdGraphNode* Node = Pin->GetOwningNode();
	int32 Row = 0;
	for (const UEdGraphPin* Other : Node->Pins)
	{
		if (Other == Pin)
		{
			break;
		}
		// Event delegate pins are drawn in the title bar, not in a pin row.
		if (Other && !Other->bHidden && Other->Direction == Pin->Direction
			&& Other->PinType.PinCategory != UEdGraphSchema_K2::PC_Delegate)
		{
			++Row;
		}
	}
	return 44.f + 24.f * Row;
}
}
