#include "UI/OWPlayerHud.h"

#include "Character/OWCharacter.h"
#include "Character/OWVitalsComponent.h"
#include "Core/OWGameMode.h"
#include "Interaction/OWInteractionComponent.h"
#include "UI/OWUIStyle.h"
#include "UI/SOWMinimap.h"
#include "Vehicles/OWVehicle.h"
#include "World/OWCityBlockGenerator.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "OWHud"

namespace
{
	TSharedRef<SWidget> Panel(const TSharedRef<SWidget>& Content)
	{
		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(OWUI::Panel())
			.Padding(FMargin(14.f, 10.f))
			[ Content ];
	}

	TSharedRef<SWidget> Label(const FText& Text)
	{
		return SNew(STextBlock)
			.Font(OWUI::Font(11, FName(TEXT("Regular"))))
			.ColorAndOpacity(OWUI::TextDim())
			.Text(Text);
	}
}

void SOWPlayerHud::Construct(const FArguments& InArgs)
{
	Character = InArgs._OwnerCharacter;
	World = InArgs._World;

	AOWCityBlockGenerator* City = nullptr;
	if (UWorld* WorldPtr = World.Get())
	{
		City = Cast<AOWCityBlockGenerator>(
			UGameplayStatics::GetActorOfClass(WorldPtr, AOWCityBlockGenerator::StaticClass()));
	}

	ChildSlot
	[
		SNew(SOverlay)

		// ---------------- vitals + objective, top left
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(26.f, 24.f))
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot().AutoHeight()
			[
				Panel(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
					[ Label(LOCTEXT("HealthLabel", "HEALTH")) ]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).WidthOverride(220.f).HeightOverride(10.f)
						[
							SNew(SProgressBar)
							.Percent(this, &SOWPlayerHud::GetHealthFraction)
							.FillColorAndOpacity(FLinearColor(0.86f, 0.20f, 0.22f, 1.f))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 4.f)
					[ Label(LOCTEXT("StaminaLabel", "STAMINA")) ]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).WidthOverride(220.f).HeightOverride(10.f)
						[
							SNew(SProgressBar)
							.Percent(this, &SOWPlayerHud::GetStaminaFraction)
							.FillColorAndOpacity(OWUI::Cool())
						]
					])
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
			[
				Panel(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Font(OWUI::Font(13))
						.ColorAndOpacity(OWUI::Accent())
						.Text(this, &SOWPlayerHud::GetObjectiveTitle)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Font(OWUI::Font(12, FName(TEXT("Regular"))))
						.ColorAndOpacity(OWUI::TextDim())
						.Text(this, &SOWPlayerHud::GetObjectiveDistanceText)
					])
			]
		]

		// ---------------- minimap, top right
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(26.f, 24.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 0.f, 2.f, 4.f)
			[ Label(LOCTEXT("DistrictLabel", "DISTRICT 01")) ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SOWMinimap)
				.City(City)
				.World(World)
				.Size(210.f)
			]
		]

		// ---------------- speedometer, bottom right
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(26.f, 0.f, 26.f, 24.f))
		[
			Panel(SNew(STextBlock)
				.Font(OWUI::Font(30))
				.ColorAndOpacity(OWUI::Text())
				.Text(this, &SOWPlayerHud::GetSpeedText))
		]

		// ---------------- interaction prompt, bottom centre
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 0.f, 96.f))
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(OWUI::Panel())
			.Padding(FMargin(16.f, 8.f))
			.Visibility(this, &SOWPlayerHud::GetPromptVisibility)
			[
				SNew(STextBlock)
				.Font(OWUI::Font(15))
				.ColorAndOpacity(OWUI::Accent())
				.Text(this, &SOWPlayerHud::GetPromptText)
			]
		]
	];
}

AOWGameMode* SOWPlayerHud::GetGameMode() const
{
	if (const UWorld* WorldPtr = World.Get())
	{
		return Cast<AOWGameMode>(UGameplayStatics::GetGameMode(WorldPtr));
	}
	return nullptr;
}

TOptional<float> SOWPlayerHud::GetHealthFraction() const
{
	const AOWCharacter* Player = Character.Get();
	const UOWVitalsComponent* Vitals = Player ? Player->GetVitals() : nullptr;
	return Vitals ? Vitals->GetHealthPercent() : 1.f;
}

