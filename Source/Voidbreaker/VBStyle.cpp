#include "VBStyle.h"

#include "VBTouchArea.h"

#include "Brushes/SlateColorBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace VBStyle
{
namespace
{
FLinearColor FromHex(const TCHAR* Hex)
{
	return FLinearColor(FColor::FromHex(Hex));
}

FSlateFontInfo LoadFont(const TCHAR* File, float Size)
{
	static TMap<FString, TSharedPtr<const FCompositeFont>> Fonts;
	TSharedPtr<const FCompositeFont>& Font = Fonts.FindOrAdd(File);
	if (!Font.IsValid())
	{
		const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Art/Fonts"), FString(File) + TEXT(".ttf"));
		Font = MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	// Slate measures fonts in points: 3/4 of a unit.
	return FSlateFontInfo(Font, U(Size) * 0.75f);
}

TMap<FName, FSlateBrush>& Pictures()
{
	static TMap<FName, FSlateBrush> Brushes;
	return Brushes;
}

struct FPictureInfo
{
	const TCHAR* Name;
	const TCHAR* Folder;
	FMargin Margin; // The part at each edge that does not stretch. Zero draws the picture whole.
};
}

const FPalette& Palette()
{
	static const FPalette Colours{ FromHex(TEXT("36E5F2")), FromHex(TEXT("38CFC1")), FromHex(TEXT("438CFF")), FromHex(TEXT("FF8A36")), FromHex(TEXT("FFC45C")),
		FromHex(TEXT("B9C7D6")), FromHex(TEXT("E6EEF6")), FromHex(TEXT("F2452F")), FromHex(TEXT("050B1A")) };
	return Colours;
}

FText ToText(const std::string& Text) { return FText::FromString(UTF8_TO_TCHAR(Text.c_str())); }

FSlateFontInfo Body(float Size) { return LoadFont(TEXT("Rajdhani-Bold"), Size); }
FSlateFontInfo Light(float Size) { return LoadFont(TEXT("Rajdhani-SemiBold"), Size); }
FSlateFontInfo Title(float Size) { return LoadFont(TEXT("Orbitron-Bold"), Size); }
FSlateFontInfo Film(float Size, bool bStrong) { return LoadFont(bStrong ? TEXT("Jost-Medium") : TEXT("Jost-Regular"), Size); }
FSlateFontInfo Comic(float Size) { return LoadFont(TEXT("Exo2-BlackItalic"), Size); }

void LoadPictures(TArray<TObjectPtr<UTexture2D>>& Textures)
{
	const FMargin Whole(0.f), Corners(0.375f), Sides(0.25f, 0.f);
	TArray<FPictureInfo> Wanted;
	for (const TCHAR* Name : { TEXT("Icon_Hangar"), TEXT("Icon_Weapons"), TEXT("Icon_Missions"), TEXT("Icon_Store"), TEXT("Icon_Upgrade"), TEXT("Icon_Settings"), TEXT("Icon_Radar"),
		TEXT("Icon_Target"), TEXT("Icon_Shield"), TEXT("Icon_Missile"), TEXT("Icon_Laser"), TEXT("Icon_Special"), TEXT("Icon_Speed"), TEXT("Icon_Health"), TEXT("Icon_Armour"),
		TEXT("Icon_Energy"), TEXT("Icon_Currency"), TEXT("Icon_Navigation"), TEXT("Icon_Roll"), TEXT("Icon_Pause"), TEXT("Icon_Lock"), TEXT("Round"), TEXT("RoundOn"), TEXT("RoundHot"),
		TEXT("Stick"), TEXT("Knob"), TEXT("Portrait"), TEXT("NameTab"), TEXT("Logo"), TEXT("LogoScene"), TEXT("BannerWon"), TEXT("BannerLost"),
		TEXT("Portrait_Varkon"), TEXT("Portrait_Drakthul"), TEXT("Portrait_Nyxara"), TEXT("Portrait_Kraevon"), TEXT("Portrait_Zerath"), TEXT("Portrait_Xerathion"),
		TEXT("Portrait_FoundryColossus"), TEXT("Portrait_MawHerald"), TEXT("Portrait_EchoShade"), TEXT("Portrait_HollowCaptain") })
	{
		Wanted.Add({ Name, TEXT("UI"), Whole });
	}
	for (const TCHAR* Name : { TEXT("Panel"), TEXT("PanelSoft"), TEXT("PanelSelected"), TEXT("PanelBoss"), TEXT("Button"), TEXT("ButtonOff"), TEXT("ButtonMain"), TEXT("Tab"), TEXT("TabOn") })
	{
		Wanted.Add({ Name, TEXT("UI"), Corners });
	}
	Wanted.Add({ TEXT("Bar"), TEXT("UI"), Sides });
	Wanted.Add({ TEXT("BarFill"), TEXT("UI"), Sides });
	for (const TCHAR* Name : { TEXT("Captain"), TEXT("Michelle"), TEXT("Bridge") })
	{
		Wanted.Add({ Name, TEXT("People"), Whole });
	}

	Pictures().Reset();
	for (const FPictureInfo& Info : Wanted)
	{
		UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Generated/%s/%s.%s"), Info.Folder, Info.Name, Info.Name));
		if (!Texture)
		{
			continue;
		}
		Textures.Add(Texture);
		FSlateBrush Brush;
		Brush.SetResourceObject(Texture);
		Brush.ImageSize = FVector2f(static_cast<float>(Texture->GetSizeX()), static_cast<float>(Texture->GetSizeY()));
		const bool bStretches = Info.Margin.Left > 0.f;
		Brush.DrawAs = bStretches ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
		Brush.Margin = Info.Margin;
		Pictures().Add(FName(Info.Name), Brush);
	}
}

bool HasPicture(FName Name) { return Pictures().Contains(Name); }

const FSlateBrush* Picture(FName Name)
{
	static const FSlateBrush Nothing = []()
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::NoDrawType;
		return Brush;
	}();
	const FSlateBrush* Found = Pictures().Find(Name);
	return Found ? Found : &Nothing;
}

EVisibility ShowIf(bool bShow, EVisibility Shown) { return bShow ? Shown : EVisibility::Collapsed; }

TSharedRef<SWidget> Image(FName Name, float Width, float Height, float Opacity)
{
	return SNew(SBox).WidthOverride(U(Width)).HeightOverride(U(Height))
	[
		SNew(SImage).Image(Picture(Name)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, Opacity))
	];
}

