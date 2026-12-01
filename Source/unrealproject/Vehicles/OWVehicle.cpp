#include "Vehicles/OWVehicle.h"

#include "Character/OWCharacter.h"

#include "ChaosWheeledVehicleMovementComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AOWVehicle::AOWVehicle()
{
	PrimaryActorTick.bCanEverTick = false;

	// Chase camera for driving.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 650.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 180.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.f;
	CameraBoom->bDoCollisionTest = false;

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	ChaseCamera->FieldOfView = 90.f;

	// The engine's Chaos-ready sports car.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(
		TEXT("/Game/Vehicles/SportsCar/SKM_SportsCar"));
	if (MeshFinder.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MeshFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UPhysicsAsset> PhysicsFinder(
		TEXT("/Game/Vehicles/SportsCar/SportsCar_PhysicsAsset"));
	if (PhysicsFinder.Succeeded())
	{
		GetMesh()->SetPhysicsAsset(PhysicsFinder.Object);
	}

	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetMesh()->SetCollisionProfileName(TEXT("Vehicle"));
	// A Chaos vehicle IS a simulating skeletal mesh; without this there is no body
	// to apply engine torque to and the car never moves.
	GetMesh()->SetSimulatePhysics(true);

	ConfigureWheelSetups();
}

void AOWVehicle::BeginPlay()
{
	Super::BeginPlay();

	ConfigureEngine();

	// The skeletal mesh loads asynchronously, and Chaos only builds its wheel objects
	// once the physics state exists. Retry until the wheels are there instead of
	// assuming BeginPlay is late enough.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			WheelInitTimer, this, &AOWVehicle::TryConfigureWheels, 0.2f, true);
	}
}

void AOWVehicle::ConfigureWheelSetups()
{
	// FindComponentByClass also works from the constructor, where the accessor can
	// still be null; without setups Chaos creates no wheels at all.
	UChaosWheeledVehicleMovementComponent* Movement =
		FindComponentByClass<UChaosWheeledVehicleMovementComponent>();
	if (!Movement)
	{
		UE_LOG(LogTemp, Error, TEXT("AOWVehicle: movement component not found in constructor"));
		return;
	}

	// Bone names taken from the car's own skeleton (Phys_Wheel_*).
	static const TCHAR* Bones[] = {
		TEXT("Phys_Wheel_FL"), TEXT("Phys_Wheel_FR"),
		TEXT("Phys_Wheel_BL"), TEXT("Phys_Wheel_BR")
	};

	Movement->WheelSetups.Empty();
	for (const TCHAR* Bone : Bones)
	{
		FChaosWheelSetup Setup;
		Setup.WheelClass = UChaosVehicleWheel::StaticClass();
		Setup.BoneName = FName(Bone);
		Movement->WheelSetups.Add(Setup);
	}
	UE_LOG(LogTemp, Display, TEXT("AOWVehicle: %d wheel setups registered"), Movement->WheelSetups.Num());
}

void AOWVehicle::TryConfigureWheels()
{
	if (ConfigureWheels())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(WheelInitTimer);
		}
	}
}

bool AOWVehicle::ConfigureWheels()
{
	UChaosWheeledVehicleMovementComponent* Movement =
		FindComponentByClass<UChaosWheeledVehicleMovementComponent>();
	if (!Movement)
	{
		return false;
	}

	struct FWheelDef
	{
		bool bSteer;
		bool bDrive;
	};
	const FWheelDef Wheels[] = {
		{ true,  false },   // FL
		{ true,  false },   // FR
		{ false, true  },   // BL  rear-wheel drive
		{ false, true  }    // BR
	};

	if (Movement->Wheels.Num() == 0)
	{
		return false; // mesh still loading; the timer retries
	}
	for (int32 Index = 0; Index < Movement->Wheels.Num() && Index < UE_ARRAY_COUNT(Wheels); ++Index)
	{
		if (UChaosVehicleWheel* Wheel = Movement->Wheels[Index])
		{
			Wheel->bAffectedBySteering = Wheels[Index].bSteer;
			Wheel->bAffectedByEngine = Wheels[Index].bDrive;
			Wheel->bAffectedByBrake = true;
			Wheel->bAffectedByHandbrake = !Wheels[Index].bSteer; // handbrake locks the rears
			Wheel->MaxSteerAngle = 38.f;
		}
	}

	Movement->SetUseAutomaticGears(true);
	Movement->SetRequiresControllerForInputs(true);
	Movement->SetHandbrakeInput(false);
	Movement->SetTargetGear(1, true); // pull away in first, not neutral
	UE_LOG(LogTemp, Display, TEXT("AOWVehicle: %d wheels configured"), Movement->Wheels.Num());
	return true;
}

