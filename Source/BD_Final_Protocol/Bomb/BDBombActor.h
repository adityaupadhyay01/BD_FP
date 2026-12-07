// BD: Final Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "BDBombActor.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;
class UBDBombPartComponent;

UENUM(BlueprintType)
enum class EBDBombState : uint8
{
	Armed,
	Defused,
	Exploded
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBDBombEvent);

/**
 *  Final defusal bomb (Mission 3, Scene 6), greybox version.
 *
 *  Rules:
 *   - A countdown (default 2:00) runs from BeginPlay. At 0:00 it explodes.
 *   - A hidden receiver sits under a strip of tape. Its green LED blinks every 3 seconds
 *     and the glow leaks past the tape, so it is easiest to spot with the lights off.
 *   - While the receiver is alive, cutting ANY wire explodes the bomb (Rathore presses the remote again).
 *   - Peel the tape, pull the receiver connector, then cut the defuse wire to win.
 *     Cutting a wrong wire after that still explodes.
 *
 *  Interaction: look at a part and press E (InteractKey).
 */
UCLASS()
class ABDBombActor : public AActor
{
	GENERATED_BODY()

public:
	ABDBombActor();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(BlueprintAssignable, Category="Bomb")
	FBDBombEvent OnDefused;

	UPROPERTY(BlueprintAssignable, Category="Bomb")
	FBDBombEvent OnExploded;

	UFUNCTION(BlueprintCallable, Category="Bomb")
	void Explode(const FText& Reason);

	UFUNCTION(BlueprintCallable, Category="Bomb")
	void Defuse();

	UFUNCTION(BlueprintPure, Category="Bomb")
	float GetTimeRemaining() const { return TimeRemaining; }

	UFUNCTION(BlueprintPure, Category="Bomb")
	EBDBombState GetBombState() const { return State; }

	UFUNCTION(BlueprintPure, Category="Bomb")
	bool IsReceiverAlive() const { return bReceiverAlive; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ---------- Components ----------

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UTextRenderComponent> TimerText;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBDBombPartComponent> Tape;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBDBombPartComponent> ReceiverConnector;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UPointLightComponent> ReceiverLED;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBDBombPartComponent> WireRed;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBDBombPartComponent> WireBlue;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UBDBombPartComponent> WireYellow;

	// ---------- Tuning ----------

	/** Countdown length in seconds. Story value: 2:00. */
	UPROPERTY(EditAnywhere, Category="Bomb|Timer", meta=(ClampMin="1"))
	float StartTime = 120.f;

	/** In-game seconds per real second. 1 = real time. */
	UPROPERTY(EditAnywhere, Category="Bomb|Timer", meta=(ClampMin="0.1"))
	float TimeScale = 1.f;

	/** Seconds between receiver LED blinks. Story value: 3. */
	UPROPERTY(EditAnywhere, Category="Bomb|Receiver", meta=(ClampMin="0.1"))
	float BlinkInterval = 3.f;

	/** How long each blink stays lit. */
	UPROPERTY(EditAnywhere, Category="Bomb|Receiver", meta=(ClampMin="0.01"))
	float BlinkDuration = 0.15f;

	UPROPERTY(EditAnywhere, Category="Bomb|Receiver", meta=(ClampMin="0"))
	float LEDIntensity = 60.f;

	/** How far (cm) from the camera the player can reach bomb parts. */
	UPROPERTY(EditAnywhere, Category="Bomb|Interaction", meta=(ClampMin="50"))
	float InteractRange = 250.f;

	UPROPERTY(EditAnywhere, Category="Bomb|Interaction")
	FKey InteractKey = EKeys::E;

	/** Show timer / receiver state / prompts as on-screen debug text (greybox HUD). */
	UPROPERTY(EditAnywhere, Category="Bomb|Debug")
	bool bShowDebugHUD = true;

	UPROPERTY(EditAnywhere, Category="Bomb|Result")
	bool bRestartLevelOnExplode = true;

	UPROPERTY(EditAnywhere, Category="Bomb|Result", meta=(ClampMin="0"))
	float RestartDelay = 3.f;

private:
	UBDBombPartComponent* MakeWire(FName Name, UStaticMesh* Mesh, const FText& Label, const FLinearColor& Color, float X, bool bDefuse);

	void HandleInteract();
	UBDBombPartComponent* TraceForPart() const;
	void UsePart(UBDBombPartComponent* Part);

	void BlinkOn();
	void BlinkOff();
	void StopReceiver();

	static FText FormatTime(float Seconds);
	void UpdateTimerText();
	void ShowMessage(const FText& Message, const FColor& Color, float Duration, int32 Key) const;
	void RestartLevel();

	EBDBombState State = EBDBombState::Armed;
	float TimeRemaining = 0.f;
	bool bReceiverAlive = true;

	UPROPERTY(Transient)
	TObjectPtr<UBDBombPartComponent> FocusedPart;

	FTimerHandle BlinkTimer;
	FTimerHandle BlinkOffTimer;
	FTimerHandle RestartTimer;
};
