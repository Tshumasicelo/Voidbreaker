#include "VBHudWidget.h"

#include "VBGameMode.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "VoidBreaker"

namespace
{
// Colours sampled from the reference images. See docs/01-inspection.md.
FLinearColor FromHex(const TCHAR* Hex, float Alpha = 1.f)
{
	FLinearColor Colour = FLinearColor(FColor::FromHex(Hex));
	Colour.A = Alpha;
	return Colour;
}

struct FHudStyle
{
	FLinearColor Cyan = FromHex(TEXT("5CC3E4"));
	FLinearColor Gold = FromHex(TEXT("FAB148"));
	FLinearColor Red = FromHex(TEXT("F55641"));
	FLinearColor Green = FromHex(TEXT("6FDC6A"));

	FSlateRoundedBoxBrush Panel{ FromHex(TEXT("12181E"), 0.88f), 10.f, Cyan, 2.f };
	FSlateRoundedBoxBrush Track{ FromHex(TEXT("12181E"), 0.8f), 5.f, FromHex(TEXT("5CC3E4"), 0.4f), 1.f };
	FSlateRoundedBoxBrush Fill{ FLinearColor::White, 4.f };
	FSlateRoundedBoxBrush Round{ FromHex(TEXT("12181E"), 0.5f), 0.f, FromHex(TEXT("5CC3E4"), 0.7f), 3.f };
	FSlateRoundedBoxBrush Knob{ FromHex(TEXT("5CC3E4"), 0.45f), 0.f };
	FSlateRoundedBoxBrush Action{ FromHex(TEXT("294557")), 10.f, Gold, 3.f };
	FSlateRoundedBoxBrush Shade{ FLinearColor(0.f, 0.f, 0.02f, 0.65f), 0.f };

	FHudStyle()
	{
		// Fully rounded ends make circles at any size.
		Round.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
		Knob.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	}
};

const FHudStyle& Style()
{
	static const FHudStyle Instance;
	return Instance;
}

FText ToText(const std::string& Text)
{
	return FText::FromString(UTF8_TO_TCHAR(Text.c_str()));
}

FSlateFontInfo Bold(int32 Size) { return FCoreStyle::GetDefaultFontStyle("Bold", Size); }
FSlateFontInfo Regular(int32 Size) { return FCoreStyle::GetDefaultFontStyle("Regular", Size); }

EVisibility ShowIf(bool bShow, EVisibility Shown = EVisibility::SelfHitTestInvisible)
{
	return bShow ? Shown : EVisibility::Collapsed;
}
}

/** An area that follows one finger, or the mouse. Several can be held at once. */
class SVBTouchArea : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SVBTouchArea) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_EVENT(FSimpleDelegate, OnPressed)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		OnPressed = InArgs._OnPressed;
		ChildSlot[InArgs._Content.Widget];
	}

	bool IsHeld() const { return bHeld; }

	/** From -1 to 1 on each axis, with Y up. Zero when not held. */
	FVector2D GetDirection() const { return bHeld ? Direction : FVector2D::ZeroVector; }

	void Release()
	{
		bHeld = false;
		Direction = FVector2D::ZeroVector;
	}

	virtual FReply OnTouchStarted(const FGeometry& Geometry, const FPointerEvent& Event) override { return Press(Geometry, Event); }
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override { return Press(Geometry, Event); }
	virtual FReply OnTouchMoved(const FGeometry& Geometry, const FPointerEvent& Event) override { return Move(Geometry, Event); }
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override { return Move(Geometry, Event); }
	virtual FReply OnTouchEnded(const FGeometry& Geometry, const FPointerEvent& Event) override { return End(Event); }
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override { return End(Event); }
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override { Release(); }