TOptional<float> SOWPlayerHud::GetStaminaFraction() const
{
	const AOWCharacter* Player = Character.Get();
	const UOWVitalsComponent* Vitals = Player ? Player->GetVitals() : nullptr;
	return Vitals ? Vitals->GetStaminaPercent() : 1.f;
}

FText SOWPlayerHud::GetSpeedText() const
{
	// Speed follows whatever the player is controlling: on foot or behind the wheel.
	float SpeedKmh = -1.f;

	if (const UWorld* WorldPtr = World.Get())
	{
		if (const APlayerController* PC = UGameplayStatics::GetPlayerController(WorldPtr, 0))
		{
			if (const AOWVehicle* Car = Cast<AOWVehicle>(PC->GetPawn()))
			{
				SpeedKmh = Car->GetSpeedKmh();
			}
			else if (const AOWCharacter* Walker = Cast<AOWCharacter>(PC->GetPawn()))
			{
				SpeedKmh = Walker->GetSpeedKmh();
			}
		}
	}

	if (SpeedKmh < 0.f)
	{
		const AOWCharacter* Player = Character.Get();
		if (!Player)
		{
			return FText::GetEmpty();
		}
		SpeedKmh = Player->GetSpeedKmh();
	}

	return FText::Format(LOCTEXT("SpeedValue", "{0} km/h"), FText::AsNumber(FMath::RoundToInt(SpeedKmh)));
}

FText SOWPlayerHud::GetPromptText() const
{
	const AOWCharacter* Player = Character.Get();
	const UOWInteractionComponent* Focus = Player ? Player->GetInteraction() : nullptr;
	return Focus ? Focus->GetFocusedPrompt() : FText::GetEmpty();
}

EVisibility SOWPlayerHud::GetPromptVisibility() const
{
	const AOWCharacter* Player = Character.Get();
	const UOWInteractionComponent* Focus = Player ? Player->GetInteraction() : nullptr;
	return (Focus && Focus->GetFocusedActor()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

FText SOWPlayerHud::GetObjectiveTitle() const
{
	if (const AOWGameMode* Mode = GetGameMode())
	{
		return Mode->GetObjectiveText();
	}
	return FText::GetEmpty();
}

FText SOWPlayerHud::GetObjectiveDistanceText() const
{
	const AOWCharacter* Player = Character.Get();
	const AOWGameMode* Mode = GetGameMode();
	if (!Player || !Mode)
	{
		return FText::GetEmpty();
	}
	if (Mode->IsAllObjectivesComplete())
	{
		return LOCTEXT("AllDone", "All checkpoints reached");
	}
	const float DistanceMetres = Mode->GetObjectiveDistance(Player->GetActorLocation()) / 100.f;
	return FText::Format(LOCTEXT("ObjectiveDistance", "{0} m away"), FText::AsNumber(FMath::RoundToInt(DistanceMetres)));
}

void SOWPlayerHud::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	const AOWCharacter* Player = Character.Get();
	if (!Player)
	{
		return;
	}

	const UOWVitalsComponent* Vitals = Player->GetVitals();
	const float Health = Vitals ? Vitals->GetHealthPercent() : 0.f;
	const float Stamina = Vitals ? Vitals->GetStaminaPercent() : 0.f;
	const float Speed = FMath::RoundToInt(Player->GetSpeedKmh());
	const FText Prompt = GetPromptText();
	const FText Objective = GetObjectiveTitle();
	const FText Distance = GetObjectiveDistanceText();

	if (!FMath::IsNearlyEqual(Health, LastHealth, 0.002f)
		|| !FMath::IsNearlyEqual(Stamina, LastStamina, 0.002f)
		|| !FMath::IsNearlyEqual(Speed, LastSpeed, 0.5f)
		|| !Prompt.EqualTo(LastPrompt)
		|| !Objective.EqualTo(LastObjective)
		|| !Distance.EqualTo(LastObjectiveDistance))
	{
		LastHealth = Health;
		LastStamina = Stamina;
		LastSpeed = Speed;
		LastPrompt = Prompt;
		LastObjective = Objective;
		LastObjectiveDistance = Distance;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

#undef LOCTEXT_NAMESPACE
