// Copyright (c) PenguinGraphAligner contributors. MIT License.

#include "PenguinGraphAlignerModule.h"
#include "PenguinGraphAlignerActions.h"
#include "PenguinGraphAlignerCommands.h"

#include "BlueprintEditor.h"
#include "BlueprintEditorContext.h"
#include "BlueprintEditorModule.h"
#include "Editor.h"
#include "Misc/CoreDelegates.h"
#include "Misc/EngineVersionComparison.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "PenguinGraphAligner"

namespace
{
	// Member up to 5.7 (deprecated in 5.8); accessor from 5.8 on.
	FSimpleMulticastDelegate& PostEngineInitDelegate()
	{
#if UE_VERSION_OLDER_THAN(5, 8, 0)
		return FCoreDelegates::OnPostEngineInit;
#else
		return FCoreDelegates::GetOnPostEngineInit();
#endif
	}

	const FName OwnerName(TEXT("PenguinGraphAligner"));
	// Every editor built on FBlueprintEditor puts a UBlueprintEditorToolMenuContext in its toolbar.
	const FName BlueprintToolbarNames[] = {
		TEXT("AssetEditor.BlueprintEditor.ToolBar"),
		TEXT("AssetEditor.AnimationBlueprintEditor.ToolBar"),
		TEXT("AssetEditor.WidgetBlueprintEditor.ToolBar")
	};
	const FName ToolsMenuName(TEXT("MainFrame.MainMenu.Tools"));

	FToolUIActionChoice MakeAlignAction(PenguinGraphAligner::EAlignScope Scope)
	{
		FToolUIAction Action;
		Action.ExecuteAction = FToolMenuExecuteAction::CreateLambda([Scope](const FToolMenuContext& Context)
		{
			if (const UBlueprintEditorToolMenuContext* BPContext = Context.FindContext<UBlueprintEditorToolMenuContext>())
			{
				PenguinGraphAligner::AlignGraph(BPContext->BlueprintEditor.Pin(), Scope);
			}
		});
		return FToolUIActionChoice(Action);
	}
}

void FPenguinGraphAlignerModule::StartupModule()
{
	FPenguinGraphAlignerCommands::Register();

	// The Blueprint editor module asserts if it loads before GEditor exists, so hook in after engine init.
	if (GEditor)
	{
		BindBlueprintEditor();
	}
	else
	{
		PostEngineInitHandle = PostEngineInitDelegate().AddRaw(this, &FPenguinGraphAlignerModule::BindBlueprintEditor);
	}

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FPenguinGraphAlignerModule::RegisterMenus));
}

void FPenguinGraphAlignerModule::BindBlueprintEditor()
{
	PostEngineInitDelegate().Remove(PostEngineInitHandle);
	if (!GEditor || IsRunningCommandlet() || RegisterTabsHandle.IsValid())
	{
		return;
	}
	FBlueprintEditorModule& BlueprintEditorModule = FModuleManager::LoadModuleChecked<FBlueprintEditorModule>("Kismet");
	RegisterTabsHandle = BlueprintEditorModule.OnRegisterTabsForEditor().AddRaw(this, &FPenguinGraphAlignerModule::OnBlueprintEditorRegisterTabs);
}

void FPenguinGraphAlignerModule::ShutdownModule()
{
	PostEngineInitDelegate().Remove(PostEngineInitHandle);
	FBlueprintEditorModule* BlueprintEditorModule = RegisterTabsHandle.IsValid() ? FModuleManager::GetModulePtr<FBlueprintEditorModule>("Kismet") : nullptr;
	if (BlueprintEditorModule)
	{
		BlueprintEditorModule->OnRegisterTabsForEditor().Remove(RegisterTabsHandle);
	}

	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(OwnerName);

	FPenguinGraphAlignerCommands::Unregister();
}

