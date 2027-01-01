// Copyright (c) PenguinGraphAligner contributors. MIT License.

#pragma once

#include "CoreMinimal.h"

class UEdGraph;
class UEdGraphNode;
class UEdGraphPin;

namespace PenguinGraphAligner
{
	struct FLayoutParams
	{
		float NodeGap = 60.f;
		float BandGap = 160.f;
		float CommentPadding = 32.f;
		float CommentHeaderHeight = 48.f;
		bool bAddCommentBoxes = true;
		bool bShowCommentBubble = true;
		bool bStraightenWires = true;
		FLinearColor CommentColor = FLinearColor::White;
		TArray<FName> EventPriority;
	};

	struct FLayoutInput
	{
		UEdGraph* Graph = nullptr;

		/** Nodes to lay out. Comment nodes in here are matched to chains, never laid out as chain nodes. */
		TArray<UEdGraphNode*> Nodes;

		/** Node size in graph units. Must return a positive size (estimate when the widget is unknown). */
		TFunction<FVector2D(const UEdGraphNode*)> GetNodeSize;

		/** Vertical offset of the pin's centre from the node's top, in graph units. */
		TFunction<float(const UEdGraphPin*)> GetPinOffsetY;

		FLayoutParams Params;
	};

	struct FLayoutResult
	{
		int32 NumChains = 0;
		int32 NumNodesMoved = 0;
		int32 NumCommentsCreated = 0;
		int32 NumCommentsUpdated = 0;
	};

	/**
	 * Lays out the nodes: one band per event/function chain, BeginPlay first, then Tick, then
	 * other events. Calls Modify() on everything it touches; the caller owns the transaction.
	 */
	FLayoutResult RunLayout(const FLayoutInput& Input);

	/** Estimated size for nodes whose widget has not been drawn yet. */
	FVector2D EstimateNodeSize(const UEdGraphNode* Node);

	/** Estimated pin centre offset for nodes whose widget has not been drawn yet. */
	float EstimatePinOffsetY(const UEdGraphPin* Pin);
}
