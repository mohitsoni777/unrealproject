#include "UI/OWUIStyle.h"

namespace OWUI
{
namespace
{
	/**
	 * SButton keeps a POINTER to the style it is given, so the style must outlive the
	 * widget. Handing it a stack local was a dangling pointer that segfaulted inside
	 * SButton::OnPaint once the stack memory was reused. One static style shared by
	 * every menu button; the brushes are copied into it, so nothing dangles.
	 */
	const FButtonStyle& MenuButtonStyle()
	{
		static const FButtonStyle Style = []()
		{
			FButtonStyle S;
			S.SetNormal(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.045f)));
			S.SetHovered(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.13f)));
			S.SetPressed(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.20f)));
			S.SetDisabled(FSlateColorBrush(FLinearColor(1.f, 1.f, 1.f, 0.02f)));
			S.SetNormalPadding(FMargin(22.f, 12.f));
			S.SetPressedPadding(FMargin(22.f, 13.f, 22.f, 11.f));
			return S;
		}();
		return Style;
	}
}

TSharedRef<SWidget> MenuButton(const FText& Label, FOnClicked OnClicked, int32 FontSize)
{
	return SNew(SButton)
		.ButtonStyle(&MenuButtonStyle())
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
