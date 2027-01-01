// Copyright (c) PenguinGraphAligner contributors. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class FBlueprintEditor;
class FWorkflowAllowedTabSet;

class FPenguinGraphAlignerModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	/** Subscribes to Blueprint editors once GEditor exists. */
	void BindBlueprintEditor();

	/** Maps the Align hotkeys onto each Blueprint editor's command list. */
	void OnBlueprintEditorRegisterTabs(FWorkflowAllowedTabSet& TabSet, FName ModeName, TSharedPtr<FBlueprintEditor> BlueprintEditor);

	/** Adds the toolbar buttons and the Tools menu entries. */
	void RegisterMenus();

	FDelegateHandle RegisterTabsHandle;
	FDelegateHandle PostEngineInitHandle;
};
