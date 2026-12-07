// BD: Final Protocol

#include "BDBombActor.h"
#include "BDBombPartComponent.h"

#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BDBomb"

namespace BDBomb
{
	// On-screen debug message keys, so each line replaces itself instead of stacking.
	constexpr int32 KeyStatus = 7100;
	constexpr int32 KeyPrompt = 7101;
	constexpr int32 KeyEvent  = 7102;

	// Greybox layout, in cm, relative to the actor. Body top surface is at Z = 20.
	constexpr float BodyTopZ = 20.f;
	constexpr float WireZ    = BodyTopZ + 2.f;
	constexpr float TapeX    = -18.f;
}

ABDBombActor::ABDBombActor()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Cube = CubeMesh.Object;
	UStaticMesh* Cylinder = CylinderMesh.Object;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// Main box: 60 x 40 x 20 cm, sitting on the actor origin.
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetStaticMesh(Cube);
	Body->SetRelativeLocation(FVector(0.f, 0.f, BDBomb::BodyTopZ * 0.5f));
	Body->SetRelativeScale3D(FVector(0.6f, 0.4f, 0.2f));

	// Countdown on the front face (+X). Read it standing in front of the bomb.
	TimerText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TimerText"));
	TimerText->SetupAttachment(Root);
	TimerText->SetRelativeLocation(FVector(30.5f, 0.f, 6.f));
	TimerText->SetHorizontalAlignment(EHTA_Center);
	TimerText->SetVerticalAlignment(EVRTA_TextCenter);
	TimerText->SetWorldSize(9.f);
	TimerText->SetTextRenderColor(FColor::Red);
	TimerText->SetText(FText::FromString(TEXT("2:00")));

	// Receiver connector, hidden under the tape. Not reachable until the tape is peeled.
	ReceiverConnector = CreateDefaultSubobject<UBDBombPartComponent>(TEXT("ReceiverConnector"));
	ReceiverConnector->SetupAttachment(Root);
	ReceiverConnector->SetStaticMesh(Cube);
	ReceiverConnector->SetRelativeLocation(FVector(BDBomb::TapeX, 0.f, BDBomb::BodyTopZ + 1.5f));
	ReceiverConnector->SetRelativeScale3D(FVector(0.08f, 0.05f, 0.03f));
	ReceiverConnector->PartType = EBDBombPartType::ReceiverConnector;
	ReceiverConnector->DisplayName = LOCTEXT("Receiver", "Receiver connector");
	ReceiverConnector->PartColor = FLinearColor(0.02f, 0.02f, 0.02f);

	// Tape strip over the connector.
	Tape = CreateDefaultSubobject<UBDBombPartComponent>(TEXT("Tape"));
	Tape->SetupAttachment(Root);
	Tape->SetStaticMesh(Cube);
	Tape->SetRelativeLocation(FVector(BDBomb::TapeX, 0.f, BDBomb::BodyTopZ + 3.5f));
	Tape->SetRelativeScale3D(FVector(0.14f, 0.12f, 0.01f));
	Tape->PartType = EBDBombPartType::Tape;
	Tape->DisplayName = LOCTEXT("Tape", "Tape");
	Tape->PartColor = FLinearColor(0.08f, 0.08f, 0.09f);

	// Green LED beside the connector. No shadows, so the glow leaks out from under the tape.
	ReceiverLED = CreateDefaultSubobject<UPointLightComponent>(TEXT("ReceiverLED"));
	ReceiverLED->SetupAttachment(Root);
	ReceiverLED->SetRelativeLocation(FVector(BDBomb::TapeX, 4.f, BDBomb::BodyTopZ + 2.f));
	ReceiverLED->SetLightColor(FLinearColor(0.1f, 1.f, 0.2f));
	ReceiverLED->SetIntensity(0.f);
	ReceiverLED->SetAttenuationRadius(60.f);
	ReceiverLED->SetCastShadows(false);

	// Three wires across the top. Blue is the real one by default; change per instance in Details.
	WireRed    = MakeWire(TEXT("WireRed"),    Cylinder, LOCTEXT("Red", "Laal taar"),    FLinearColor(0.8f, 0.02f, 0.02f), 0.f,  false);
	WireBlue   = MakeWire(TEXT("WireBlue"),   Cylinder, LOCTEXT("Blue", "Neela taar"),  FLinearColor(0.02f, 0.1f, 0.8f),  8.f,  true);
	WireYellow = MakeWire(TEXT("WireYellow"), Cylinder, LOCTEXT("Yellow", "Peela taar"), FLinearColor(0.9f, 0.7f, 0.02f), 16.f, false);
}

