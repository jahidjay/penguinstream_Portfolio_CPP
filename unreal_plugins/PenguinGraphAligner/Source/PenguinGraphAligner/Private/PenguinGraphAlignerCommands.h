// Copyright (c) PenguinGraphAligner contributors. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/Commands.h"

/** Remappable under Editor Preferences > Keyboard Shortcuts > PenguinGraphAligner. */
class FPenguinGraphAlignerCommands : public TCommands<FPenguinGraphAlignerCommands>
{
public:
	FPenguinGraphAlignerCommands();

	virtual void RegisterCommands() override;

	TSharedPtr<FUICommandInfo> AlignSelection;
	TSharedPtr<FUICommandInfo> AlignWholeGraph;
};
