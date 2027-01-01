// Copyright (c) PenguinGraphAligner contributors. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PenguinGraphAlignerSettings.generated.h"

/**
 * Project Settings > Plugins > PenguinGraphAligner.
 * Every layout number lives here so users can tune it per project.
 */
UCLASS(config = Editor, defaultconfig, meta = (DisplayName = "PenguinGraphAligner"))
class PENGUINGRAPHALIGNER_API UPenguinGraphAlignerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPenguinGraphAlignerSettings();

	static const UPenguinGraphAlignerSettings* Get() { return GetDefault<UPenguinGraphAlignerSettings>(); }

	/** Space between nodes inside one chain (horizontal and vertical). */
	UPROPERTY(config, EditAnywhere, Category = "Spacing", meta = (ClampMin = "0", UIMin = "0", UIMax = "400"))
	float NodeGap = 60.f;

	/** Space between two chains (bands) stacked on top of each other. */
	UPROPERTY(config, EditAnywhere, Category = "Spacing", meta = (ClampMin = "0", UIMin = "0", UIMax = "800"))
	float BandGap = 160.f;

	/** Wrap each chain in a comment box titled with its event name. */
	UPROPERTY(config, EditAnywhere, Category = "Layout")
	bool bAddCommentBoxes = true;

	/** Show the comment title as a bubble when zoomed out ("Show Bubble When Zoomed" + "Color Bubble"). */
	UPROPERTY(config, EditAnywhere, Category = "Layout", meta = (EditCondition = "bAddCommentBoxes"))
	bool bShowCommentBubble = true;

	/** Colour of new comment boxes. Existing comment boxes keep theirs. */
	UPROPERTY(config, EditAnywhere, Category = "Layout", meta = (EditCondition = "bAddCommentBoxes"))
	FLinearColor CommentColor = FLinearColor::White;

	/** Space between a comment box's edge and the nodes inside it. */
	UPROPERTY(config, EditAnywhere, Category = "Spacing", meta = (ClampMin = "0", UIMin = "0", UIMax = "200"))
	float CommentPadding = 32.f;

	/** Nudge single-link nodes so both ends of a wire sit on the same height. */
	UPROPERTY(config, EditAnywhere, Category = "Layout")
	bool bStraightenWires = true;

	/**
	 * Order of the bands from the top down. Matched against the event's function name
	 * (ReceiveBeginPlay, ReceiveTick, ...). Events not in this list follow in graph order.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Layout")
	TArray<FName> EventPriority;

	/** Page opened by the Support button. Empty until the maintainer sets a link. */
	UPROPERTY(config, EditAnywhere, Category = "Support")
	FString DonationURL;

	/** Opens the donation page in the browser. Never called automatically. */
	UFUNCTION(CallInEditor, Category = "Support", meta = (DisplayName = "Support PenguinGraphAligner"))
	void OpenDonationPage() const;

	// UDeveloperSettings
	virtual FName GetContainerName() const override { return TEXT("Project"); }
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
	virtual FName GetSectionName() const override { return TEXT("PenguinGraphAligner"); }
};
