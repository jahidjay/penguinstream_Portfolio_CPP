// Copyright (c) PenguinGraphAligner contributors. MIT License.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PenguinGraphLayout.h"

#include "EdGraph/EdGraph.h"
#include "EdGraphNode_Comment.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "GameFramework/Actor.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_Event.h"
#include "K2Node_IfThenElse.h"
#include "Kismet/KismetStringLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/Package.h"

namespace PenguinGraphAlignerTests
{
	using namespace PenguinGraphAligner;

	FBox2D NodeRect(const UEdGraphNode* Node)
	{
		const FVector2D Size = Cast<UEdGraphNode_Comment>(Node)
			? FVector2D(Node->NodeWidth, Node->NodeHeight)
			: EstimateNodeSize(Node);
		const FVector2D Pos(Node->NodePosX, Node->NodePosY);
		return FBox2D(Pos, Pos + Size);
	}

	UK2Node_CallFunction* AddCall(UEdGraph* Graph, UClass* Class, FName Function)
	{
		FGraphNodeCreator<UK2Node_CallFunction> Creator(*Graph);
		UK2Node_CallFunction* Node = Creator.CreateNode(false);
		Node->SetFromFunction(Class->FindFunctionByName(Function));
		Creator.Finalize();
		return Node;
	}

	UK2Node_Event* FindEvent(UEdGraph* Graph, FName MemberName)
	{
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			UK2Node_Event* Event = Cast<UK2Node_Event>(Node);
			if (Event && !Event->IsA<UK2Node_CustomEvent>() && Event->EventReference.GetMemberName() == MemberName)
			{
				return Event;
			}
		}
		return nullptr;
	}

	/** Shared assertions: no two nodes overlap, no two comment boxes overlap, every node is inside a box. */
	void CheckNoOverlapsAndWrapped(FAutomationTestBase& Test, UEdGraph* Graph)
	{
		TArray<UEdGraphNode*> Regular;
		TArray<UEdGraphNode*> Comments;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			(Cast<UEdGraphNode_Comment>(Node) ? Comments : Regular).Add(Node);
		}
		for (const TArray<UEdGraphNode*>* Set : { &Regular, &Comments })
		{
			for (int32 A = 0; A < Set->Num(); ++A)
			{
				for (int32 B = A + 1; B < Set->Num(); ++B)
				{
					if (NodeRect((*Set)[A]).Intersect(NodeRect((*Set)[B])))
					{
						Test.AddError(FString::Printf(TEXT("Overlap: %s and %s"), *(*Set)[A]->GetName(), *(*Set)[B]->GetName()));
					}
				}
			}
		}
		for (UEdGraphNode* Node : Regular)
		{
			const FBox2D Rect = NodeRect(Node);
			const bool bWrapped = Comments.ContainsByPredicate([&](const UEdGraphNode* Comment) { return NodeRect(Comment).IsInside(Rect); });
			if (!bWrapped)
			{
				Test.AddError(FString::Printf(TEXT("%s is not inside a comment box"), *Node->GetName()));
			}
		}
	}

	UBlueprint* MakeTestBlueprint()
	{
		return FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), GetTransientPackage(),
			MakeUniqueObjectName(GetTransientPackage(), UBlueprint::StaticClass(), TEXT("BP_PenguinLayoutTest")),
			BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
	}

	FLayoutInput MakeInput(UEdGraph* Graph)
	{
		FLayoutInput Input;
		Input.Graph = Graph;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			Input.Nodes.Add(Node);
		}
		Input.Params.EventPriority = { TEXT("ReceiveBeginPlay"), TEXT("ReceiveTick") };
		return Input;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPenguinGraphLayoutEventGraphTest, "PenguinGraphAligner.Layout.test_layout_event_graph_chains_banded_wrapped_without_overlaps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPenguinGraphLayoutEventGraphTest::RunTest(const FString& Parameters)
{
	using namespace PenguinGraphAlignerTests;

	// ---- Arrange: a transient Actor Blueprint with four chains piled on one spot.
	UBlueprint* Blueprint = MakeTestBlueprint();
	UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(Blueprint);
	if (!TestNotNull(TEXT("Event graph"), Graph))
	{
		return false;
	}
	const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();

	UK2Node_Event* BeginPlay = FindEvent(Graph, TEXT("ReceiveBeginPlay"));
	UK2Node_Event* Tick = FindEvent(Graph, TEXT("ReceiveTick"));
	if (!TestNotNull(TEXT("BeginPlay node"), BeginPlay) || !TestNotNull(TEXT("Tick node"), Tick))
	{
		return false;
	}

	// BeginPlay -> Print -> Print, with a pure IntToString feeding the first Print.
	UK2Node_CallFunction* PrintA = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	UK2Node_CallFunction* PrintB = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	UK2Node_CallFunction* ToString = AddCall(Graph, UKismetStringLibrary::StaticClass(), TEXT("Conv_IntToString"));
	TestTrue(TEXT("BeginPlay -> PrintA"), Schema->TryCreateConnection(BeginPlay->FindPinChecked(UEdGraphSchema_K2::PN_Then), PrintA->GetExecPin()));
	TestTrue(TEXT("PrintA -> PrintB"), Schema->TryCreateConnection(PrintA->GetThenPin(), PrintB->GetExecPin()));
	TestTrue(TEXT("ToString -> PrintA.InString"), Schema->TryCreateConnection(ToString->GetReturnValuePin(), PrintA->FindPinChecked(TEXT("InString"))));

	// A custom event chain, and Tick driving a Print.
	FGraphNodeCreator<UK2Node_CustomEvent> EventCreator(*Graph);
	UK2Node_CustomEvent* Custom = EventCreator.CreateNode(false);
	Custom->CustomFunctionName = TEXT("MyCustomEvent");
	EventCreator.Finalize();
	UK2Node_CallFunction* PrintC = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	TestTrue(TEXT("Custom -> PrintC"), Schema->TryCreateConnection(Custom->FindPinChecked(UEdGraphSchema_K2::PN_Then), PrintC->GetExecPin()));
	UK2Node_CallFunction* PrintD = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	TestTrue(TEXT("Tick -> PrintD"), Schema->TryCreateConnection(Tick->FindPinChecked(UEdGraphSchema_K2::PN_Then), PrintD->GetExecPin()));

	// Pile everything on one spot so overlaps would show.
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		Node->NodePosX = 0;
		Node->NodePosY = 0;
	}

	// ---- Act
	const FLayoutResult First = RunLayout(MakeInput(Graph));
	const FLayoutResult Second = RunLayout(MakeInput(Graph)); // must be a no-op

	// ---- Assert
	TestTrue(TEXT("Chains found"), First.NumChains >= 4);
	TestTrue(TEXT("Comment boxes created"), First.NumCommentsCreated == First.NumChains);

	CheckNoOverlapsAndWrapped(*this, Graph);

	TArray<UEdGraphNode_Comment*> Comments;
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		if (UEdGraphNode_Comment* Comment = Cast<UEdGraphNode_Comment>(Node))
		{
			Comments.Add(Comment);
		}
	}

	// Titles, bubbles and band order: BeginPlay on top, then Tick.
	const UEdGraphNode_Comment* BeginPlayComment = nullptr;
	const UEdGraphNode_Comment* TickComment = nullptr;
	const UEdGraphNode_Comment* CustomComment = nullptr;
	for (const UEdGraphNode_Comment* Comment : Comments)
	{
		TestTrue(TEXT("Bubble visible when zoomed"), Comment->bCommentBubbleVisible_InDetailsPanel != 0);
		TestTrue(TEXT("Bubble coloured"), Comment->bColorCommentBubble != 0);
		if (Comment->NodeComment == TEXT("Event BeginPlay")) { BeginPlayComment = Comment; }
		if (Comment->NodeComment == TEXT("Event Tick")) { TickComment = Comment; }
		if (Comment->NodeComment == TEXT("MyCustomEvent")) { CustomComment = Comment; }
	}
	if (TestNotNull(TEXT("'Event BeginPlay' comment"), BeginPlayComment) && TestNotNull(TEXT("'Event Tick' comment"), TickComment))
	{
		for (const UEdGraphNode_Comment* Comment : Comments)
		{
			TestTrue(TEXT("BeginPlay band is on top"), BeginPlayComment->NodePosY <= Comment->NodePosY);
		}
		TestTrue(TEXT("Tick band is second"), TickComment->NodePosY > BeginPlayComment->NodePosY);
	}
	TestNotNull(TEXT("'MyCustomEvent' comment"), CustomComment);

	// Straight exec wire, pure node left of its consumer, chain reads left to right.
	TestEqual(TEXT("BeginPlay -> PrintA wire is straight"), PrintA->NodePosY, BeginPlay->NodePosY);
	TestTrue(TEXT("PrintB right of PrintA"), PrintB->NodePosX > PrintA->NodePosX);
	TestTrue(TEXT("ToString left of PrintA"), NodeRect(ToString).Max.X <= PrintA->NodePosX);
	TestTrue(TEXT("ToString right of BeginPlay"), ToString->NodePosX >= NodeRect(BeginPlay).Max.X);

	// Running again reuses the comment boxes and moves nothing.
	TestEqual(TEXT("Second run adds no comment boxes"), Second.NumCommentsCreated, 0);
	TestEqual(TEXT("Second run moves no nodes"), Second.NumNodesMoved, 0);

	// ---- Clean up the transient Blueprint.
	Blueprint->MarkAsGarbage();
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPenguinGraphLayoutEdgeCasesTest, "PenguinGraphAligner.Layout.test_layout_branch_loop_shared_pure_and_loose_nodes_laid_out_without_overlaps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPenguinGraphLayoutEdgeCasesTest::RunTest(const FString& Parameters)
{
	using namespace PenguinGraphAlignerTests;

	// ---- Arrange
	UBlueprint* Blueprint = MakeTestBlueprint();
	UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(Blueprint);
	const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
	UK2Node_Event* BeginPlay = FindEvent(Graph, TEXT("ReceiveBeginPlay"));
	if (!TestNotNull(TEXT("Event graph"), Graph) || !TestNotNull(TEXT("BeginPlay node"), BeginPlay))
	{
		return false;
	}

	// BeginPlay -> Branch; True -> PrintT, False -> PrintF.
	FGraphNodeCreator<UK2Node_IfThenElse> BranchCreator(*Graph);
	UK2Node_IfThenElse* Branch = BranchCreator.CreateNode(false);
	BranchCreator.Finalize();
	UK2Node_CallFunction* PrintT = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	UK2Node_CallFunction* PrintF = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	TestTrue(TEXT("BeginPlay -> Branch"), Schema->TryCreateConnection(BeginPlay->FindPinChecked(UEdGraphSchema_K2::PN_Then), Branch->GetExecPin()));
	TestTrue(TEXT("True -> PrintT"), Schema->TryCreateConnection(Branch->GetThenPin(), PrintT->GetExecPin()));
	TestTrue(TEXT("False -> PrintF"), Schema->TryCreateConnection(Branch->GetElsePin(), PrintF->GetExecPin()));

	// One pure node feeding both prints.
	UK2Node_CallFunction* Shared = AddCall(Graph, UKismetStringLibrary::StaticClass(), TEXT("Conv_IntToString"));
	TestTrue(TEXT("Shared -> PrintT"), Schema->TryCreateConnection(Shared->GetReturnValuePin(), PrintT->FindPinChecked(TEXT("InString"))));
	TestTrue(TEXT("Shared -> PrintF"), Schema->TryCreateConnection(Shared->GetReturnValuePin(), PrintF->FindPinChecked(TEXT("InString"))));

	// Exec loop with no entry event: LoopA -> LoopB -> LoopA.
	UK2Node_CallFunction* LoopA = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	UK2Node_CallFunction* LoopB = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));
	TestTrue(TEXT("LoopA -> LoopB"), Schema->TryCreateConnection(LoopA->GetThenPin(), LoopB->GetExecPin()));
	TestTrue(TEXT("LoopB -> LoopA"), Schema->TryCreateConnection(LoopB->GetThenPin(), LoopA->GetExecPin()));

	// A loose pure node and a loose exec node.
	UK2Node_CallFunction* LoosePure = AddCall(Graph, UKismetStringLibrary::StaticClass(), TEXT("Conv_IntToString"));
	UK2Node_CallFunction* LooseExec = AddCall(Graph, UKismetSystemLibrary::StaticClass(), TEXT("PrintString"));

	for (UEdGraphNode* Node : Graph->Nodes)
	{
		Node->NodePosX = 0;
		Node->NodePosY = 0;
	}

	// ---- Act
	const FLayoutResult First = RunLayout(MakeInput(Graph));
	const FLayoutResult Second = RunLayout(MakeInput(Graph));

	// ---- Assert
	CheckNoOverlapsAndWrapped(*this, Graph);
	TestTrue(TEXT("True branch stays on Branch's row side (right of Branch)"), PrintT->NodePosX > Branch->NodePosX);
	TestTrue(TEXT("False branch fans out below the True branch"), PrintF->NodePosY > PrintT->NodePosY);
	TestTrue(TEXT("Shared pure node sits left of its first consumer"), NodeRect(Shared).Max.X <= PrintT->NodePosX);
	TestTrue(TEXT("Loop nodes are in one band (same comment)"), FMath::Abs(LoopA->NodePosY - LoopB->NodePosY) < 200);
	TestTrue(TEXT("Loose nodes were placed"), LoosePure->NodePosX != 0 || LoosePure->NodePosY != 0 || LooseExec->NodePosX != 0 || LooseExec->NodePosY != 0);
	TestEqual(TEXT("Second run adds no comment boxes"), Second.NumCommentsCreated, 0);
	TestEqual(TEXT("Second run moves no nodes"), Second.NumNodesMoved, 0);
	TestTrue(TEXT("Chains found"), First.NumChains >= 6);

	// ---- Clean up
	Blueprint->MarkAsGarbage();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