void FPenguinGraphAlignerModule::OnBlueprintEditorRegisterTabs(FWorkflowAllowedTabSet& TabSet, FName ModeName, TSharedPtr<FBlueprintEditor> BlueprintEditor)
{
	// Called once per editor mode, so map the hotkeys only the first time for each editor.
	if (!BlueprintEditor.IsValid())
	{
		return;
	}

	const FPenguinGraphAlignerCommands& Commands = FPenguinGraphAlignerCommands::Get();
	const TSharedRef<FUICommandList> CommandList = BlueprintEditor->GetToolkitCommands();
	if (CommandList->IsActionMapped(Commands.AlignSelection))
	{
		return;
	}

	TWeakPtr<FBlueprintEditor> WeakEditor = BlueprintEditor;
	CommandList->MapAction(Commands.AlignSelection, FExecuteAction::CreateLambda([WeakEditor]()
	{
		PenguinGraphAligner::AlignGraph(WeakEditor.Pin(), PenguinGraphAligner::EAlignScope::Selection);
	}));
	CommandList->MapAction(Commands.AlignWholeGraph, FExecuteAction::CreateLambda([WeakEditor]()
	{
		PenguinGraphAligner::AlignGraph(WeakEditor.Pin(), PenguinGraphAligner::EAlignScope::WholeGraph);
	}));
}

void FPenguinGraphAlignerModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScope(OwnerName);
	const FPenguinGraphAlignerCommands& Commands = FPenguinGraphAlignerCommands::Get();

	// Blueprint editor toolbars.
	for (const FName& ToolbarName : BlueprintToolbarNames)
	{
		UToolMenu* Toolbar = UToolMenus::Get()->ExtendMenu(ToolbarName);
		if (!Toolbar)
		{
			continue;
		}
		FToolMenuSection& Section = Toolbar->FindOrAddSection("PenguinGraphAligner");
		Section.AddEntry(FToolMenuEntry::InitToolBarButton(
			"PenguinAlignSelection",
			MakeAlignAction(PenguinGraphAligner::EAlignScope::Selection),
			Commands.AlignSelection->GetLabel(),
			FText::Format(LOCTEXT("AlignSelectionTip", "{0} (Shift+Q)"), Commands.AlignSelection->GetDescription()),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "GraphEditor.AlignNodesLeft")));
		Section.AddEntry(FToolMenuEntry::InitToolBarButton(
			"PenguinAlignWholeGraph",
			MakeAlignAction(PenguinGraphAligner::EAlignScope::WholeGraph),
			Commands.AlignWholeGraph->GetLabel(),
			FText::Format(LOCTEXT("AlignGraphTip", "{0} (Ctrl+Shift+Q)"), Commands.AlignWholeGraph->GetDescription()),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "GraphEditor.AlignNodesTop")));
	}

	// Tools menu (main editor and every asset editor): settings and the support link.
	if (UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu(ToolsMenuName))
	{
		// FindOrAddSection(Name, Label) does not exist in 5.3, so find first and add with a label.
		FToolMenuSection* Existing = ToolsMenu->FindSection("PenguinGraphAligner");
		FToolMenuSection& Section = Existing ? *Existing : ToolsMenu->AddSection("PenguinGraphAligner", LOCTEXT("ToolsSection", "PenguinGraphAligner"));
		Section.AddMenuEntry(
			"PenguinGraphAlignerSettings",
			LOCTEXT("SettingsEntry", "PenguinGraphAligner Settings"),
			LOCTEXT("SettingsEntryTip", "Spacing, comment boxes, wire straightening and event order."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Settings"),
			FUIAction(FExecuteAction::CreateStatic(&PenguinGraphAligner::OpenSettings)));
		Section.AddMenuEntry(
			"PenguinGraphAlignerSupport",
			LOCTEXT("SupportEntry", "Support PenguinGraphAligner \u2665"),
			LOCTEXT("SupportEntryTip", "PenguinGraphAligner is free. Opens the donation page in your browser."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Heart"),
			FUIAction(FExecuteAction::CreateStatic(&PenguinGraphAligner::OpenDonationPage)));
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FPenguinGraphAlignerModule, PenguinGraphAligner)
