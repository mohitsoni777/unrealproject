#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SOWSettingsPanel;

DECLARE_DELEGATE(FOWMenuAction);

/** Title screen shown at startup. */
class SOWMainMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SOWMainMenu) {}
		SLATE_EVENT(FOWMenuAction, OnPlay)
		SLATE_EVENT(FOWMenuAction, OnSettings)
		SLATE_EVENT(FOWMenuAction, OnQuit)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FOWMenuAction OnPlay;
	FOWMenuAction OnSettings;
	FOWMenuAction OnQuit;
};

/** In-game pause menu. */
class SOWPauseMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SOWPauseMenu) {}
		SLATE_EVENT(FOWMenuAction, OnResume)
		SLATE_EVENT(FOWMenuAction, OnSettings)
		SLATE_EVENT(FOWMenuAction, OnMainMenu)
		SLATE_EVENT(FOWMenuAction, OnQuit)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FOWMenuAction OnResume;
	FOWMenuAction OnSettings;
	FOWMenuAction OnMainMenu;
	FOWMenuAction OnQuit;
};

/**
 * Graphics + input settings that apply immediately.
 * Quality presets drive Unreal's scalability groups and the resolution scale.
 */
class SOWSettingsPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SOWSettingsPanel) {}
		SLATE_EVENT(FOWMenuAction, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply HandlePreset(int32 Index);
	FText GetPresetValueText() const;
	FText GetSensitivityValueText() const;
	void HandleSensitivityChanged(float Value);

	FOWMenuAction OnBack;
	int32 PresetIndex = 2;
	float Sensitivity = 1.f;
};
