#pragma once

#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"

/**
 * Shared look for every menu screen, in one place so the UI stays consistent.
 * Slate-only: no widget assets, so the interface cannot drift out of sync with
 * the code and needs no content imports.
 */
namespace OWUI
{
	// Palette: near-black glass panels, one warm accent, one cool accent.
	inline FLinearColor Panel()        { return FLinearColor(0.030f, 0.034f, 0.042f, 0.94f); }
	inline FLinearColor PanelEdge()    { return FLinearColor(1.f, 1.f, 1.f, 0.08f); }
	inline FLinearColor Accent()       { return FLinearColor(0.98f, 0.72f, 0.28f, 1.f); }
	inline FLinearColor Cool()         { return FLinearColor(0.35f, 0.80f, 0.98f, 1.f); }
	inline FLinearColor Text()         { return FLinearColor(0.94f, 0.95f, 0.97f, 1.f); }
	inline FLinearColor TextDim()      { return FLinearColor(0.62f, 0.65f, 0.70f, 1.f); }

	inline FSlateFontInfo Font(int32 Size, const FName& Typeface = FName(TEXT("Bold")))
	{
		return FCoreStyle::GetDefaultFontStyle(Typeface, Size);
	}

	/** A flat menu button: bright text, subtle highlight on hover, no image assets. */
	TSharedRef<SWidget> MenuButton(const FText& Label, FOnClicked OnClicked, int32 FontSize = 20);
}
