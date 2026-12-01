#include "UI/OWUISettings.h"

#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* SettingsSection = TEXT("unrealproject.OWSettings");

	void Exec(const TCHAR* Command)
	{
		if (GEngine)
		{
			GEngine->Exec(nullptr, Command);
		}
	}
}

namespace OWSettings
{
int32 GetQualityPreset()
{
	int32 Value = 2; // High
	if (GConfig)
	{
		GConfig->GetInt(SettingsSection, TEXT("QualityPreset"), Value, GGameUserSettingsIni);
	}
	return FMath::Clamp(Value, 0, 3);
}

void ApplyQualityPreset(int32 PresetIndex)
{
	const int32 Level = FMath::Clamp(PresetIndex, 0, 3);

	// Scalability groups drive view distance, shadows, post, textures, effects,
	// foliage and anti-aliasing quality together.
	static const TCHAR* Groups[] = {
		TEXT("sg.ViewDistanceQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.PostProcessQuality"),
		TEXT("sg.TextureQuality"),      TEXT("sg.EffectsQuality"), TEXT("sg.FoliageQuality"),
		TEXT("sg.AntiAliasingQuality"), TEXT("sg.ReflectionQuality")
	};
	for (const TCHAR* Group : Groups)
	{
		Exec(*FString::Printf(TEXT("%s %d"), Group, Level));
	}

	// Resolution scale: this GPU is pixel-bound, so it is the single most effective
	// lever. 100% at Ultra only; lower presets trade sharpness for frame rate.
	static const int32 ScreenPercentage[] = { 71, 78, 88, 100 };
	Exec(*FString::Printf(TEXT("r.ScreenPercentage %d"), ScreenPercentage[Level]));

	// Keep the automated-exposure pass off (it crashed this AMD driver once).
	Exec(TEXT("r.DefaultFeature.AutoExposure 0"));
}

void SaveQualityPreset(int32 PresetIndex)
{
	if (GConfig)
	{
		GConfig->SetInt(SettingsSection, TEXT("QualityPreset"), FMath::Clamp(PresetIndex, 0, 3), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

float GetMouseSensitivity()
{
	float Value = 1.f;
	if (GConfig)
	{
		GConfig->GetFloat(SettingsSection, TEXT("MouseSensitivity"), Value, GGameUserSettingsIni);
	}
	return FMath::Clamp(Value, 0.1f, 4.f);
}

void SetMouseSensitivity(float Value)
{
	if (GConfig)
	{
		GConfig->SetFloat(SettingsSection, TEXT("MouseSensitivity"), FMath::Clamp(Value, 0.1f, 4.f), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

FText GetQualityPresetName(int32 PresetIndex)
{
	switch (FMath::Clamp(PresetIndex, 0, 3))
	{
	case 0: return FText::FromString(TEXT("Low"));
	case 1: return FText::FromString(TEXT("Medium"));
	case 2: return FText::FromString(TEXT("High"));
	default: return FText::FromString(TEXT("Ultra"));
	}
}
}
