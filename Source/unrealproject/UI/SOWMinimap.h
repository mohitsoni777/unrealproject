#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class AOWCityBlockGenerator;

/**
 * Minimap drawn with Slate primitives: the city's block grid, plus the player's
 * position and facing. No texture, no render target, no extra scene render, so it
 * costs essentially nothing and still shows the real layout of the district.
 */
class SOWMinimap : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SOWMinimap)
		: _Size(210.f)
	{}
		SLATE_ARGUMENT(TWeakObjectPtr<AOWCityBlockGenerator>, City)
		SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
		SLATE_ARGUMENT(float, Size)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

private:
	TWeakObjectPtr<AOWCityBlockGenerator> City;
	TWeakObjectPtr<UWorld> World;
	float WidgetSize = 210.f;
};
