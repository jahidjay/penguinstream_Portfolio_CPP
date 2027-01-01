// Copyright (c) PenguinGraphAligner contributors. MIT License.

#include "PenguinGraphAlignerCommands.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "PenguinGraphAligner"

FPenguinGraphAlignerCommands::FPenguinGraphAlignerCommands()
	: TCommands<FPenguinGraphAlignerCommands>(
		TEXT("PenguinGraphAligner"),
		LOCTEXT("Context", "PenguinGraphAligner"),
		NAME_None,
		FAppStyle::GetAppStyleSetName())
{
}

void FPenguinGraphAlignerCommands::RegisterCommands()
{
	UI_COMMAND(AlignSelection, "Align Selection",
		"Lay out the selected nodes: each event chain gets its own band, with straight wires.",
		EUserInterfaceActionType::Button, FInputChord(EModifierKey::Shift, EKeys::Q));

	UI_COMMAND(AlignWholeGraph, "Align Whole Graph",
		"Lay out every node in this graph: BeginPlay on top, then Tick, then the other events.",
		EUserInterfaceActionType::Button, FInputChord(EModifierKey::Control | EModifierKey::Shift, EKeys::Q));
}

#undef LOCTEXT_NAMESPACE
