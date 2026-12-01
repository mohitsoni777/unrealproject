#include "World/OWCityBlockGenerator.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AOWCityBlockGenerator::AOWCityBlockGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static); // children are static too; a movable root cannot hold them
	SetRootComponent(Root);

	auto MakeInstanced = [this](const TCHAR* Name) -> UHierarchicalInstancedStaticMeshComponent*
	{
		UHierarchicalInstancedStaticMeshComponent* Component =
			CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
		Component->SetupAttachment(RootComponent);
		Component->SetMobility(EComponentMobility::Static);
		Component->SetCollisionProfileName(TEXT("BlockAll"));
		Component->SetGenerateOverlapEvents(false);
		// Buildings are static and never move: drop the per-frame transform check.
		Component->SetCanEverAffectNavigation(true);
		return Component;
	};

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(RootComponent);
	Ground->SetMobility(EComponentMobility::Static);
	Ground->SetCollisionProfileName(TEXT("BlockAll"));

	Roads = MakeInstanced(TEXT("Roads"));
	Sidewalks = MakeInstanced(TEXT("Sidewalks"));
	Towers = MakeInstanced(TEXT("Towers"));
	MidRises = MakeInstanced(TEXT("MidRises"));
	Shops = MakeInstanced(TEXT("Shops"));
	StreetLights = MakeInstanced(TEXT("StreetLights"));
	Trees = MakeInstanced(TEXT("Trees"));

	// Kit produced by the Blender pipeline (see docs/ASSET_PIPELINE.md).
	// Soft paths, so a level or Blueprint can point at different art.
	auto KitPath = [](const TCHAR* Name) -> FSoftObjectPath
	{
		// Imported as OW_Kit_SM_<Name> by the Blender import task.
		const FString Base = FString(TEXT("/Game/Environment/Kit/OW_Kit_SM_")) + Name + TEXT(".");
		return FSoftObjectPath(Base + TEXT("OW_Kit_SM_") + Name);
	};

	TowerMesh      = TSoftObjectPtr<UStaticMesh>(KitPath(TEXT("Building_Tower_A")));
	MidRiseMesh    = TSoftObjectPtr<UStaticMesh>(KitPath(TEXT("Building_Mid_B")));
	ShopMesh       = TSoftObjectPtr<UStaticMesh>(KitPath(TEXT("Building_Shop_C")));
	RoadMesh       = TSoftObjectPtr<UStaticMesh>(KitPath(TEXT("Road_Straight")));
	SidewalkMesh   = TSoftObjectPtr<UStaticMesh>(KitPath(TEXT("Sidewalk")));
	StreetLightMesh= TSoftObjectPtr<UStaticMesh>(KitPath(TEXT("StreetLight")));
	TreeMesh       = TSoftObjectPtr<UStaticMesh>(KitPath(TEXT("Tree")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane"));
	if (PlaneFinder.Succeeded())
	{
		GroundMesh = PlaneFinder.Object;
	}
}

float AOWCityBlockGenerator::GetFootprintSize() const
{
	return BlocksX * (BlockSize + RoadWidth) + RoadWidth;
}

void AOWCityBlockGenerator::ClearInstances()
{
	for (UHierarchicalInstancedStaticMeshComponent* Component :
		{ Roads.Get(), Sidewalks.Get(), Towers.Get(), MidRises.Get(),
		  Shops.Get(), StreetLights.Get(), Trees.Get() })
	{
		if (Component)
		{
			Component->ClearInstances();
		}
	}
}

void AOWCityBlockGenerator::AddInstance(UHierarchicalInstancedStaticMeshComponent* Component, const FTransform& Transform)
{
	if (Component && Component->GetStaticMesh())
	{
		Component->AddInstance(Transform);
	}
}

void AOWCityBlockGenerator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Generate();
}

