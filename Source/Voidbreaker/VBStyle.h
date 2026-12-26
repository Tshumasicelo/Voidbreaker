// The look shared by every screen: colours, fonts, pictures and the small building blocks made from them.
//
// Sizes are written for a screen 720 units high and scaled to Unreal's 1080, so they match the design previews.
#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SWidget.h"

#include <string>

class UTexture2D;

namespace VBStyle
{
/** The palette from the art direction. See docs/05-art-direction.md. */
struct FPalette
{
	FLinearColor Cyan, Teal, Blue, Orange, Gold, Silver, White, Red, Navy;
};
const FPalette& Palette();

constexpr float Unit = 1.5f;
constexpr float U(float Size) { return Size * Unit; }

FText ToText(const std::string& Text);

/** Body is for information, Title for headings, and Comic for names and shouting. */
/** Thin, open letters for the opening film. */
FSlateFontInfo Film(float Size, bool bStrong);
FSlateFontInfo Body(float Size);
FSlateFontInfo Light(float Size);
FSlateFontInfo Title(float Size);
FSlateFontInfo Comic(float Size);

/** Loads every picture. Textures receives them, so that they stay in memory. */
void LoadPictures(TArray<TObjectPtr<UTexture2D>>& Textures);

/** A picture drawn whole, such as "Icon_Shield", or a frame that stretches in the middle, such as "Panel". */
const FSlateBrush* Picture(FName Name);
bool HasPicture(FName Name);

EVisibility ShowIf(bool bShow, EVisibility Shown = EVisibility::SelfHitTestInvisible);

using FBrushSource = TFunction<const FSlateBrush*()>;
using FTextSource = TFunction<FText()>;
using FFraction = TFunction<float()>;

TSharedRef<SWidget> Image(FName Name, float Width, float Height, float Opacity = 1.f);
TSharedRef<SWidget> Icon(FName Name, float Size);
TSharedRef<SWidget> Icon(FBrushSource Source, float Size);
TSharedRef<SWidget> Label(const FText& Text, const FSlateFontInfo& Font, const FLinearColor& Colour);
TSharedRef<SWidget> Label(FTextSource Text, const FSlateFontInfo& Font, const FLinearColor& Colour);
TSharedRef<SWidget> Frame(FName Name, const FMargin& Padding, TSharedRef<SWidget> Content);
TSharedRef<SWidget> Frame(FBrushSource Source, const FMargin& Padding, TSharedRef<SWidget> Content);
TSharedRef<SWidget> Bar(float Width, float Height, FFraction Fraction, TFunction<FLinearColor()> Colour);

/** A plain rectangle of colour. */
TSharedRef<SWidget> Solid(const FLinearColor& Colour);

/** Content whose opacity can change while it is shown. */
TSharedRef<SWidget> Fade(TSharedRef<SWidget> Content, FFraction Opacity);

/** Called with the name of a sound when a button is pressed. */
TFunction<void(FName)>& SoundHook();

/** A frame that can be pressed. */
TSharedRef<SWidget> Button(FBrushSource Source, float Width, float Height, TSharedRef<SWidget> Content, TFunction<void()> Action);
TSharedRef<SWidget> TextButton(const FText& Text, FName FrameName, float Width, float Height, float FontSize, TFunction<void()> Action);
}
