#include "Core/OWGameMode.h"

#include "Character/OWCharacter.h"
#include "Player/OWPlayerController.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AOWGameMode::AOWGameMode()
{
	DefaultPawnClass = AOWCharacter::StaticClass();
	PlayerControllerClass = AOWPlayerController::StaticClass();

	// Checkpoints on the road grid of the default district layout (16 m roads,
	// 80 m blocks, 5 x 5). A level can override these.
	ObjectiveLocations = {
		FVector(-4800.f, 4800.f, 120.f),
		FVector(4800.f, 4800.f, 120.f),
		FVector(4800.f, -4800.f, 120.f)
	};
}

void AOWGameMode::BeginPlay()
{
	Super::BeginPlay();

	SpawnMarkers();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			ObjectiveTimer, this, &AOWGameMode::CheckObjectives, FMath::Max(CheckInterval, 0.05f), true);
	}
}

void AOWGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ObjectiveTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void AOWGameMode::SpawnMarkers()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder"));
	if (!Cylinder)
	{
		return;
	}

	for (const FVector& Location : ObjectiveLocations)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AStaticMeshActor* Marker = World->SpawnActor<AStaticMeshActor>(
			AStaticMeshActor::StaticClass(), Location, FRotator::ZeroRotator, Params);
		if (!Marker)
		{
			continue;
		}

		UStaticMeshComponent* Mesh = Marker->GetStaticMeshComponent();
		Mesh->SetStaticMesh(Cylinder);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetWorldScale3D(FVector(1.6f, 1.6f, 0.25f));

		if (UMaterialInstanceDynamic* Material = Mesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.72f, 0.28f, 1.f));
		}

		Markers.Add(Marker);
	}

	UpdateMarkerVisibility();
}

void AOWGameMode::UpdateMarkerVisibility()
{
	for (int32 Index = 0; Index < Markers.Num(); ++Index)
	{
		if (AStaticMeshActor* Marker = Markers[Index])
		{
			// Only the armed checkpoint is visible; completed ones disappear.
			Marker->SetActorHiddenInGame(Index != CurrentObjective);
		}
	}
}

void AOWGameMode::CheckObjectives()
{
	if (IsAllObjectivesComplete())
	{
		return;
	}

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}

	const FVector PlayerLocation = Player->GetActorLocation();
	if (FVector::Dist2D(PlayerLocation, ObjectiveLocations[CurrentObjective]) <= ObjectiveRadius)
	{
		++CurrentObjective;
		UpdateMarkerVisibility();
	}
}

FText AOWGameMode::GetObjectiveText() const
{
	if (IsAllObjectivesComplete())
	{
		return FText::FromString(TEXT("District complete  ·  all checkpoints reached"));
	}

	return FText::Format(
		FText::FromString(TEXT("Objective {0}/{1}  ·  reach the marked street")),
		FText::AsNumber(CurrentObjective + 1),
		FText::AsNumber(ObjectiveLocations.Num()));
}

float AOWGameMode::GetObjectiveDistance(const FVector& FromLocation) const
{
	if (IsAllObjectivesComplete())
	{
		return 0.f;
	}
	return FVector::Dist2D(FromLocation, ObjectiveLocations[CurrentObjective]);
}
