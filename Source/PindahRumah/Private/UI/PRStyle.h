// Gaya UI bersama: kayu gelap, bambu, dan huruf besar yang mudah dibaca.
#pragma once

#include "Brushes/SlateRoundedBoxBrush.h"
#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"

#include "Framework/PRGameUserSettings.h"

namespace PR
{
inline float HudScale()
{
    const UPRGameUserSettings* Settings = UPRGameUserSettings::Get();
    return Settings ? FMath::Clamp(Settings->HudScale, 0.75f, 1.6f) : 1.0f;
}
inline FSlateFontInfo Font(int32 Size, bool bBold = false)
{
    return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
}
inline const FSlateBrush* PanelBrush()
{
    static const FSlateRoundedBoxBrush Brush(FLinearColor(0.035f, 0.025f, 0.018f, 0.86f), 10.0f);
    return &Brush;
}
inline const FSlateBrush* CardBrush()
{
    static const FSlateRoundedBoxBrush Brush(FLinearColor(0.10f, 0.07f, 0.045f, 0.92f), 8.0f);
    return &Brush;
}
inline const FSlateBrush* WhiteBrush() { return FCoreStyle::Get().GetBrush("GenericWhiteBox"); }
inline const FButtonStyle* ButtonStyle()
{
    static const FButtonStyle Style = FButtonStyle()
        .SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.23f, 0.13f, 0.06f, 1.0f), 8.0f))
        .SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.42f, 0.25f, 0.10f, 1.0f), 8.0f))
        .SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.60f, 0.38f, 0.14f, 1.0f), 8.0f))
        .SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.07f, 0.06f, 0.8f), 8.0f))
        .SetNormalPadding(FMargin(18.0f, 9.0f))
        .SetPressedPadding(FMargin(18.0f, 10.0f, 18.0f, 8.0f));
    return &Style;
}
inline FLinearColor TextColor() { return FLinearColor(0.96f, 0.93f, 0.86f); }
inline FLinearColor DimColor() { return FLinearColor(0.68f, 0.63f, 0.55f); }
}