private:
	FReply Press(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		if (bHeld)
		{
			return FReply::Handled(); // A second finger on the same control does nothing.
		}
		bHeld = true;
		Pointer = Event.GetPointerIndex();
		SetDirection(Geometry, Event);
		OnPressed.ExecuteIfBound();
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	FReply Move(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		if (!bHeld || Event.GetPointerIndex() != Pointer)
		{
			return FReply::Unhandled();
		}
		SetDirection(Geometry, Event);
		return FReply::Handled();
	}

	FReply End(const FPointerEvent& Event)
	{
		if (Event.GetPointerIndex() != Pointer)
		{
			return FReply::Unhandled();
		}
		Release();
		return FReply::Handled().ReleaseMouseCapture();
	}

	void SetDirection(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		const FVector2D Half = FVector2D(Geometry.GetLocalSize()) * 0.5;
		const FVector2D Local = FVector2D(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())) - Half;
		Direction = FVector2D(Local.X / FMath::Max(1.0, Half.X), -Local.Y / FMath::Max(1.0, Half.Y)).GetClampedToMaxSize(1.0);
	}

	FSimpleDelegate OnPressed;
	FVector2D Direction = FVector2D::ZeroVector;
	uint32 Pointer = 0;
	bool bHeld = false;
};

/** Sizes are for a screen 1080 units high. UMG scales them to the device. */
class SVBHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SVBHud) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AVBGameMode>, Game)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Game = InArgs._Game;
		SetVisibility(EVisibility::SelfHitTestInvisible);

		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SSafeZone).Padding(FMargin(36.f, 24.f)).Visibility(EVisibility::SelfHitTestInvisible)
				[
					SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[BuildStatus()]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top)[BuildBossBar()]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top)[BuildTopRight()]
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(20.f, 0.f, 0.f, 104.f)[BuildStick()]
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom)[BuildShipStatus()]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)[BuildButtons()]
				]
			]
			+ SOverlay::Slot()[BuildDialogue()]
			+ SOverlay::Slot()[BuildPause()]
			+ SOverlay::Slot()[BuildResults()]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Bold(24)).ColorAndOpacity(Style().Red).Visibility(EVisibility::HitTestInvisible)
				.Text_Lambda([this]() { return Problem(); })
			]
		];
	}

	virtual void Tick(const FGeometry& Geometry, const double CurrentTime, const float DeltaTime) override
	{
		SCompoundWidget::Tick(Geometry, CurrentTime, DeltaTime);
		if (!InCombat())
		{
			// Controls are hidden, so forget any finger that was on them.
			for (const TSharedPtr<SVBTouchArea>& Area : { Stick, Fire, Missile, Shield, Special })
			{
				Area->Release();
			}
		}
	}

	vb::Input GetInput() const
	{
		vb::Input In;
		const FVector2D Direction = Stick->GetDirection();
		// A small dead zone stops the ship creeping when the thumb rests in the middle.
		if (Direction.Size() > 0.12)
		{
			// Full speed is reached before the edge, so the thumb travels less.
			const FVector2D Boosted = (Direction * 1.4).GetClampedToMaxSize(1.0);
			In.Move = { static_cast<float>(Boosted.X), static_cast<float>(Boosted.Y) };
		}
		In.Fire = Fire->IsHeld();
		In.Missile = Missile->IsHeld();
		In.Shield = Shield->IsHeld();
		In.Special = Special->IsHeld();
		return In;
	}