TSharedRef<SWidget> Icon(FName Name, float Size) { return Image(Name, Size, Size); }

TSharedRef<SWidget> Icon(FBrushSource Source, float Size)
{
	return SNew(SBox).WidthOverride(U(Size)).HeightOverride(U(Size))
	[
		SNew(SImage).Image_Lambda([Source]() { return Source(); })
	];
}

TSharedRef<SWidget> Label(const FText& Text, const FSlateFontInfo& Font, const FLinearColor& Colour)
{
	return SNew(STextBlock).Font(Font).ColorAndOpacity(Colour).Text(Text);
}

TSharedRef<SWidget> Label(FTextSource Text, const FSlateFontInfo& Font, const FLinearColor& Colour)
{
	return SNew(STextBlock).Font(Font).ColorAndOpacity(Colour).Text_Lambda([Text]() { return Text(); });
}

TSharedRef<SWidget> Frame(FName Name, const FMargin& Padding, TSharedRef<SWidget> Content)
{
	return SNew(SBorder).BorderImage(Picture(Name)).Padding(Padding * Unit)[Content];
}

TSharedRef<SWidget> Frame(FBrushSource Source, const FMargin& Padding, TSharedRef<SWidget> Content)
{
	return SNew(SBorder).BorderImage_Lambda([Source]() { return Source(); }).Padding(Padding * Unit)[Content];
}

TSharedRef<SWidget> Bar(float Width, float Height, FFraction Fraction, TFunction<FLinearColor()> Colour)
{
	const float Inner = U(Width) - 6.f;
	return SNew(SBox).WidthOverride(U(Width)).HeightOverride(U(Height))
	[
		SNew(SBorder).BorderImage(Picture(TEXT("Bar"))).Padding(FMargin(3.f, 2.f)).HAlign(HAlign_Left).VAlign(VAlign_Fill)
		[
			// Below a tenth the slanted ends would overlap, so a sliver stays visible until the value is really zero.
			SNew(SBox)
			.Visibility_Lambda([Fraction]() { return Fraction() > 0.f ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
			.WidthOverride_Lambda([Inner, Fraction]() { return FOptionalSize(Inner * FMath::Clamp(Fraction(), 0.06f, 1.f)); })
			[
				SNew(SImage).Image(Picture(TEXT("BarFill"))).ColorAndOpacity_Lambda([Colour]() { return FSlateColor(Colour()); })
			]
		]
	];
}

TSharedRef<SWidget> Solid(const FLinearColor& Colour)
{
	static const FSlateColorBrush White(FLinearColor::White);
	return SNew(SImage).Image(&White).ColorAndOpacity(Colour);
}

TSharedRef<SWidget> Fade(TSharedRef<SWidget> Content, FFraction Opacity)
{
	return SNew(SBorder).BorderImage(Picture(NAME_None)).Padding(0.f).Visibility(EVisibility::SelfHitTestInvisible)
		.ColorAndOpacity_Lambda([Opacity]() { return FLinearColor(1.f, 1.f, 1.f, Opacity()); })
		[
			Content
		];
}

TFunction<void(FName)>& SoundHook()
{
	static TFunction<void(FName)> Hook;
	return Hook;
}

TSharedRef<SWidget> Button(FBrushSource Source, float Width, float Height, TSharedRef<SWidget> Content, TFunction<void()> Action)
{
	return SNew(SBox).WidthOverride(U(Width)).HeightOverride(U(Height))
	[
		SNew(SVBTouchArea).OnPressed(FSimpleDelegate::CreateLambda([Action]()
		{
			if (SoundHook())
			{
				SoundHook()(TEXT("Tap"));
			}
			Action();
		}))
		[
			SNew(SBorder).BorderImage_Lambda([Source]() { return Source(); }).Padding(U(8.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				Content
			]
		]
	];
}

TSharedRef<SWidget> TextButton(const FText& Text, FName FrameName, float Width, float Height, float FontSize, TFunction<void()> Action)
{
	return Button([FrameName]() { return Picture(FrameName); }, Width, Height, Label(Text, Title(FontSize), Palette().White), Action);
}
}
