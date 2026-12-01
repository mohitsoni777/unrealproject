#include "Character/OWCharacter.h"

#include "Character/OWVitalsComponent.h"
#include "Interaction/OWInteractionComponent.h"
#include "Vehicles/OWVehicle.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AOWCharacter::AOWCharacter()
{
	// Everything time-based runs on timers; the character itself never ticks.
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 540.f, 0.f);
	Movement->JumpZVelocity = 520.f;
	Movement->AirControl = 0.25f;
	Movement->MaxWalkSpeed = RunSpeed;
	Movement->MaxWalkSpeedCrouched = CrouchSpeed;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->BrakingDecelerationWalking = 1800.f;
	Movement->GroundFriction = 8.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 340.f;
	CameraBoom->SocketOffset = FVector(0.f, 45.f, 65.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 18.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 90.f;

	Vitals = CreateDefaultSubobject<UOWVitalsComponent>(TEXT("Vitals"));
	Interaction = CreateDefaultSubobject<UOWInteractionComponent>(TEXT("Interaction"));

	// Default look: the engine's mannequin. A Blueprint subclass can override both
	// (custom character art) without touching this class.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny"));
	if (MeshFinder.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MeshFinder.Object);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimFinder(
		TEXT("/Game/Characters/Mannequins/Animations/ABP_Manny"));
	if (AnimFinder.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(AnimFinder.Class);
	}

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -88.f), FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AOWCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			MovementStateTimer, this, &AOWCharacter::UpdateMovementState, 0.1f, true);
	}
}

void AOWCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MovementStateTimer);
	}
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------- input

void AOWCharacter::ApplyMove(const FVector2D& Axis)
{
	if (!Controller || Axis.IsNearlyZero())
	{
		return;
	}

	const FRotator YawOnly(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Basis(YawOnly);

	AddMovementInput(Basis.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(Basis.GetUnitAxis(EAxis::Y), Axis.X);
}

void AOWCharacter::ApplyLook(const FVector2D& Axis)
{
	AddControllerYawInput(Axis.X * LookSensitivity);
	AddControllerPitchInput(Axis.Y * LookSensitivity);
}

void AOWCharacter::StartJump()
{
	Jump();
}

void AOWCharacter::StopJump()
{
	StopJumping();
}

void AOWCharacter::StartSprint()
{
	bSprintRequested = true;
	UpdateMovementState();
}

void AOWCharacter::StopSprint()
{
	bSprintRequested = false;
	UpdateMovementState();
}

void AOWCharacter::ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void AOWCharacter::Interact()
{
	// Prefer whatever the player is looking at.
	if (Interaction && Interaction->TryInteract(this))
	{
		return;
	}

	// Fallback for vehicles: "press E near the car" is far more forgiving than a
	// pixel-perfect trace, and a car is big enough that proximity reads as intent.
	if (UWorld* World = GetWorld())
	{
		AOWVehicle* Nearest = nullptr;
		float BestDistSq = FMath::Square(420.f);

		for (TActorIterator<AOWVehicle> It(World); It; ++It)
		{
			AOWVehicle* Candidate = *It;
			if (!Candidate || Candidate->IsOccupied())
			{
				continue;
			}
			const float DistSq = FVector::DistSquared2D(GetActorLocation(), Candidate->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Nearest = Candidate;
			}
		}

		if (Nearest)
		{
			IOWInteractable::Execute_Interact(Nearest, this);
		}
	}
}

void AOWCharacter::UpdateMovementState()
{
	const bool bMoving = GetVelocity().SizeSquared2D() > FMath::Square(10.f);
	const bool bCanSprintNow = bSprintRequested && Vitals && Vitals->CanSprint() && !bIsCrouched && bMoving;

	bSprintingActive = bCanSprintNow;
	if (Vitals)
	{
		Vitals->SetSprinting(bCanSprintNow);
	}

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement)
	{
		return;
	}

	if (bIsCrouched)
	{
		Movement->MaxWalkSpeed = CrouchSpeed;
	}
	else if (bSprintingActive)
	{
		Movement->MaxWalkSpeed = SprintSpeed;
	}
	else
	{
		Movement->MaxWalkSpeed = RunSpeed;
	}
}

float AOWCharacter::GetSpeedKmh() const
{
	// cm/s -> km/h
	return GetVelocity().Size2D() * 0.036f;
}
