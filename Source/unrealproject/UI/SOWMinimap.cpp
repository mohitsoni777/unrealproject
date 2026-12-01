#include "UI/SOWMinimap.h"

#include "UI/OWUIStyle.h"
#include "World/OWCityBlockGenerator.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void SOWMinimap::Construct(const FArguments& InArgs)
{
	City = InArgs._City;
	World = InArgs._World;
	WidgetSize = InArgs._Size;
}

FVector2D SOWMinimap::ComputeDesiredSize(float) const
{
	return FVector2D(WidgetSize, WidgetSize);
}

int32 SOWMinimap::OnPaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const float Size = FMath::Min(LocalSize.X, LocalSize.Y);
	if (Size <= 1.f)
	{
		return LayerId;
	}

	const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	auto Box = [&](int32 Layer, const FVector2f& Pos, const FVector2f& BoxSize, const FLinearColor& Tint)
	{
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			Layer,
			AllottedGeometry.ToPaintGeometry(BoxSize, FSlateLayoutTransform(Pos)),
			White,
			ESlateDrawEffect::None,
			Tint);
	};

	// Backdrop.
	Box(LayerId, FVector2f::ZeroVector, FVector2f(Size, Size), FLinearColor(0.02f, 0.03f, 0.04f, 0.78f));

	const AOWCityBlockGenerator* CityPtr = City.Get();
	if (!CityPtr)
	{
		return LayerId;
	}

	const float Footprint = CityPtr->GetFootprintSize();
	if (Footprint <= 1.f)
	{
		return LayerId;
	}

	const float Half = Footprint * 0.5f;
	const int32 BlocksX = CityPtr->BlocksX;
	const int32 BlocksY = CityPtr->BlocksY;
	const float BlockSize = CityPtr->BlockSize;
	const float RoadWidth = CityPtr->RoadWidth;
	const float Spacing = BlockSize + RoadWidth;
	const float Scale = Size / Footprint;

	// World -> map. +Y is north and up on screen, so the V axis is flipped.
	auto ToMap = [&](float WorldX, float WorldY) -> FVector2f
	{
		const float U = (WorldX + Half) * Scale;
		const float V = Size - (WorldY + Half) * Scale;
		return FVector2f(U, V);
	};

	// City blocks.
	const FLinearColor BlockTint(0.42f, 0.46f, 0.52f, 0.55f);
	for (int32 bx = 0; bx < BlocksX; ++bx)
	{
		for (int32 by = 0; by < BlocksY; ++by)
		{
			const float CentreX = -Half + RoadWidth + bx * Spacing + BlockSize * 0.5f;
			const float CentreY = -Half + RoadWidth + by * Spacing + BlockSize * 0.5f;

			const FVector2f Min = ToMap(CentreX - BlockSize * 0.5f, CentreY + BlockSize * 0.5f);
			const FVector2f Max = ToMap(CentreX + BlockSize * 0.5f, CentreY - BlockSize * 0.5f);
			const FVector2f Extent = Max - Min;

			if (Extent.X > 0.5f && Extent.Y > 0.5f)
			{
				Box(LayerId + 1, Min, Extent, BlockTint);
			}
		}
	}

	// Player marker.
	if (const UWorld* WorldPtr = World.Get())
	{
		if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(WorldPtr, 0))
		{
			const FVector Location = Pawn->GetActorLocation();
			const float Yaw = Pawn->GetControlRotation().Yaw;

			const FVector2f PlayerPos = ToMap(Location.X, Location.Y);
			const FVector2f MarkerSize(7.f, 7.f);
			Box(LayerId + 3, PlayerPos - MarkerSize * 0.5f, MarkerSize, OWUI::Accent());

			// Facing: a short line out of the marker, forwards is +X at yaw 0.
			const float Rad = FMath::DegreesToRadians(Yaw);
			const FVector2f Forward(FMath::Cos(Rad), -FMath::Sin(Rad));
			TArray<FVector2f> Line;
			Line.Add(PlayerPos);
			Line.Add(PlayerPos + Forward * 16.f);
			FSlateDrawElement::MakeLines(
				OutDrawElements,
				LayerId + 4,
				AllottedGeometry.ToPaintGeometry(),
				Line,
				ESlateDrawEffect::None,
				OWUI::Accent(),
				true,
				2.f);
		}
	}

	// Frame.
	const FLinearColor Edge(1.f, 1.f, 1.f, 0.16f);
	Box(LayerId + 5, FVector2f(0.f, 0.f), FVector2f(Size, 1.f), Edge);
	Box(LayerId + 5, FVector2f(0.f, Size - 1.f), FVector2f(Size, 1.f), Edge);
	Box(LayerId + 5, FVector2f(0.f, 0.f), FVector2f(1.f, Size), Edge);
	Box(LayerId + 5, FVector2f(Size - 1.f, 0.f), FVector2f(1.f, Size), Edge);

	return LayerId + 6;
}
