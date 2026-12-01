#include "Vehicles/OWVehicle.h"

#include "Character/OWCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AOWVehicle::AOWVehicle()
{
	PrimaryActorTick.bCanEverTick = true;

	VehicleMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VehicleMesh"));
	SetRootComponent(VehicleMesh);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(
		TEXT("/Game/Vehicles/SportsCar/SKM_SportsCar"));
	if (MeshFinder.Succeeded())
	{
		VehicleMesh->SetSkeletalMesh(MeshFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UPhysicsAsset> PhysicsFinder(
		TEXT("/Game/Vehicles/SportsCar/SportsCar_PhysicsAsset"));
	if (PhysicsFinder.Succeeded())
	{
		VehicleMesh->SetPhysicsAsset(PhysicsFinder.Object);
	}

	VehicleMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	VehicleMesh->SetCollisionProfileName(TEXT("Vehicle"));
	VehicleMesh->SetSimulatePhysics(true);

	VehicleMovement = CreateDefaultSubobject<UOWVehicleMovement>(TEXT("VehicleMovement"));
	VehicleMovement->SetUpdatedComponent(VehicleMesh);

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

	ConfigureWheelSetups();
	ConfigureEngine();

	AutoPossessAI = EAutoPossessAI::Disabled;
}

UPawnMovementComponent* AOWVehicle::GetMovementComponent() const
{
	return VehicleMovement;
}

void AOWVehicle::BeginPlay()
{
	Super::BeginPlay();

	// The skinned mesh loads asynchronously; keep trying to build the Chaos vehicle
	// until the wheels exist (the first attempt at physics-state creation runs too
	// early and silently produces a wheel-less body).
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(BuildTimer, this, &AOWVehicle::TryBuildVehicle, 0.25f, true);
	}
}

void AOWVehicle::TryBuildVehicle()
{
	if (!VehicleMovement)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(BuildTimer);
		}
		return;
	}

	if (VehicleMovement->Wheels.Num() > 0)
	{
		ApplyWheelBehaviour();
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(BuildTimer);
		}
		UE_LOG(LogTemp, Display, TEXT("AOWVehicle: vehicle built with %d wheels"), VehicleMovement->Wheels.Num());
		return;
	}

	if (BuildAttempts >= 10)
	{
		UE_LOG(LogTemp, Error, TEXT("AOWVehicle: gave up building the vehicle (no wheels)"));
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(BuildTimer);
		}
		return;
	}

	++BuildAttempts;
	VehicleMesh->SetSimulatePhysics(true);
	VehicleMovement->RebuildVehicle();

	if (VehicleMovement->Wheels.Num() > 0)
	{
		ApplyWheelBehaviour();
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(BuildTimer);
		}
		UE_LOG(LogTemp, Display, TEXT("AOWVehicle: vehicle built with %d wheels"), VehicleMovement->Wheels.Num());
	}
}

void AOWVehicle::ConfigureWheelSetups()
{
	if (!VehicleMovement)
	{
		return;
	}

	// Bone names taken from the car's own skeleton.
	static const TCHAR* Bones[] = {
		TEXT("Phys_Wheel_FL"), TEXT("Phys_Wheel_FR"),
		TEXT("Phys_Wheel_BL"), TEXT("Phys_Wheel_BR")
	};

	VehicleMovement->WheelSetups.Empty();
	for (const TCHAR* Bone : Bones)
	{
		FChaosWheelSetup Setup;
		Setup.WheelClass = UChaosVehicleWheel::StaticClass();
		Setup.BoneName = FName(Bone);
		VehicleMovement->WheelSetups.Add(Setup);
	}
}

void AOWVehicle::ApplyWheelBehaviour()
{
	if (!VehicleMovement)
	{
		return;
	}

	for (int32 Index = 0; Index < VehicleMovement->Wheels.Num(); ++Index)
	{
		UChaosVehicleWheel* Wheel = VehicleMovement->Wheels[Index];
		if (!Wheel)
		{
			continue;
		}
		const bool bFront = (Index < 2);
		Wheel->bAffectedBySteering = bFront;
		Wheel->bAffectedByEngine = !bFront;   // rear-wheel drive
		Wheel->bAffectedByBrake = true;
		Wheel->bAffectedByHandbrake = !bFront;
		Wheel->MaxSteerAngle = 38.f;
	}
}