void AOWCityBlockGenerator::Generate()
{
	ClearInstances();

	// Resolve the kit meshes.
	auto Resolve = [](const TSoftObjectPtr<UStaticMesh>& Soft) -> UStaticMesh*
	{
		return Soft.IsNull() ? nullptr : Soft.LoadSynchronous();
	};

	if (UStaticMesh* Mesh = Resolve(RoadMesh))        { Roads->SetStaticMesh(Mesh); }
	if (UStaticMesh* Mesh = Resolve(SidewalkMesh))    { Sidewalks->SetStaticMesh(Mesh); }
	if (UStaticMesh* Mesh = Resolve(TowerMesh))       { Towers->SetStaticMesh(Mesh); }
	if (UStaticMesh* Mesh = Resolve(MidRiseMesh))     { MidRises->SetStaticMesh(Mesh); }
	if (UStaticMesh* Mesh = Resolve(ShopMesh))        { Shops->SetStaticMesh(Mesh); }
	if (UStaticMesh* Mesh = Resolve(StreetLightMesh)) { StreetLights->SetStaticMesh(Mesh); }
	if (UStaticMesh* Mesh = Resolve(TreeMesh))        { Trees->SetStaticMesh(Mesh); }

	if (UStaticMesh* GroundAsset = Resolve(GroundMesh))
	{
		Ground->SetStaticMesh(GroundAsset);
	}

	BuildGround();
	BuildRoads();

	const float Spacing = BlockSize + RoadWidth;
	const float Half = GetFootprintSize() * 0.5f;

	FRandomStream Rng(Seed);

	for (int32 BlockX = 0; BlockX < BlocksX; ++BlockX)
	{
		for (int32 BlockY = 0; BlockY < BlocksY; ++BlockY)
		{
			const float CenterX = -Half + RoadWidth + BlockX * Spacing + BlockSize * 0.5f;
			const float CenterY = -Half + RoadWidth + BlockY * Spacing + BlockSize * 0.5f;

			// Pavement under the block.
			if (Sidewalks->GetStaticMesh())
			{
				const FVector Native = Sidewalks->GetStaticMesh()->GetBoundingBox().GetExtent() * 2.f;
				const FVector Scale(
					BlockSize / FMath::Max(Native.X, 1.f),
					BlockSize / FMath::Max(Native.Y, 1.f),
					1.f);
				AddInstance(Sidewalks, FTransform(
					FRotator::ZeroRotator,
					FVector(CenterX, CenterY, 0.f),
					Scale));
			}

			BuildBlock(BlockX, BlockY, Rng);
		}
	}
}

void AOWCityBlockGenerator::BuildGround()
{
	if (!Ground->GetStaticMesh())
	{
		return;
	}

	const float Extent = GetFootprintSize() * 1.6f;
	// The engine plane is 100 cm across; scale it to cover (and overhang) the district.
	Ground->SetRelativeScale3D(FVector(Extent / 100.f, Extent / 100.f, 1.f));
	Ground->SetRelativeLocation(FVector(0.f, 0.f, -2.f));
}

void AOWCityBlockGenerator::BuildRoads()
{
	if (!Roads->GetStaticMesh())
	{
		return;
	}

	const FVector Native = Roads->GetStaticMesh()->GetBoundingBox().GetExtent() * 2.f;
	const float Spacing = BlockSize + RoadWidth;
	const float Half = GetFootprintSize() * 0.5f;
	const float Length = BlocksY * Spacing + RoadWidth;
	const float WidthScale = RoadWidth / FMath::Max(Native.X, 1.f);
	const float LengthScale = Length / FMath::Max(Native.Y, 1.f);

	// Roads running north-south, then east-west. The east-west set is nudged up by
	// 2 cm so the intersections do not z-fight.
	for (int32 i = 0; i <= BlocksX; ++i)
	{
		const float X = -Half + RoadWidth * 0.5f + i * Spacing;
		AddInstance(Roads, FTransform(
			FRotator::ZeroRotator,
			FVector(X, 0.f, 0.f),
			FVector(WidthScale, LengthScale, 1.f)));
	}

	for (int32 i = 0; i <= BlocksY; ++i)
	{
		const float Y = -Half + RoadWidth * 0.5f + i * Spacing;
		AddInstance(Roads, FTransform(
			FRotator(0.f, 90.f, 0.f),
			FVector(0.f, Y, 2.f),
			FVector(WidthScale, LengthScale, 1.f)));
	}
}