UBDBombPartComponent* ABDBombActor::MakeWire(FName Name, UStaticMesh* Mesh, const FText& Label, const FLinearColor& Color, float X, bool bDefuse)
{
	UBDBombPartComponent* Wire = CreateDefaultSubobject<UBDBombPartComponent>(Name);
	Wire->SetupAttachment(Root);
	Wire->SetStaticMesh(Mesh);
	// Cylinder is 100 cm tall along Z; roll 90 lays it along Y. 3 cm thick, 30 cm long.
	Wire->SetRelativeLocation(FVector(X, 0.f, BDBomb::WireZ));
	Wire->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	Wire->SetRelativeScale3D(FVector(0.03f, 0.03f, 0.3f));
	Wire->PartType = EBDBombPartType::Wire;
	Wire->DisplayName = Label;
	Wire->PartColor = Color;
	Wire->bIsDefuseWire = bDefuse;
	return Wire;
}

void ABDBombActor::BeginPlay()
{
	Super::BeginPlay();

	State = EBDBombState::Armed;
	TimeRemaining = StartTime;
	bReceiverAlive = true;

	// Greybox colours.
	if (UMaterialInstanceDynamic* BodyMID = Body->CreateDynamicMaterialInstance(0))
	{
		BodyMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.18f, 0.2f, 0.12f));
	}
	TArray<UBDBombPartComponent*> Parts;
	GetComponents<UBDBombPartComponent>(Parts);
	for (UBDBombPartComponent* Part : Parts)
	{
		Part->bUsed = false;
		Part->ApplyColor();
	}

	// The connector can only be reached once the tape is gone.
	ReceiverConnector->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Receiver heartbeat.
	ReceiverLED->SetIntensity(0.f);
	GetWorldTimerManager().SetTimer(BlinkTimer, this, &ABDBombActor::BlinkOn, BlinkInterval, true, BlinkInterval);

	// Listen for the interact key directly, so the greybox needs no input assets.
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		EnableInput(PC);
		if (InputComponent)
		{
			InputComponent->BindKey(InteractKey, IE_Pressed, this, &ABDBombActor::HandleInteract);
		}
	}

	UpdateTimerText();
}

void ABDBombActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

void ABDBombActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (State != EBDBombState::Armed)
	{
		return;
	}

	TimeRemaining = FMath::Max(0.f, TimeRemaining - DeltaSeconds * TimeScale);
	UpdateTimerText();

	if (TimeRemaining <= 0.f)
	{
		Explode(LOCTEXT("TimeUp", "Time khatam."));
		return;
	}

	FocusedPart = TraceForPart();

	if (bShowDebugHUD)
	{
		ShowMessage(FText::Format(LOCTEXT("Status", "BOMB  {0}   |   Receiver: {1}"),
				FormatTime(TimeRemaining),
				bReceiverAlive ? LOCTEXT("Alive", "ZINDA") : LOCTEXT("Dead", "BAND")),
			FColor::Orange, 0.1f, BDBomb::KeyStatus);

		if (FocusedPart)
		{
			ShowMessage(FocusedPart->GetActionPrompt(), FColor::White, 0.1f, BDBomb::KeyPrompt);
		}
	}
}

UBDBombPartComponent* ABDBombActor::TraceForPart() const
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return nullptr;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BDBombInteract), true);
	Params.AddIgnoredActor(PC->GetPawn());

	FHitResult Hit;
	const FVector End = ViewLocation + ViewRotation.Vector() * InteractRange;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, End, ECC_Visibility, Params))
	{
		return nullptr;
	}

	UBDBombPartComponent* Part = Cast<UBDBombPartComponent>(Hit.GetComponent());
	if (Part && Part->GetOwner() == this && !Part->bUsed)
	{
		return Part;
	}
	return nullptr;
}

void ABDBombActor::HandleInteract()
{
	if (State != EBDBombState::Armed)
	{
		return;
	}
	if (UBDBombPartComponent* Part = TraceForPart())
	{
		UsePart(Part);
	}
}