void AOWVehicle::ConfigureEngine()
{
	if (!VehicleMovement)
	{
		return;
	}

	VehicleMovement->EngineSetup.MaxTorque = 3000.f;
	VehicleMovement->EngineSetup.MaxRPM = 7000.f;
	VehicleMovement->EngineSetup.EngineIdleRPM = 900.f;
	VehicleMovement->EngineSetup.EngineBrakeEffect = 0.12f;

	if (FRichCurve* Curve = VehicleMovement->EngineSetup.TorqueCurve.GetRichCurve())
	{
		Curve->Reset();
		Curve->AddKey(900.f, 0.55f);
		Curve->AddKey(2500.f, 1.0f);
		Curve->AddKey(4500.f, 0.92f);
		Curve->AddKey(7000.f, 0.35f);
	}

	VehicleMovement->TransmissionSetup.bUseAutomaticGears = true;
	VehicleMovement->TransmissionSetup.ChangeUpRPM = 6200.f;
	VehicleMovement->TransmissionSetup.ChangeDownRPM = 2200.f;
	VehicleMovement->TransmissionSetup.GearChangeTime = 0.35f;
	VehicleMovement->TransmissionSetup.FinalRatio = 3.5f;

	VehicleMovement->SetUseAutomaticGears(true);
	VehicleMovement->SetHandbrakeInput(false);
}


void AOWVehicle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!VehicleMesh || !VehicleMesh->IsSimulatingPhysics())
	{
		return;
	}

	// Chaos drives the car when its engine turns; otherwise this fallback keeps the
	// car controllable. It steers velocities rather than applying forces, which is
	// stable at any frame rate (force-based control launched the car at 300 m/s).
	bUsingFallbackDrive = !VehicleMovement || VehicleMovement->GetEngineRotationSpeed() < 1.f;
	if (!bUsingFallbackDrive)
	{
		return;
	}

	const FVector Forward = GetActorRotation().Vector().GetSafeNormal2D();
	const FVector Right = GetActorRightVector().GetSafeNormal2D();
	const FVector Velocity = VehicleMesh->GetPhysicsLinearVelocity();

	float ForwardSpeed = FVector::DotProduct(Velocity, Forward);
	float SideSpeed = FVector::DotProduct(Velocity, Right);

	const float MaxSpeed = 2200.f;   // ~79 km/h forward
	const float MaxReverse = 900.f;

	if (FMath::Abs(ThrottleInput) > KINDA_SMALL_NUMBER)
	{
		const float Target = ThrottleInput > 0.f ? MaxSpeed : -MaxReverse;
		ForwardSpeed = FMath::FInterpConstantTo(ForwardSpeed, Target, DeltaSeconds, 1100.f);
	}
	else
	{
		// Coast down when the throttle is released.
		ForwardSpeed = FMath::FInterpConstantTo(ForwardSpeed, 0.f, DeltaSeconds, 1300.f);
	}

	// Kill sideways sliding so it drives like a car rather than a puck.
	SideSpeed = FMath::FInterpConstantTo(SideSpeed, 0.f, DeltaSeconds, 2600.f);

	FVector NewVelocity = Forward * ForwardSpeed + Right * SideSpeed;
	NewVelocity.Z = Velocity.Z;
	VehicleMesh->SetPhysicsLinearVelocity(NewVelocity);

	// Yaw only: replacing the angular velocity also stops it tumbling.
	if (FMath::Abs(ForwardSpeed) > 60.f && FMath::Abs(SteerInput) > KINDA_SMALL_NUMBER)
	{
		const float SpeedFactor = FMath::Clamp(FMath::Abs(ForwardSpeed) / 800.f, 0.25f, 1.f);
		const float YawRate = SteerInput * SpeedFactor * 2.0f * FMath::Sign(ForwardSpeed);
		VehicleMesh->SetPhysicsAngularVelocityInRadians(FVector(0.f, 0.f, YawRate));
	}
	else
	{
		VehicleMesh->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	}
}

// ---------------------------------------------------------------- interaction

FText AOWVehicle::GetInteractionPrompt_Implementation()
{
	return IsOccupied() ? FText::FromString(TEXT("Exit vehicle")) : FText::FromString(TEXT("Drive"));
}

bool AOWVehicle::CanInteract_Implementation(AActor* Interactor)
{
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
		Character->SetActorLocation(
			GetActorLocation() + GetActorRightVector() * ExitOffset + FVector(0.f, 0.f, 120.f),
			false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (PC)
	{
		PC->Possess(Cast<APawn>(Exiting));
	}
}

// ---------------------------------------------------------------- driving

void AOWVehicle::ApplyThrottle(float Value)
{
	ThrottleInput = FMath::Clamp(Value, -1.f, 1.f);
	if (!VehicleMovement)
	{
		return;
	}
	if (Value >= 0.f)
	{
		VehicleMovement->SetThrottleInput(Value);
		VehicleMovement->SetBrakeInput(0.f);
	}
	else
	{
		VehicleMovement->SetThrottleInput(0.f);
		VehicleMovement->SetBrakeInput(-Value);
	}
}

void AOWVehicle::ApplySteering(float Value)
{
	SteerInput = FMath::Clamp(Value, -1.f, 1.f);
	if (VehicleMovement)
	{
		VehicleMovement->SetSteeringInput(Value);
	}
}

void AOWVehicle::SetHandbrake(bool bPressed)
{
	if (VehicleMovement)
	{
		VehicleMovement->SetHandbrakeInput(bPressed);
	}
}

float AOWVehicle::GetSpeedKmh() const
{
	return GetVelocity().Size2D() * 0.036f;
}
