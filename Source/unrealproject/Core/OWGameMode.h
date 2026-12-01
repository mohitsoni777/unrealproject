#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "OWGameMode.generated.h"

class AStaticMeshActor;

/**
 * Spawns the player and runs the district's checkpoint objectives.
 *
 * Objectives are plain data (world positions on the road grid) checked on a timer,
 * so completing one is observable in the HUD and the next one arms automatically.
 */
UCLASS()
class UNREALPROJECT_API AOWGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AOWGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** e.g. "Objective 1/3  ·  Reach the marked street". */
	UFUNCTION(BlueprintPure, Category = "Objectives")
	FText GetObjectiveText() const;

	/** Distance from a world location to the current objective, in cm. */
	UFUNCTION(BlueprintPure, Category = "Objectives")
	float GetObjectiveDistance(const FVector& FromLocation) const;

	UFUNCTION(BlueprintPure, Category = "Objectives")
	bool IsAllObjectivesComplete() const { return CurrentObjective >= ObjectiveLocations.Num(); }

protected:
	/** World positions of the checkpoints, in order. */
	UPROPERTY(EditDefaultsOnly, Category = "Objectives")
	TArray<FVector> ObjectiveLocations;

	UPROPERTY(EditDefaultsOnly, Category = "Objectives")
	float ObjectiveRadius = 500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Objectives")
	float CheckInterval = 0.2f;

private:
	void CheckObjectives();
	void SpawnMarkers();
	void UpdateMarkerVisibility();

	FTimerHandle ObjectiveTimer;
	TArray<TObjectPtr<AStaticMeshActor>> Markers;
	int32 CurrentObjective = 0;
};
