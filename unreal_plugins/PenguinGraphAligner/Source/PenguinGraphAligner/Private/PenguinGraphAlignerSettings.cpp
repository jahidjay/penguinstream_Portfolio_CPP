// Copyright (c) PenguinGraphAligner contributors. MIT License.

#include "PenguinGraphAlignerSettings.h"
#include "PenguinGraphAlignerActions.h"

UPenguinGraphAlignerSettings::UPenguinGraphAlignerSettings()
{
	EventPriority = {
		TEXT("ReceiveBeginPlay"),
		TEXT("ReceiveTick"),
		TEXT("ReceiveActorBeginOverlap"),
		TEXT("ReceiveActorEndOverlap"),
		TEXT("ReceiveHit"),
		TEXT("ReceiveAnyDamage"),
		TEXT("ReceiveEndPlay")
	};
}

void UPenguinGraphAlignerSettings::OpenDonationPage() const
{
	PenguinGraphAligner::OpenDonationPage();
}
