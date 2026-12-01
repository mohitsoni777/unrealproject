#include "UI/OWUIStyle.h"

namespace OWUI
{
TSharedRef<SWidget> MenuButton(const FText& Label, FOnClicked OnClicked, int32 FontSize)
{
	FButtonStyle Style;
	Style.SetNormal(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.045f)));
	Style.SetHovered(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.13f)));
	Style.SetPressed(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.20f)));
	Style.SetDisabled(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.02f)));
	Style.SetNormalPadding(FMargin(22.f, 12.f));
	Style.SetPressedPadding(FMargin(22.f, 13.f, 22.f, 11.f));

	return SNew(SButton)
		.ButtonStyle(&Style)
		.Cursor(EMouseCursor::Hand)
		.OnClicked(OnClicked)
		.ContentPadding(FMargin(20.f, 10.f))
		[
			SNew(STextBlock)
			.Font(Font(FontSize))
			.ColorAndOpacity(Text())
			.Text(Label)
		];
}
}
