// BD: Final Protocol

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "BDBombPartComponent.generated.h"

/** What kind of bomb part this is. Decides what pressing Interact on it does. */
UENUM(BlueprintType)
enum class EBDBombPartType : uint8
{
	Wire,
	Tape,
	ReceiverConnector
};

/**
 *  One piece of the bomb the player can act on: a wire to cut, the tape to peel,
 *  or the receiver connector to pull. The owning ABDBombActor decides what happens.
 */
UCLASS(ClassGroup=(BD), meta=(BlueprintSpawnableComponent))
class UBDBombPartComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UBDBombPartComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bomb")
	EBDBombPartType PartType = EBDBombPartType::Wire;

	/** Name shown in the interact prompt, e.g. "Neela taar". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bomb")
	FText DisplayName;

	/** Wires only: cutting this one after the receiver is dead defuses the bomb. Any other wire explodes it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bomb", meta=(EditCondition="PartType == EBDBombPartType::Wire", EditConditionHides))
	bool bIsDefuseWire = false;

	/** Greybox colour, pushed into the BasicShapeMaterial "Color" parameter at BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bomb")
	FLinearColor PartColor = FLinearColor::Gray;

	/** True once cut / peeled / pulled. A used part can't be used again. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Bomb")
	bool bUsed = false;

	/** Text for the on-screen prompt when the player looks at this part. */
	FText GetActionPrompt() const;

	/** Applies PartColor through a dynamic material instance. */
	void ApplyColor();
};