void ABDBombActor::UsePart(UBDBombPartComponent* Part)
{
	switch (Part->PartType)
	{
	case EBDBombPartType::Tape:
		Part->bUsed = true;
		Part->SetVisibility(false);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ReceiverConnector->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		ShowMessage(LOCTEXT("TapeOff", "Tape ke neeche ek chhota receiver. Hara LED. Ye remote se juda hai."),
			FColor::Green, 4.f, BDBomb::KeyEvent);
		break;

	case EBDBombPartType::ReceiverConnector:
		Part->bUsed = true;
		// Pulled out: lift it off the board.
		Part->AddLocalOffset(FVector(0.f, 0.f, 4.f));
		StopReceiver();
		ShowMessage(LOCTEXT("ReceiverDead", "Receiver band. Ab Rathore ka button bekaar hai."),
			FColor::Green, 4.f, BDBomb::KeyEvent);
		break;

	case EBDBombPartType::Wire:
		Part->bUsed = true;
		// Show the cut: shrink the wire to half its length.
		Part->SetRelativeScale3D(Part->GetRelativeScale3D() * FVector(1.f, 1.f, 0.45f));
		if (bReceiverAlive)
		{
			Explode(LOCTEXT("RemotePressed", "Receiver zinda tha. Rathore ne button dobara dabaya."));
		}
		else if (Part->bIsDefuseWire)
		{
			Defuse();
		}
		else
		{
			Explode(LOCTEXT("WrongWire", "Galat taar."));
		}
		break;
	}
}

void ABDBombActor::BlinkOn()
{
	if (!bReceiverAlive || State != EBDBombState::Armed)
	{
		return;
	}
	ReceiverLED->SetIntensity(LEDIntensity);
	GetWorldTimerManager().SetTimer(BlinkOffTimer, this, &ABDBombActor::BlinkOff, BlinkDuration, false);
}

void ABDBombActor::BlinkOff()
{
	ReceiverLED->SetIntensity(0.f);
}

void ABDBombActor::StopReceiver()
{
	bReceiverAlive = false;
	GetWorldTimerManager().ClearTimer(BlinkTimer);
	GetWorldTimerManager().ClearTimer(BlinkOffTimer);
	ReceiverLED->SetIntensity(0.f);
}

void ABDBombActor::Explode(const FText& Reason)
{
	if (State != EBDBombState::Armed)
	{
		return;
	}
	State = EBDBombState::Exploded;
	StopReceiver();
	SetActorTickEnabled(false);

	DrawDebugSphere(GetWorld(), GetActorLocation(), 400.f, 24, FColor::Red, false, RestartDelay + 0.5f, 0, 4.f);
	ShowMessage(FText::Format(LOCTEXT("Boom", "BOOM. {0}"), Reason), FColor::Red, RestartDelay + 1.f, BDBomb::KeyEvent);
	UE_LOG(LogTemp, Warning, TEXT("BDBomb exploded: %s"), *Reason.ToString());

	OnExploded.Broadcast();

	if (bRestartLevelOnExplode)
	{
		GetWorldTimerManager().SetTimer(RestartTimer, this, &ABDBombActor::RestartLevel, FMath::Max(RestartDelay, 0.01f), false);
	}
}

void ABDBombActor::Defuse()
{
	if (State != EBDBombState::Armed)
	{
		return;
	}
	State = EBDBombState::Defused;
	StopReceiver();
	SetActorTickEnabled(false);

	TimerText->SetTextRenderColor(FColor::Green);
	ShowMessage(FText::Format(LOCTEXT("Defused", "BOMB DEFUSED. {0} baaki the."), FormatTime(TimeRemaining)),
		FColor::Green, 6.f, BDBomb::KeyEvent);
	UE_LOG(LogTemp, Log, TEXT("BDBomb defused with %.1f s left"), TimeRemaining);

	OnDefused.Broadcast();
}

FText ABDBombActor::FormatTime(float Seconds)
{
	const int32 Whole = FMath::CeilToInt(Seconds);
	return FText::FromString(FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60));
}

void ABDBombActor::UpdateTimerText()
{
	TimerText->SetText(FormatTime(TimeRemaining));
}

void ABDBombActor::ShowMessage(const FText& Message, const FColor& Color, float Duration, int32 Key) const
{
	if (GEngine)
	{
		// Same key replaces the previous line instead of stacking a new one.
		GEngine->AddOnScreenDebugMessage(Key, Duration, Color, Message.ToString());
	}
}

void ABDBombActor::RestartLevel()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

#undef LOCTEXT_NAMESPACE
