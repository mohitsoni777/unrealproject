#include "Interaction/OWInteractionComponent.h"

#include "Interaction/OWInteractable.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

UOWInteractionComponent::UOWInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UOWInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			FocusTimer, this, &UOWInteractionComponent::UpdateFocus, FMath::Max(TraceInterval, 0.02f), true);
	}
}

void UOWInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FocusTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UOWInteractionComponent::UpdateFocus()
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	// Trace from the owner's eye along its view direction.
	FVector ViewLocation;
	FRotator ViewRotation;
	if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		Pawn->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		ViewLocation = Owner->GetActorLocation();
		ViewRotation = Owner->GetActorRotation();
	}

	const FVector End = ViewLocation + ViewRotation.Vector() * TraceDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(OWInteractionTrace), false, Owner);
	Params.AddIgnoredActor(Owner);

	FHitResult Hit;
	const bool bHit = World->SweepSingleByChannel(
		Hit, ViewLocation, End, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(TraceRadius), Params);

	AActor* NewFocus = nullptr;
	FText NewPrompt = FText::GetEmpty();

	if (bHit && Hit.GetActor() && Hit.GetActor()->Implements<UOWInteractable>())
	{
		AActor* Candidate = Hit.GetActor();
		if (IOWInteractable::Execute_CanInteract(Candidate, Owner))
		{
			NewFocus = Candidate;
			NewPrompt = IOWInteractable::Execute_GetInteractionPrompt(Candidate);
		}
	}

	if (NewFocus != FocusedActor.Get())
	{
		FocusedActor = NewFocus;
		FocusedPrompt = NewPrompt;
		OnFocusChanged.Broadcast(NewFocus, FocusedPrompt);
	}
	else if (NewFocus && !NewPrompt.EqualTo(FocusedPrompt))
	{
		// Same actor, but its prompt text changed (e.g. "Open" -> "Close").
		FocusedPrompt = NewPrompt;
		OnFocusChanged.Broadcast(NewFocus, FocusedPrompt);
	}
}

bool UOWInteractionComponent::TryInteract(AActor* Interactor)
{
	AActor* Target = FocusedActor.Get();
	if (!Target || !Target->Implements<UOWInteractable>())
	{
		return false;
	}

	AActor* Source = Interactor ? Interactor : GetOwner();
	if (!IOWInteractable::Execute_CanInteract(Target, Source))
	{
		return false;
	}

	IOWInteractable::Execute_Interact(Target, Source);

	// The interaction may have changed what is focused (opened a door, entered a car).
	UpdateFocus();
	return true;
}