void AOWVehicle::ConfigureEngine()
{
	UChaosWheeledVehicleMovementComponent* Movement =
		Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());
	if (!Movement)
	{
		return;
	}

	// Simple torque curve: pull low, tapering near the redline.
	Movement->EngineSetup.MaxTorque = 3500.f;
	Movement->EngineSetup.MaxRPM = 7000.f;
	Movement->EngineSetup.EngineIdleRPM = 900.f;
	Movement->EngineSetup.EngineBrakeEffect = 0.12f;

	if (FRichCurve* Curve = Movement->EngineSetup.TorqueCurve.GetRichCurve())
	{
		Curve->Reset();
		Curve->AddKey(900.f, 0.55f);
		Curve->AddKey(2500.f, 1.0f);
		Curve->AddKey(4500.f, 0.92f);
		Curve->AddKey(7000.f, 0.35f);
	}

	Movement->TransmissionSetup.bUseAutomaticGears = true;
	Movement->TransmissionSetup.FinalRatio = 3.5f;
	Movement->TransmissionSetup.ChangeUpRPM = 6200.f;
	Movement->TransmissionSetup.ChangeDownRPM = 2200.f;
	Movement->TransmissionSetup.GearChangeTime = 0.35f;
}

FText AOWVehicle::GetInteractionPrompt_Implementation()
{
	return IsOccupied()
		? FText::FromString(TEXT("Exit vehicle"))
		: FText::FromString(TEXT("Drive"));
}

bool AOWVehicle::CanInteract_Implementation(AActor* Interactor)
{
	// Either climb in (empty) or climb out (only the driver may).
	if (!IsOccupied())
	{
		return true;
	}
	return Interactor == Driver.Get();
}

void AOWVehicle::Interact_Implementation(AActor* Interactor)
{
	if (IsOccupied())
	{
		ExitVehicle();
		return;
	}

	AOWCharacter* Character = Cast<AOWCharacter>(Interactor);
	APlayerController* PC = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
	if (!Character || !PC)
	{
		return;
	}

	Driver = Character;
	Character->SetActorHiddenInGame(true);
	Character->SetActorEnableCollision(false);

	PC->Possess(this);
	PC->SetControlRotation(GetActorRotation());
	UE_LOG(LogTemp, Display, TEXT("[OWVehicle] driver entered"));
}

void AOWVehicle::ExitVehicle()
{
	AActor* Exiting = Driver.Get();
	APlayerController* PC = Cast<APlayerController>(GetController());
	Driver.Reset();

	if (!Exiting)
	{
		return;
	}

	if (AOWCharacter* Character = Cast<AOWCharacter>(Exiting))
	{
		Character->SetActorHiddenInGame(false);
		Character->SetActorEnableCollision(true);

		const FVector Side = GetActorRightVector() * ExitOffset;
		Character->SetActorLocation(GetActorLocation() + Side + FVector(0.f, 0.f, 120.f), false, nullptr,
			ETeleportType::TeleportPhysics);
	}

	if (PC && Exiting)
	{
		PC->Possess(Cast<APawn>(Exiting));
	}
	UE_LOG(LogTemp, Display, TEXT("[OWVehicle] driver exited"));
}

void AOWVehicle::ApplyThrottle(float Value)
{
	if (UChaosWheeledVehicleMovementComponent* Movement =
			Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
	{
		if (Value >= 0.f)
		{
			Movement->SetThrottleInput(Value);
			Movement->SetBrakeInput(0.f);
		}
		else
		{
			Movement->SetThrottleInput(0.f);
			Movement->SetBrakeInput(-Value);
		}
	}
}

void AOWVehicle::ApplySteering(float Value)
{
	if (UChaosWheeledVehicleMovementComponent* Movement =
			Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
	{
		Movement->SetSteeringInput(Value);
	}
}

void AOWVehicle::SetHandbrake(bool bPressed)
{
	if (UChaosWheeledVehicleMovementComponent* Movement =
			Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
	{
		Movement->SetHandbrakeInput(bPressed);
	}
}

float AOWVehicle::GetSpeedKmh() const
{
	return GetVelocity().Size2D() * 0.036f;
}
