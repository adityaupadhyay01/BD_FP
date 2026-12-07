// BD: Final Protocol

#include "BDBombPartComponent.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInstanceDynamic.h"

UBDBombPartComponent::UBDBombPartComponent()
{
	// Parts must block the Visibility trace so the player's look-trace can find them.
	SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
}

FText UBDBombPartComponent::GetActionPrompt() const
{
	switch (PartType)
	{
	case EBDBombPartType::Wire:
		return FText::Format(NSLOCTEXT("BD", "CutWire", "[E] {0} kaato"), DisplayName);
	case EBDBombPartType::Tape:
		return NSLOCTEXT("BD", "PeelTape", "[E] Tape hatao");
	case EBDBombPartType::ReceiverConnector:
		return NSLOCTEXT("BD", "PullConnector", "[E] Receiver ka connector kheencho");
	}
	return FText::GetEmpty();
}

void UBDBombPartComponent::ApplyColor()
{
	if (UMaterialInstanceDynamic* MID = CreateDynamicMaterialInstance(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), PartColor);
	}
}
