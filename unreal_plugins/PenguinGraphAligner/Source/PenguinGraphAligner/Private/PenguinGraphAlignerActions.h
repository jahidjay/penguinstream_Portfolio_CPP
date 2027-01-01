// Copyright (c) PenguinGraphAligner contributors. MIT License.

#pragma once

#include "CoreMinimal.h"

class FBlueprintEditor;

namespace PenguinGraphAligner
{
	enum class EAlignScope : uint8
	{
		Selection,
		WholeGraph
	};

	/** Lays out the focused graph of the given Blueprint editor. One undo step. */
	void AlignGraph(TSharedPtr<FBlueprintEditor> BlueprintEditor, EAlignScope Scope);

	/** Opens the donation page from the settings, or says that none is set. */
	void OpenDonationPage();

	/** Opens Project Settings > Plugins > PenguinGraphAligner. */
	void OpenSettings();
}
