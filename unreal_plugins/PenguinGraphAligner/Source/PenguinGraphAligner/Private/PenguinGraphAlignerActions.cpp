// Copyright (c) PenguinGraphAligner contributors. MIT License.

#include "PenguinGraphAlignerActions.h"
#include "PenguinGraphAlignerSettings.h"
#include "PenguinGraphLayout.h"

#include "BlueprintEditor.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Framework/Notifications/NotificationManager.h"
#include "GraphEditor.h"
#include "HAL/PlatformProcess.h"
#include "ISettingsModule.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Layout/SlateRect.h"
#include "Modules/ModuleManager.h"
#include "SGraphNode.h"
#include "SGraphPanel.h"
#include "SGraphPin.h"
#include "ScopedTransaction.h"
#include "Widgets/Notifications/SNotificationList.h"

#define LOCTEXT_NAMESPACE "PenguinGraphAligner"

DEFINE_LOG_CATEGORY_STATIC(LogPenguinGraphAligner, Log, All);

namespace PenguinGraphAligner
{
	static void Notify(const FText& Message, bool bSuccess)
	{
		FNotificationInfo Info(Message);
		Info.ExpireDuration = 4.f;
		Info.bUseSuccessFailIcons = true;
		TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info);
		if (Item.IsValid())
		{
			Item->SetCompletionState(bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
		}
	}

	void AlignGraph(TSharedPtr<FBlueprintEditor> BlueprintEditor, EAlignScope Scope)
	{
		if (!BlueprintEditor.IsValid())
		{
			return;
		}

		UEdGraph* Graph = BlueprintEditor->GetFocusedGraph();
		if (!Graph)
		{
			Notify(LOCTEXT("NoGraph", "PenguinGraphAligner: open a graph first."), false);
			return;
		}
		if (!Graph->bEditable)
		{
			Notify(LOCTEXT("ReadOnly", "PenguinGraphAligner: this graph is read-only."), false);
			return;
		}

		FLayoutInput Input;
		Input.Graph = Graph;
		if (Scope == EAlignScope::Selection)
		{
			for (UObject* Object : BlueprintEditor->GetSelectedNodes())
			{
				if (UEdGraphNode* Node = Cast<UEdGraphNode>(Object))
				{
					Input.Nodes.Add(Node);
				}
			}
		}
		else
		{
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (Node)
				{
					Input.Nodes.Add(Node);
				}
			}
		}

		if (Input.Nodes.Num() == 0)
		{
			Notify(LOCTEXT("NothingToAlign", "PenguinGraphAligner: no nodes to align."), false);
			return;
		}

		// Real sizes and pin positions come from the node widgets; estimates cover nodes not drawn yet.
		TSharedPtr<SGraphEditor> GraphEditor = BlueprintEditor->OpenGraphAndBringToFront(Graph, false);
		SGraphPanel* Panel = GraphEditor.IsValid() ? GraphEditor->GetGraphPanel() : nullptr;

		Input.GetNodeSize = [GraphEditor](const UEdGraphNode* Node) -> FVector2D
		{
			FSlateRect Rect;
			if (GraphEditor.IsValid() && GraphEditor->GetBoundsForNode(Node, Rect, 0.f))
			{
				const FVector2D Size(Rect.GetSize());
				if (Size.X > 1.0 && Size.Y > 1.0)
				{
					return Size;
				}
			}
			return EstimateNodeSize(Node);
		};

		Input.GetPinOffsetY = [Panel](const UEdGraphPin* Pin) -> float
		{
			if (Panel)
			{
				if (TSharedPtr<SGraphNode> NodeWidget = Panel->GetNodeWidgetFromGuid(Pin->GetOwningNode()->NodeGuid))
				{
					if (TSharedPtr<SGraphPin> PinWidget = NodeWidget->FindWidgetForPin(const_cast<UEdGraphPin*>(Pin)))
					{
						const FVector2D Offset(PinWidget->GetNodeOffset());
						if (Offset.Y > 1.0)
						{
							return float(Offset.Y);
						}
					}
				}
			}
			return EstimatePinOffsetY(Pin);
		};

		const UPenguinGraphAlignerSettings* Settings = UPenguinGraphAlignerSettings::Get();
		Input.Params.NodeGap = Settings->NodeGap;
		Input.Params.BandGap = Settings->BandGap;
		Input.Params.CommentPadding = Settings->CommentPadding;
		Input.Params.bAddCommentBoxes = Settings->bAddCommentBoxes;
		Input.Params.bShowCommentBubble = Settings->bShowCommentBubble;
		Input.Params.bStraightenWires = Settings->bStraightenWires;
		Input.Params.CommentColor = Settings->CommentColor;
		Input.Params.EventPriority = Settings->EventPriority;

		FScopedTransaction Transaction(Scope == EAlignScope::Selection
			? LOCTEXT("AlignSelectionTransaction", "Align Selection")
			: LOCTEXT("AlignGraphTransaction", "Align Whole Graph"));
		Graph->Modify();

		const FLayoutResult Result = RunLayout(Input);

		if (Result.NumNodesMoved == 0 && Result.NumCommentsCreated == 0 && Result.NumCommentsUpdated == 0)
		{
			Transaction.Cancel();
			Notify(LOCTEXT("AlreadyAligned", "PenguinGraphAligner: already aligned."), true);
			return;
		}

		Graph->NotifyGraphChanged();
		if (UBlueprint* Blueprint = FBlueprintEditorUtils::FindBlueprintForGraph(Graph))
		{
			FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
		}

		UE_LOG(LogPenguinGraphAligner, Log, TEXT("%s on %s: %d chains, %d nodes moved, %d comments added, %d comments resized"),
			Scope == EAlignScope::Selection ? TEXT("Align Selection") : TEXT("Align Whole Graph"),
			*Graph->GetName(), Result.NumChains, Result.NumNodesMoved, Result.NumCommentsCreated, Result.NumCommentsUpdated);

		Notify(FText::Format(
			LOCTEXT("AlignDone", "PenguinGraphAligner: {0} chains aligned, {1} nodes moved, {2} comment boxes added."),
			FText::AsNumber(Result.NumChains), FText::AsNumber(Result.NumNodesMoved), FText::AsNumber(Result.NumCommentsCreated)), true);
	}

	void OpenDonationPage()
	{
		const FString& URL = UPenguinGraphAlignerSettings::Get()->DonationURL;
		if (URL.IsEmpty())
		{
			Notify(LOCTEXT("NoDonationURL", "Thanks for wanting to support PenguinGraphAligner! No donation link is set yet."), false);
			return;
		}
		FPlatformProcess::LaunchURL(*URL, nullptr, nullptr);
	}

	void OpenSettings()
	{
		if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
		{
			SettingsModule->ShowViewer("Project", "Plugins", "PenguinGraphAligner");
		}
	}
}

#undef LOCTEXT_NAMESPACE
