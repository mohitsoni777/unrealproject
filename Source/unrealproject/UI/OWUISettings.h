#pragma once

#include "CoreMinimal.h"

/**
 * User settings that actually take effect: graphics quality presets, resolution
 * scale and mouse sensitivity. Stored in GameUserSettings.ini so they survive a
 * restart, and applied immediately through console variables.
 */
namespace OWSettings
{
	/** 0 = Low, 1 = Medium, 2 = High, 3 = Ultra. */
	int32 GetQualityPreset();
	void ApplyQualityPreset(int32 PresetIndex);
	void SaveQualityPreset(int32 PresetIndex);

	float GetMouseSensitivity();
	void SetMouseSensitivity(float Value);

	FText GetQualityPresetName(int32 PresetIndex);
}
