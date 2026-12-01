#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OWCityBlockGenerator.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UStaticMesh;

/**
 * Procedural city district built from the Blender-authored modular kit.
 *
 * A grid of city blocks separated by roads; each block is subdivided into lots
 * that receive buildings from the kit. Everything repeated is a hierarchical
 * instanced static mesh, so ~150 buildings and their roads cost a handful of
 * draw calls instead of hundreds.
 *
 * Mesh assignment is data (soft pointers, overridable per instance or Blueprint);
 * the layout algorithm knows nothing about which art fills it.
 */
UCLASS()
class UNREALPROJECT_API AOWCityBlockGenerator : public AActor
{
	GENERATED_BODY()

public:
	AOWCityBlockGenerator();

	virtual void OnConstruction(const FTransform& Transform) override;

	// ---- Layout ----
	UPROPERTY(EditAnywhere, Category = "City", meta = (ClampMin = "1", ClampMax = "30"))
	int32 BlocksX = 5;

	UPROPERTY(EditAnywhere, Category = "City", meta = (ClampMin = "1", ClampMax = "30"))
	int32 BlocksY = 5;

	/** Block edge length in cm (8000 = 80 m). */
	UPROPERTY(EditAnywhere, Category = "City", meta = (ClampMin = "2000"))
	float BlockSize = 8000.f;

	/** Road width in cm (1600 = 16 m). */
	UPROPERTY(EditAnywhere, Category = "City", meta = (ClampMin = "400"))
	float RoadWidth = 1600.f;

	UPROPERTY(EditAnywhere, Category = "City", meta = (ClampMin = "1", ClampMax = "4"))
	int32 LotsPerBlock = 2;

	UPROPERTY(EditAnywhere, Category = "City")
	float StreetLightSpacing = 3200.f;

	UPROPERTY(EditAnywhere, Category = "City")
	int32 Seed = 1337;

	/** Buildings per block edge in the tallest district band. */
	UPROPERTY(EditAnywhere, Category = "City")
	bool bPlaceStreetLights = true;

	UPROPERTY(EditAnywhere, Category = "City")
	bool bPlaceTrees = true;

	// ---- Kit meshes (soft refs so the level controls the art) ----
	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> TowerMesh;

	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> MidRiseMesh;

	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> ShopMesh;

	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> RoadMesh;

	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> SidewalkMesh;

	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> StreetLightMesh;

	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> TreeMesh;

	UPROPERTY(EditAnywhere, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> GroundMesh;

	/** Rebuilds the district. */
	UFUNCTION(CallInEditor, Category = "City")
	void Generate();

	UFUNCTION(BlueprintPure, Category = "City")
	float GetFootprintSize() const;

private:
	void ClearInstances();
	void BuildGround();
	void BuildRoads();
	void BuildBlock(int32 BlockX, int32 BlockY, FRandomStream& Rng);
	void AddInstance(UHierarchicalInstancedStaticMeshComponent* Component, const FTransform& Transform);

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UStaticMeshComponent> Ground;

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Roads;

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Sidewalks;

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Towers;

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> MidRises;

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Shops;

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> StreetLights;

	UPROPERTY(VisibleAnywhere, Category = "City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Trees;
};
