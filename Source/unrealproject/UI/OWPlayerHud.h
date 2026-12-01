#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AOWCharacter;
class AOWGameMode;
class AOWCityBlockGenerator;
class STextBlock;

/**
 * In-game HUD: vitals, objective tracker, minimap, speedometer, interaction prompt.
 *
 * Built in Slate so it needs no widget assets. Values are polled in Tick and the
 * widget repaints only when something the player can see actually changed.
 */
class SOWPlayerHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SOWPlayerHud) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AOWCharacter>, OwnerCharacter)
		SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, World)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	TOptional<float> GetHealthFraction() const;
	TOptional<float> GetStaminaFraction() const;
	FText GetSpeedText() const;
	FText GetPromptText() const;
	EVisibility GetPromptVisibility() const;

	FText GetObjectiveTitle() const;
	FText GetObjectiveDistanceText() const;

	AOWGameMode* GetGameMode() const;

	TWeakObjectPtr<AOWCharacter> Character;
	TWeakObjectPtr<UWorld> World;

	// Last painted values, so Tick can repaint only on change.
	float LastHealth = -1.f;
	float LastStamina = -1.f;
	float LastSpeed = -1.f;
	FText LastPrompt;
	FText LastObjective;
	FText LastObjectiveDistance;
};
