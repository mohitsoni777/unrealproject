#include "UI/SOWMenus.h"

#include "UI/OWUISettings.h"
#include "UI/OWUIStyle.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "OWMenus"

namespace
{
	/** Full-screen dark scrim so menus read on any background. */
	TSharedRef<SWidget> Scrim()
	{
		return SNew(SImage)
			.Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.ColorAndOpacity(FLinearColor(0.01f, 0.012f, 0.016f, 0.86f));
	}

	TSharedRef<SWidget> Title(const FText& Text, int32 Size, const FLinearColor& Color)
	{
		return SNew(STextBlock)
			.Font(OWUI::Font(Size))
			.ColorAndOpacity(Color)
			.Text(Text);
	}

	TSharedRef<SWidget> Caption(const FText& Text)
	{
		return SNew(STextBlock)
			.Font(OWUI::Font(12, FName(TEXT("Regular"))))
			.ColorAndOpacity(OWUI::TextDim())
			.Text(Text);
	}
}

// ---------------------------------------------------------------- main menu

void SOWMainMenu::Construct(const FArguments& InArgs)
{
	OnPlay = InArgs._OnPlay;
	OnSettings = InArgs._OnSettings;
	OnQuit = InArgs._OnQuit;

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ Scrim() ]
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(FMargin(96.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Title(LOCTEXT("Title", "OPEN WORLD"), 62, OWUI::Text()) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 2.f, 0.f, 26.f)
			[
				Caption(LOCTEXT("Subtitle", "DISTRICT 01  ·  VERTICAL SLICE"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[ OWUI::MenuButton(LOCTEXT("Play", "PLAY"), FOnClicked::CreateLambda([this]()
				{
					OnPlay.ExecuteIfBound();
					return FReply::Handled();
				}), 22) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[ OWUI::MenuButton(LOCTEXT("Settings", "SETTINGS"), FOnClicked::CreateLambda([this]()
				{
					OnSettings.ExecuteIfBound();
					return FReply::Handled();
				}), 22) ]
			+ SVerticalBox::Slot().AutoHeight()
			[ OWUI::MenuButton(LOCTEXT("Quit", "QUIT"), FOnClicked::CreateLambda([this]()
				{
					OnQuit.ExecuteIfBound();
					return FReply::Handled();
				}), 22) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 30.f, 0.f, 0.f)
			[
				Caption(LOCTEXT("Hint", "WASD move   ·   Shift sprint   ·   Space jump   ·   Ctrl crouch   ·   E interact   ·   Esc menu"))
			]
		]
	];
}

// ---------------------------------------------------------------- pause menu

void SOWPauseMenu::Construct(const FArguments& InArgs)
{
	OnResume = InArgs._OnResume;
	OnSettings = InArgs._OnSettings;
	OnMainMenu = InArgs._OnMainMenu;
	OnQuit = InArgs._OnQuit;

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ Scrim() ]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(420.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
				.BorderBackgroundColor(OWUI::Panel())
				.Padding(FMargin(30.f, 26.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
					[ Title(LOCTEXT("Paused", "PAUSED"), 34, OWUI::Text()) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[ OWUI::MenuButton(LOCTEXT("Resume", "RESUME"), FOnClicked::CreateLambda([this]()
						{
							OnResume.ExecuteIfBound();
							return FReply::Handled();
						})) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[ OWUI::MenuButton(LOCTEXT("PSettings", "SETTINGS"), FOnClicked::CreateLambda([this]()
						{
							OnSettings.ExecuteIfBound();
							return FReply::Handled();
						})) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[ OWUI::MenuButton(LOCTEXT("MainMenu", "MAIN MENU"), FOnClicked::CreateLambda([this]()
						{
							OnMainMenu.ExecuteIfBound();
							return FReply::Handled();
						})) ]
					+ SVerticalBox::Slot().AutoHeight()
					[ OWUI::MenuButton(LOCTEXT("PQuit", "QUIT"), FOnClicked::CreateLambda([this]()
						{
							OnQuit.ExecuteIfBound();
							return FReply::Handled();
						})) ]
				]
			]
		]
	];
}

// ---------------------------------------------------------------- settings

void SOWSettingsPanel::Construct(const FArguments& InArgs)
{
	OnBack = InArgs._OnBack;
	PresetIndex = OWSettings::GetQualityPreset();
	Sensitivity = OWSettings::GetMouseSensitivity();

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ Scrim() ]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(560.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
				.BorderBackgroundColor(OWUI::Panel())
				.Padding(FMargin(32.f, 26.f))
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 20.f)
					[ Title(LOCTEXT("SettingsTitle", "SETTINGS"), 32, OWUI::Text()) ]

					// Graphics preset
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
					[ Caption(LOCTEXT("GraphicsHeader", "GRAPHICS QUALITY")) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
						[ OWUI::MenuButton(LOCTEXT("Low", "LOW"), FOnClicked::CreateLambda([this]() { return HandlePreset(0); }), 15) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
						[ OWUI::MenuButton(LOCTEXT("Medium", "MEDIUM"), FOnClicked::CreateLambda([this]() { return HandlePreset(1); }), 15) ]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
						[ OWUI::MenuButton(LOCTEXT("High", "HIGH"), FOnClicked::CreateLambda([this]() { return HandlePreset(2); }), 15) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ OWUI::MenuButton(LOCTEXT("Ultra", "ULTRA"), FOnClicked::CreateLambda([this]() { return HandlePreset(3); }), 15) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
					[
						SNew(STextBlock)
						.Font(OWUI::Font(13, FName(TEXT("Regular"))))
						.ColorAndOpacity(OWUI::Cool())
						.Text(this, &SOWSettingsPanel::GetPresetValueText)
					]

					// Mouse sensitivity
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
					[ Caption(LOCTEXT("InputHeader", "MOUSE SENSITIVITY")) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
					[
						SNew(SSlider)
						.Value(Sensitivity / 4.f)
						.OnValueChanged(this, &SOWSettingsPanel::HandleSensitivityChanged)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 22.f)
					[
						SNew(STextBlock)
						.Font(OWUI::Font(13, FName(TEXT("Regular"))))
						.ColorAndOpacity(OWUI::Cool())
						.Text(this, &SOWSettingsPanel::GetSensitivityValueText)
					]

					+ SVerticalBox::Slot().AutoHeight()
					[ OWUI::MenuButton(LOCTEXT("Back", "BACK"), FOnClicked::CreateLambda([this]()
						{
							OnBack.ExecuteIfBound();
							return FReply::Handled();
						})) ]
				]
			]
		]
	];
}

FReply SOWSettingsPanel::HandlePreset(int32 Index)
{
	PresetIndex = FMath::Clamp(Index, 0, 3);
	OWSettings::ApplyQualityPreset(PresetIndex);
	OWSettings::SaveQualityPreset(PresetIndex);
	return FReply::Handled();
}

FText SOWSettingsPanel::GetPresetValueText() const
{
	return FText::Format(
		LOCTEXT("PresetValue", "Active: {0}  ·  resolution scale set per preset"),
		OWSettings::GetQualityPresetName(PresetIndex));
}

FText SOWSettingsPanel::GetSensitivityValueText() const
{
	return FText::Format(LOCTEXT("SensValue", "{0}x"), FText::AsNumber(FMath::RoundToFloat(Sensitivity * 10.f) / 10.f));
}

void SOWSettingsPanel::HandleSensitivityChanged(float Value)
{
	Sensitivity = FMath::Clamp(Value * 4.f, 0.1f, 4.f);
	OWSettings::SetMouseSensitivity(Sensitivity);
}

#undef LOCTEXT_NAMESPACE