void AOWCityBlockGenerator::BuildBlock(int32 BlockX, int32 BlockY, FRandomStream& Rng)
{
	const float Spacing = BlockSize + RoadWidth;
	const float Half = GetFootprintSize() * 0.5f;
	const float CenterX = -Half + RoadWidth + BlockX * Spacing + BlockSize * 0.5f;
	const float CenterY = -Half + RoadWidth + BlockY * Spacing + BlockSize * 0.5f;

	// Distance from the district centre drives how tall the block is built:
	// towers downtown, shops at the edges. Gives a skyline instead of uniform noise.
	const FVector2D DistrictCenter(0.f, 0.f);
	const float MaxDist = GetFootprintSize() * 0.5f;
	const float Norm = FMath::Clamp(
		(FVector2D(CenterX, CenterY) - DistrictCenter).Size() / FMath::Max(MaxDist, 1.f), 0.f, 1.f);

	const int32 Lots = FMath::Max(LotsPerBlock, 1);
	const float LotSize = BlockSize / Lots;

	for (int32 LX = 0; LX < Lots; ++LX)
	{
		for (int32 LY = 0; LY < Lots; ++LY)
		{
			// Leave some lots empty for plazas and courtyards.
			if (Rng.FRand() < 0.12f)
			{
				continue;
			}

			const float Jitter = LotSize * 0.06f;
			const float X = CenterX - BlockSize * 0.5f + (LX + 0.5f) * LotSize + Rng.FRandRange(-Jitter, Jitter);
			const float Y = CenterY - BlockSize * 0.5f + (LY + 0.5f) * LotSize + Rng.FRandRange(-Jitter, Jitter);

			UHierarchicalInstancedStaticMeshComponent* Target = nullptr;
			const float Roll = Rng.FRand();
			// Downtown core (near the middle) is towers; the outskirts are low-rise shops.
			if (Norm < 0.42f)
			{
				Target = (Roll < 0.8f) ? Towers.Get() : MidRises.Get();
			}
			else if (Norm < 0.72f)
			{
				Target = (Roll < 0.3f) ? Towers.Get() : MidRises.Get();
			}
			else
			{
				Target = (Roll < 0.5f) ? MidRises.Get() : Shops.Get();
			}

			if (!Target || !Target->GetStaticMesh())
			{
				Target = MidRises->GetStaticMesh() ? MidRises.Get() : Shops.Get();
			}
			if (!Target || !Target->GetStaticMesh())
			{
				continue;
			}

			const FVector Native = Target->GetStaticMesh()->GetBoundingBox().GetExtent() * 2.f;
			const float Usable = LotSize - 300.f; // leave a gap between buildings
			const float Fit = FMath::Min(Usable / FMath::Max(Native.X, 1.f), Usable / FMath::Max(Native.Y, 1.f));
			const float Slim = Rng.FRandRange(0.85f, 1.f);
			const float HeightScale = Rng.FRandRange(0.9f, 1.35f);

			// Buildings sit on the pavement (its top is 15 cm above the road).
			AddInstance(Target, FTransform(
				FRotator(0.f, Rng.FRandRange(0.f, 3.f) * 90.f, 0.f),
				FVector(X, Y, 15.f),
				FVector(Fit * Slim, Fit * Slim, HeightScale)));
		}
	}

	// Street furniture along the block's road edge.
	if (bPlaceStreetLights && StreetLights->GetStaticMesh())
	{
		const int32 Count = FMath::Max(1, FMath::FloorToInt(BlockSize / StreetLightSpacing));
		for (int32 i = 0; i < Count; ++i)
		{
			const float Offset = -BlockSize * 0.5f + (i + 0.5f) * (BlockSize / Count);
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				AddInstance(StreetLights, FTransform(
					FRotator(0.f, Side > 0 ? 180.f : 0.f, 0.f),
					FVector(CenterX + Offset, CenterY + Side * (BlockSize * 0.5f - 120.f), 15.f),
					FVector(1.f)));
			}
		}
	}

	if (bPlaceTrees && Trees->GetStaticMesh() && Rng.FRand() < 0.55f)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			AddInstance(Trees, FTransform(
				FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f),
				FVector(
					CenterX + Rng.FRandRange(-BlockSize * 0.42f, BlockSize * 0.42f),
					CenterY + Rng.FRandRange(-BlockSize * 0.42f, BlockSize * 0.42f),
					15.f),
				FVector(Rng.FRandRange(0.8f, 1.3f))));
		}
	}
}