private:
	const vb::Mission* Get() const { return Game.IsValid() ? Game->GetMission() : nullptr; }

	/** Something the player has to fix, shown in the middle of the screen. */
	FText Problem() const
	{
		if (!Game.IsValid())
		{
			return FText::GetEmpty();
		}
		return Game->HasMaterials() ? FText::FromString(Game->GetLoadError())
			: LOCTEXT("NoMaterials", "The materials are missing. Stop, restart the editor, wait for\n\"textures and materials are ready\" in the Output Log, then press Play.");
	}

	bool Paused() const { return Game.IsValid() && Game->IsMissionPaused(); }

	bool InCombat() const
	{
		const vb::Mission* M = Get();
		return M && !M->InDialogue() && !M->Finished() && !Paused();
	}

	TSharedRef<SWidget> Bar(float Width, float Height, const FLinearColor& Colour, TFunction<float()> Fraction)
	{
		return SNew(SBox).WidthOverride(Width).HeightOverride(Height)
		[
			SNew(SBorder).BorderImage(&Style().Track).Padding(2.f).HAlign(HAlign_Left).VAlign(VAlign_Fill)
			[
				SNew(SBox).WidthOverride_Lambda([Width, Fraction]() { return FOptionalSize((Width - 4.f) * FMath::Clamp(Fraction(), 0.f, 1.f)); })
				[
					SNew(SImage).Image(&Style().Fill).ColorAndOpacity(Colour)
				]
			]
		];
	}

	/** Title, mission, score and multiplier, as in the combat reference. */
	TSharedRef<SWidget> BuildStatus()
	{
		return SNew(SVerticalBox)
			.Visibility_Lambda([this]() { return ShowIf(Get() && !Get()->Finished(), EVisibility::HitTestInvisible); })
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(Bold(36)).ColorAndOpacity(FromHex(TEXT("D6F1FB"))).Text(LOCTEXT("Title", "VOID BREAKER"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 10.f)
			[
				SNew(STextBlock).Font(Bold(17)).ColorAndOpacity(FromHex(TEXT("B9D8E6")))
				.Text_Lambda([this]()
				{
					const vb::Mission* M = Get();
					return M ? FText::Format(LOCTEXT("Mission", "MISSION 0{0} - {1}"), M->GetMission().Number, ToText(M->GetMission().DisplayName)) : FText::GetEmpty();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SBorder).BorderImage(&Style().Panel).Padding(FMargin(22.f, 8.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Bold(14)).ColorAndOpacity(Style().Cyan).Text(LOCTEXT("Score", "SCORE:"))]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(Bold(34)).Text_Lambda([this]() { return Get() ? FText::AsNumber(Get()->GetScore()) : FText::GetEmpty(); })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(34.f, 0.f, 0.f, 0.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock).Font(Bold(32))
							.Text_Lambda([this]() { return Get() ? FText::Format(LOCTEXT("Multiplier", "x{0}"), Get()->GetMultiplier()) : FText::GetEmpty(); })
						]
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Bold(12)).ColorAndOpacity(Style().Cyan).Text(LOCTEXT("MultiplierLabel", "MULTIPLIER"))]
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(STextBlock).Font(Bold(17)).ColorAndOpacity(Style().Green).Text_Lambda([this]() { return ActivePickups(); })
			];
	}

	TSharedRef<SWidget> StatusRow(const FText& Name, const FLinearColor& Colour, TFunction<float()> Fraction)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(92.f)[SNew(STextBlock).Font(Bold(17)).ColorAndOpacity(Colour).Text(Name)]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Bar(190.f, 18.f, Colour, Fraction)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(66.f)[SNew(STextBlock).Font(Bold(17)).Text_Lambda([Fraction]() { return FText::AsPercent(Fraction()); })]
			];
	}

	/** Shield, hull and missiles, below the joystick. */
	TSharedRef<SWidget> BuildShipStatus()
	{
		return SNew(SBorder).BorderImage(&Style().Panel).Padding(FMargin(20.f, 10.f))
			.Visibility_Lambda([this]() { return ShowIf(InCombat(), EVisibility::HitTestInvisible); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[StatusRow(LOCTEXT("Shield", "SHIELD"), Style().Cyan, [this]() { return Get() ? Get()->GetPlayer().Shield / Get()->GetPlayer().MaxShield : 0.f; })]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
					[StatusRow(LOCTEXT("Hull", "HULL"), Style().Green, [this]() { return Get() ? Get()->GetPlayer().Hull / Get()->GetPlayer().MaxHull : 0.f; })]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(Bold(19))
					.Text_Lambda([this]() { return FText::Format(LOCTEXT("Missiles", "MISSILES: {0}"), Get() ? Get()->GetPlayer().Missiles : 0); })
				]
			];
	}

	/** Temporary boosts and the seconds left on each. */
	FText ActivePickups() const
	{
		const vb::Mission* M = Get();
		if (!M)
		{
			return FText::GetEmpty();
		}
		static const struct { vb::EPickupEffect Effect; FText Name; } Names[] = {
			{ vb::EPickupEffect::SpeedMultiplier, LOCTEXT("SpeedBoost", "SPEED") },
			{ vb::EPickupEffect::Invulnerable, LOCTEXT("ShieldBubble", "SHIELD BUBBLE") },
			{ vb::EPickupEffect::ExtraShots, LOCTEXT("Overcharge", "OVERCHARGE") },
			{ vb::EPickupEffect::FireRateMultiplier, LOCTEXT("RapidFire", "RAPID FIRE") },
			{ vb::EPickupEffect::DamageMultiplier, LOCTEXT("DoubleDamage", "DOUBLE DAMAGE") },
		};
		TArray<FText> Lines;
		for (const auto& Entry : Names)
		{
			const float Seconds = M->GetPlayer().EffectSeconds[static_cast<size_t>(Entry.Effect)];
			if (Seconds > 0.f)
			{
				Lines.Add(FText::Format(LOCTEXT("ActivePickup", "{0}  {1}s"), Entry.Name, FMath::CeilToInt32(Seconds)));
			}
		}
		return FText::Join(FText::FromString(TEXT("\n")), Lines);
	}

	/** Eight red segments with the percentage below, as in the combat reference. */
	TSharedRef<SWidget> BuildBossBar()
	{
		constexpr int32 Segments = 8;
		const auto Health = [this]() { return Get() ? Get()->GetBoss().Health / Get()->GetBoss().MaxHealth : 0.f; };
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 i = 0; i < Segments; ++i)
		{
			Row->AddSlot().AutoWidth().Padding(2.f, 0.f)
			[
				Bar(76.f, 26.f, Style().Red, [Health, i]() { return Health() * static_cast<float>(Segments) - static_cast<float>(i); })
			];
		}
		return SNew(SVerticalBox)
			.Visibility_Lambda([this]() { return ShowIf(Get() && Get()->GetBoss().Active, EVisibility::HitTestInvisible); })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Font(Bold(26)).Text_Lambda([this]() { return Get() ? ToText(Get()->GetBoss().Data->DisplayName) : FText::GetEmpty(); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 4.f)
			[
				Row
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Font(Bold(20)).Text_Lambda([Health]() { return FText::Format(LOCTEXT("BossHealth", "HP {0}"), FText::AsPercent(Health())); })
			];
	}

	TSharedRef<SWidget> BuildTopRight()
	{
		return SNew(SVerticalBox).Visibility(EVisibility::SelfHitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SBox).WidthOverride(130.f).HeightOverride(70.f).Visibility_Lambda([this]() { return ShowIf(InCombat()); })
				[
					TextButton(LOCTEXT("PauseButton", "PAUSE"), 18, [this]() { Game->SetMissionPaused(true); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f)
			[
				// Radio messages stay in this corner, clear of the ship and the enemies.
				SNew(SBox).WidthOverride(430.f)
				.Visibility_Lambda([this]() { return ShowIf(InCombat() && Get()->CombatLine(), EVisibility::HitTestInvisible); })
				[
					SNew(SBorder).BorderImage(&Style().Panel).Padding(FMargin(18.f, 12.f))
					[
						SpokenLine(16, 19, [this]() { return Get() ? Get()->CombatLine() : nullptr; })
					]
				]
			];
	}

	TSharedRef<SWidget> SpokenLine(int32 NameSize, int32 TextSize, TFunction<const vb::DialogueLine*()> Line)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(Bold(NameSize)).ColorAndOpacity(Style().Gold)
				.Text_Lambda([Line]() { return Line() ? ToText(Line()->Speaker) : FText::GetEmpty(); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(STextBlock).Font(Regular(TextSize)).AutoWrapText(true)
				.Text_Lambda([Line]() { return Line() ? ToText(Line()->Text) : FText::GetEmpty(); })
			];
	}

	TSharedRef<SWidget> BuildStick()
	{
		return SNew(SBox).WidthOverride(330.f).HeightOverride(330.f).Visibility_Lambda([this]() { return ShowIf(InCombat()); })
		[
			SAssignNew(Stick, SVBTouchArea)
			[
				SNew(SOverlay)
				+ SOverlay::Slot().Padding(20.f)[SNew(SImage).Image(&Style().Round)]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(120.f).HeightOverride(120.f)
					.RenderTransform_Lambda([this]() -> TOptional<FSlateRenderTransform>
					{
						const FVector2D D = Stick.IsValid() ? Stick->GetDirection() : FVector2D::ZeroVector;
						return FSlateRenderTransform(FVector2D(D.X * 90.0, -D.Y * 90.0));
					})
					[
						SNew(SImage).Image(&Style().Knob)
					]
				]
			]
		];
	}

	TSharedRef<SWidget> RoundButton(TSharedPtr<SVBTouchArea>& Area, float Size, const FText& Name, TFunction<FText()> Detail, TFunction<bool()> Ready)
	{
		return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
		[
			SAssignNew(Area, SVBTouchArea)
			[
				SNew(SBorder).BorderImage(&Style().Round).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.BorderBackgroundColor_Lambda([Ready]() { return FSlateColor(Ready() ? FLinearColor::White : FLinearColor(0.4f, 0.4f, 0.4f, 0.7f)); })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Font(Bold(17)).Text(Name)]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Font(Bold(15)).ColorAndOpacity(Style().Gold).Text_Lambda([Detail]() { return Detail(); })
					]
				]
			]
		];
	}

	TSharedRef<SWidget> BuildButtons()
	{
		const auto Player = [this]() -> const vb::Player* { return Get() ? &Get()->GetPlayer() : nullptr; };
		return SNew(SBox).WidthOverride(460.f).HeightOverride(430.f).Visibility_Lambda([this]() { return ShowIf(InCombat()); })
		[
			SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)
			[
				RoundButton(Fire, 220.f, LOCTEXT("Fire", "FIRE"), []() { return FText::GetEmpty(); }, []() { return true; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 236.f, 0.f)
			[
				RoundButton(Shield, 140.f, LOCTEXT("ShieldButton", "SHIELD"),
					[Player]() { return Player() && Player()->ShieldCooldown > 0.f ? FText::AsNumber(FMath::CeilToInt32(Player()->ShieldCooldown)) : LOCTEXT("Ready", "READY"); },
					[Player]() { return Player() && Player()->ShieldCooldown <= 0.f; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 200.f, 156.f)
			[
				RoundButton(Missile, 140.f, LOCTEXT("MissileButton", "MISSILE"),
					[Player]() { return FText::AsNumber(Player() ? Player()->Missiles : 0); },
					[Player]() { return Player() && Player()->Missiles > 0; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 40.f, 236.f)
			[
				RoundButton(Special, 140.f, LOCTEXT("Barrage", "BARRAGE"),
					[Player]() { return Player() && Player()->SpecialCharge < 1.f ? FText::AsPercent(Player()->SpecialCharge) : LOCTEXT("Ready", "READY"); },
					[Player]() { return Player() && Player()->SpecialCharge >= 1.f; })
			]
		];
	}

	TSharedRef<SWidget> TextButton(const FText& Text, int32 FontSize, TFunction<void()> Action)
	{
		return SNew(SVBTouchArea).OnPressed(FSimpleDelegate::CreateLambda([Action]() { Action(); }))
		[
			SNew(SBorder).BorderImage(&Style().Action).Padding(FMargin(24.f, 14.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Bold(FontSize)).Text(Text)
			]
		];
	}

	TSharedRef<SWidget> BuildDialogue()
	{
		return SNew(SOverlay)
			.Visibility_Lambda([this]() { return ShowIf(Get() && Get()->InDialogue()); })
			+ SOverlay::Slot()
			[
				// Tapping anywhere goes to the next line.
				SNew(SVBTouchArea).OnPressed(FSimpleDelegate::CreateLambda([this]()
				{
					if (vb::Mission* M = Game.IsValid() ? Game->GetMission() : nullptr)
					{
						M->NextLine();
					}
				}))
				[
					SNew(SBox).HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(FMargin(170.f, 0.f, 170.f, 50.f))
					[
						SNew(SBorder).BorderImage(&Style().Panel).Padding(FMargin(34.f, 24.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SBox).MinDesiredHeight(120.f)
								[
									SpokenLine(28, 32, [this]() { return Get() ? Get()->CurrentLine() : nullptr; })
								]
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
							[
								SNew(STextBlock).Font(Bold(17)).ColorAndOpacity(Style().Cyan).Text(LOCTEXT("Continue", "TAP TO CONTINUE"))
							]
						]
					]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(40.f)
			[
				TextButton(LOCTEXT("Skip", "SKIP"), 20, [this]()
				{
					if (vb::Mission* M = Game->GetMission())
					{
						M->SkipDialogue();
					}
				})
			];
	}

	TSharedRef<SWidget> Popup(TSharedRef<SWidget> Content)
	{
		return SNew(SBorder).BorderImage(&Style().Shade).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(&Style().Panel).Padding(FMargin(70.f, 44.f))[Content]
		];
	}

	TSharedRef<SWidget> BuildPause()
	{
		return SNew(SBox).Visibility_Lambda([this]() { return ShowIf(Paused()); })
		[
			Popup(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 26.f)
				[
					SNew(STextBlock).Font(Bold(44)).ColorAndOpacity(Style().Cyan).Text(LOCTEXT("Paused", "PAUSED"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f)
				[
					TextButton(LOCTEXT("Resume", "RESUME"), 26, [this]() { Game->SetMissionPaused(false); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f)
				[
					TextButton(LOCTEXT("RestartMission", "RESTART MISSION"), 26, [this]() { Game->RestartMission(); })
				])
		];
	}

	TSharedRef<SWidget> ResultRow(const FText& Name, TFunction<int32(const vb::Payout&)> Value, const FLinearColor& Colour)
	{
		return SNew(SBox).WidthOverride(560.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).Font(Regular(24)).Text(Name)]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock).Font(Bold(24)).ColorAndOpacity(Colour)
				.Text_Lambda([this, Value]() { return FText::AsNumber(Get() ? Value(Get()->GetPayout()) : 0); })
			]
		];
	}

	TSharedRef<SWidget> BuildResults()
	{
		const auto Won = [this]() { return Get() && Get()->GetStage() == vb::EStage::Victory; };
		return SNew(SBox).Visibility_Lambda([this]() { return ShowIf(Get() && Get()->Finished()); })
		[
			Popup(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Bold(50))
					.ColorAndOpacity_Lambda([Won]() { return FSlateColor(Won() ? Style().Gold : Style().Red); })
					.Text_Lambda([Won]() { return Won() ? LOCTEXT("Won", "MISSION ACCOMPLISHED") : LOCTEXT("Lost", "SHIP DESTROYED"); })
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 8.f, 0.f, 26.f)
				[
					SNew(STextBlock).Font(Regular(20))
					.Text_Lambda([Won]()
					{
						return Won() ? LOCTEXT("WonNote", "The Outer Frontier is clear.")
							: LOCTEXT("LostNote", "You keep half of the points from this attempt.");
					})
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
				[ResultRow(LOCTEXT("KillPoints", "Enemies destroyed"), [](const vb::Payout& P) { return P.KillPoints; }, FLinearColor::White)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
				[ResultRow(LOCTEXT("PerformancePoints", "Performance bonus"), [](const vb::Payout& P) { return P.PerformanceBonus; }, FLinearColor::White)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
				[ResultRow(LOCTEXT("ClearPoints", "Mission clear bonus"), [](const vb::Payout& P) { return P.ClearBonus; }, FLinearColor::White)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 28.f)
				[ResultRow(LOCTEXT("TotalPoints", "Points earned"), [](const vb::Payout& P) { return P.Total; }, Style().Gold)]
				+ SVerticalBox::Slot().AutoHeight()
				[
					TextButton(LOCTEXT("PlayAgain", "PLAY AGAIN"), 28, [this]() { Game->RestartMission(); })
				])
		];
	}

	TWeakObjectPtr<AVBGameMode> Game;
	TSharedPtr<SVBTouchArea> Stick, Fire, Missile, Shield, Special;
};

TSharedRef<SWidget> UVBHudWidget::RebuildWidget()
{
	const UWorld* World = GetWorld();
	AVBGameMode* Game = World ? World->GetAuthGameMode<AVBGameMode>() : nullptr;
	return SAssignNew(Hud, SVBHud).Game(TWeakObjectPtr<AVBGameMode>(Game));
}

void UVBHudWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Hud.Reset();
}

vb::Input UVBHudWidget::GetTouchInput() const
{
	return Hud.IsValid() ? Hud->GetInput() : vb::Input();
}

#undef LOCTEXT_NAMESPACE
