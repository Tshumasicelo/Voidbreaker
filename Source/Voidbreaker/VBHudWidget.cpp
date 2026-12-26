#include "VBHudWidget.h"

#include "VBGameMode.h"
#include "VBMenu.h"
#include "VBSounds.h"
#include "VBStyle.h"
#include "VBTouchArea.h"

#include "Core/VBOpening.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "VoidBreaker"

using namespace VBStyle;

namespace
{
const FName CaptainName(TEXT("CAPTAIN ASPECT")), MichelleName(TEXT("MRS. MICHELLE"));

FName SpeakerName(const vb::DialogueLine& Line) { return FName(UTF8_TO_TCHAR(Line.Speaker.c_str())); }

/** The picture for a speaker, or none. */
FName PortraitFor(FName Speaker)
{
	static const TMap<FName, FName> Portraits = {
		{ CaptainName, TEXT("Captain") }, { MichelleName, TEXT("Michelle") }, { TEXT("VARKON"), TEXT("Portrait_Varkon") }, { TEXT("DRAK'THUL"), TEXT("Portrait_Drakthul") },
		{ TEXT("NYXARA"), TEXT("Portrait_Nyxara") }, { TEXT("KRAEVON"), TEXT("Portrait_Kraevon") }, { TEXT("ZERATH"), TEXT("Portrait_Zerath") },
		{ TEXT("XERATHION"), TEXT("Portrait_Xerathion") }, { TEXT("FOUNDRY COLOSSUS"), TEXT("Portrait_FoundryColossus") }, { TEXT("MAW HERALD"), TEXT("Portrait_MawHerald") },
		{ TEXT("ECHO SHADE"), TEXT("Portrait_EchoShade") }, { TEXT("HOLLOW CAPTAIN"), TEXT("Portrait_HollowCaptain") },
	};
	const FName* Found = Portraits.Find(Speaker);
	return Found ? *Found : NAME_None;
}
}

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
				SNew(SSafeZone).Padding(FMargin(U(24.f), U(14.f))).Visibility(EVisibility::SelfHitTestInvisible)
				[
					SNew(SOverlay).Visibility_Lambda([this]() { return ShowIf(Get() && !InBridgeScene() && !Get()->Finished()); })
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[BuildStatus()]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top)[BuildBossBar()]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top)[BuildTopRight()]
					+ SOverlay::Slot().VAlign(VAlign_Bottom)
					[
						// Left-handed players get the same row in the opposite order.
						SAssignNew(ControlRow, SHorizontalBox)
						.Visibility_Lambda([this]() { return ShowIf(InCombat()); })
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[Straight(BuildStick())]
						+ SHorizontalBox::Slot().FillWidth(1.f)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[Straight(BuildButtons())]
					]
				]
			]
			+ SOverlay::Slot()[BuildDialogue()]
			+ SOverlay::Slot()[BuildPause()]
			+ SOverlay::Slot()[BuildResults()]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this]() { return ShowIf(Game.IsValid() && Game->IsInMenu()); })[SNew(SVBMenu).Game(Game)]
			]
			+ SOverlay::Slot()[BuildOpening()]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).Visibility_Lambda([this]() { return ShowIf(!Problem().IsEmpty(), EVisibility::HitTestInvisible); })
				[
					Label([this]() { return Problem(); }, Body(20.f), Palette().Gold)
				]
			]
		];
	}

	virtual void Tick(const FGeometry& Geometry, const double CurrentTime, const float DeltaTime) override
	{
		SCompoundWidget::Tick(Geometry, CurrentTime, DeltaTime);
		if (!InCombat())
		{
			// Controls are hidden, so forget any finger that was on them.
			for (const TSharedPtr<SVBTouchArea>& Area : { Stick, Fire, Missile, Shield, Special, Roll })
			{
				Area->Release();
			}
		}
		const bool bLeftHanded = Game.IsValid() && Game->GetProfile() && Game->GetProfile()->LeftHanded;
		ControlRow->SetFlowDirectionPreference(bLeftHanded ? EFlowDirectionPreference::RightToLeft : EFlowDirectionPreference::LeftToRight);
		FollowDialogue();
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
		In.Roll = Roll->IsHeld();
		return In;
	}

private:
	vb::Mission* Get() const { return Game.IsValid() ? Game->GetMission() : nullptr; }
	const vb::Player* Player() const { return Get() ? &Get()->GetPlayer() : nullptr; }
	bool Paused() const { return Game.IsValid() && Game->IsMissionPaused(); }

	bool InCombat() const
	{
		const vb::Mission* M = Get();
		return M && !M->InDialogue() && !M->Finished() && !Paused();
	}

	/** Briefing and debriefing play on the bridge. Boss scenes play in space. */
	bool InBridgeScene() const
	{
		return Get() && (Get()->GetStage() == vb::EStage::Intro || Get()->GetStage() == vb::EStage::Complete);
	}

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

	/** Keeps the inside of a control the normal way round in the left-handed layout. */
	static TSharedRef<SWidget> Straight(TSharedRef<SWidget> Content)
	{
		const TSharedRef<SBox> Box = SNew(SBox).Visibility(EVisibility::SelfHitTestInvisible)[Content];
		Box->SetFlowDirectionPreference(EFlowDirectionPreference::LeftToRight);
		return Box;
	}

	// ---- Combat ----

	TSharedRef<SWidget> BuildStatus()
	{
		return SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight()[Image(TEXT("Logo"), 186.f, 80.f)]
			+ SVerticalBox::Slot().AutoHeight().Padding(U(10.f), 0.f, 0.f, U(6.f))
			[
				Label([this]()
				{
					const vb::Mission* M = Get();
					return M ? FText::Format(LOCTEXT("Mission", "MISSION 0{0} - {1}"), M->GetMission().Number, ToText(M->GetMission().DisplayName)) : FText::GetEmpty();
				}, Title(12.f), Palette().Silver)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				Frame(TEXT("PanelSoft"), FMargin(18.f, 10.f), SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("Score", "SCORE"), Body(12.f), Palette().Teal)]
						+ SVerticalBox::Slot().AutoHeight()[Label([this]() { return FText::AsNumber(Get() ? Get()->GetScore() : 0); }, Body(27.f), Palette().White)]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(U(22.f), 0.f, 0.f, 0.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							Label([this]() { return FText::Format(LOCTEXT("Multiplier", "x{0}"), Get() ? Get()->GetMultiplier() : 1); }, Body(26.f), Palette().Gold)
						]
						+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("MultiplierLabel", "MULTIPLIER"), Body(10.f), Palette().Teal)]
					])
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(U(4.f), U(8.f), 0.f, 0.f)[BuildPickups()];
	}

	/** One line for each temporary boost, with the seconds left on it. */
	TSharedRef<SWidget> BuildPickups()
	{
		const struct { vb::EPickupEffect Effect; FName IconName; FText Name; } Boosts[] = {
			{ vb::EPickupEffect::SpeedMultiplier, TEXT("Icon_Speed"), LOCTEXT("SpeedBoost", "SPEED") },
			{ vb::EPickupEffect::Invulnerable, TEXT("Icon_Shield"), LOCTEXT("ShieldBubble", "SHIELD BUBBLE") },
			{ vb::EPickupEffect::ExtraShots, TEXT("Icon_Laser"), LOCTEXT("Overcharge", "OVERCHARGE") },
			{ vb::EPickupEffect::FireRateMultiplier, TEXT("Icon_Energy"), LOCTEXT("RapidFire", "RAPID FIRE") },
			{ vb::EPickupEffect::DamageMultiplier, TEXT("Icon_Special"), LOCTEXT("DoubleDamage", "DOUBLE DAMAGE") },
		};
		const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		for (const auto& Boost : Boosts)
		{
			const size_t Index = static_cast<size_t>(Boost.Effect);
			const auto Seconds = [this, Index]() { return Player() ? Player()->EffectSeconds[Index] : 0.f; };
			List->AddSlot().AutoHeight().Padding(0.f, U(3.f), 0.f, 0.f)
			[
				SNew(SHorizontalBox).Visibility_Lambda([Seconds]() { return ShowIf(Seconds() > 0.f, EVisibility::HitTestInvisible); })
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(Boost.IconName, 30.f)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(6.f), 0.f)[Label(Boost.Name, Body(15.f), Palette().White)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Label([Seconds]() { return FText::Format(LOCTEXT("SecondsLeft", "{0}s"), FMath::CeilToInt32(Seconds())); }, Body(15.f), Palette().Gold)
				]
			];
		}
		return List;
	}

	TSharedRef<SWidget> BuildBossBar()
	{
		constexpr int32 Segments = 8;
		const auto Health = [this]() { return Get() && Get()->GetBoss().Data ? Get()->GetBoss().Health / Get()->GetBoss().MaxHealth : 0.f; };
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 i = 0; i < Segments; ++i)
		{
			Row->AddSlot().AutoWidth().Padding(U(1.f), 0.f)
			[
				Bar(55.f, 16.f, [Health, i]() { return Health() * static_cast<float>(Segments) - static_cast<float>(i); }, []() { return Palette().Red; })
			];
		}
		return SNew(SBox).Visibility_Lambda([this]() { return ShowIf(Get() && Get()->GetBoss().Active, EVisibility::HitTestInvisible); })
		[
			Frame(TEXT("PanelBoss"), FMargin(26.f, 14.f), SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					Label([this]() { return Get() && Get()->GetBoss().Data ? ToText(Get()->GetBoss().Data->DisplayName) : FText::GetEmpty(); }, Title(17.f), Palette().White)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(6.f), 0.f, U(4.f))[Row]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					Label([this, Health]()
					{
						const int32 Parts = Get() ? static_cast<int32>(Get()->GetBoss().Parts.size()) : 0;
						return Parts > 0 ? FText::Format(LOCTEXT("BossArmour", "ARMOUR: {0} LEFT"), Parts) : FText::Format(LOCTEXT("BossHealth", "HULL {0}"), FText::AsPercent(Health()));
					}, Body(15.f), Palette().White)
				])
		];
	}

	/** The pause button with radio messages under it, clear of the ship and of the boss bar. */
	TSharedRef<SWidget> BuildTopRight()
	{
		const auto Line = [this]() { return InCombat() ? Get()->CombatLine() : nullptr; };
		return SNew(SVerticalBox).Visibility_Lambda([this]() { return ShowIf(InCombat()); })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				Button([]() { return Picture(TEXT("Round")); }, 64.f, 64.f, Icon(TEXT("Icon_Pause"), 30.f), [this]() { Game->SetMissionPaused(true); })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, U(14.f), 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(U(360.f)).Visibility_Lambda([Line]() { return ShowIf(Line() != nullptr, EVisibility::HitTestInvisible); })
				[
					Frame(TEXT("Panel"), FMargin(14.f, 12.f), SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, U(12.f), 0.f)
						[
							Icon([Line]()
							{
								const FName Portrait = Line() ? PortraitFor(SpeakerName(*Line())) : NAME_None;
								return Picture(HasPicture(Portrait) ? Portrait : FName(TEXT("Icon_Radar")));
							}, 62.f)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[Label([Line]() { return Line() ? ToText(Line()->Speaker) : FText::GetEmpty(); }, Body(15.f), Palette().Gold)]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock).Font(Light(17.f)).ColorAndOpacity(Palette().White).AutoWrapText(true)
								.Text_Lambda([Line]() { return Line() ? ToText(Line()->Text) : FText::GetEmpty(); })
							]
						])
				]
			];
	}

	TSharedRef<SWidget> StatusRow(FName IconName, FFraction Fraction, TFunction<FLinearColor()> Colour)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(IconName, 26.f)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(8.f), 0.f)[Bar(150.f, 15.f, Fraction, Colour)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(U(48.f))[Label([Fraction]() { return FText::AsPercent(Fraction()); }, Body(17.f), Palette().White)]
			];
	}

	/** The joystick, with shield, hull and missiles below it. */
	TSharedRef<SWidget> BuildStick()
	{
		const auto ShieldPart = [this]() { return Player() ? Player()->Shield / Player()->MaxShield : 0.f; };
		const auto HullPart = [this]() { return Player() ? Player()->Hull / Player()->MaxHull : 0.f; };
		return SNew(SVerticalBox).Visibility(EVisibility::SelfHitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(U(24.f), 0.f, 0.f, U(4.f))
			[
				SNew(SBox).WidthOverride(U(208.f)).HeightOverride(U(208.f))
				[
					SAssignNew(Stick, SVBTouchArea)
					[
						SNew(SOverlay)
						+ SOverlay::Slot().Padding(U(8.f))[SNew(SImage).Image(Picture(TEXT("Stick")))]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(SBox).WidthOverride(U(82.f)).HeightOverride(U(82.f))
							.RenderTransform_Lambda([this]() -> TOptional<FSlateRenderTransform>
							{
								const FVector2D D = Stick.IsValid() ? Stick->GetDirection() : FVector2D::ZeroVector;
								return FSlateRenderTransform(FVector2D(D.X * U(56.f), -D.Y * U(56.f)));
							})
							[
								SNew(SImage).Image(Picture(TEXT("Knob")))
							]
						]
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SBox).Visibility(EVisibility::HitTestInvisible)
				[
					Frame(TEXT("PanelSoft"), FMargin(16.f, 11.f), SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[StatusRow(TEXT("Icon_Shield"), ShieldPart, []() { return Palette().Cyan; })]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(3.f), 0.f, 0.f)
							[StatusRow(TEXT("Icon_Armour"), HullPart, [HullPart]() { return HullPart() > 0.35f ? Palette().Silver : Palette().Orange; })]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(8.f), 0.f)[Icon(TEXT("Icon_Missile"), 38.f)]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SBox).MinDesiredWidth(U(30.f))[Label([this]() { return FText::AsNumber(Player() ? Player()->Missiles : 0); }, Body(27.f), Palette().White)]
						])
				]
			];
	}

	TSharedRef<SWidget> RoundButton(TSharedPtr<SVBTouchArea>& Area, float Size, FName IconName, FBrushSource Back, FTextSource Detail, TFunction<bool()> Ready)
	{
		return SNew(SBox).WidthOverride(U(Size)).HeightOverride(U(Size))
		[
			SAssignNew(Area, SVBTouchArea)
			[
				Fade(SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SImage).Image_Lambda([Back]() { return Back(); })]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Icon(IconName, Size * 0.56f)]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, U(Size * 0.1f))
				[
					Label(Detail, Body(FMath::Max(12.f, Size * 0.14f)), Palette().Gold)
				], [Ready]() { return Ready() ? 1.f : 0.62f; })
			]
		];
	}

	TSharedRef<SWidget> BuildButtons()
	{
		const auto Plain = []() { return Picture(TEXT("Round")); };
		const auto Charged = [this]() { return Player() && Player()->SpecialCharge >= 1.f; };
		return SNew(SBox).WidthOverride(U(290.f)).HeightOverride(U(300.f)).Visibility(EVisibility::SelfHitTestInvisible)
		[
			SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, U(10.f), U(18.f))
			[
				RoundButton(Fire, 146.f, TEXT("Icon_Laser"), [this]() { return Picture(Fire.IsValid() && Fire->IsHeld() ? TEXT("RoundOn") : TEXT("Round")); },
					[]() { return FText::GetEmpty(); }, []() { return true; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, U(170.f), 0.f)
			[
				RoundButton(Shield, 98.f, TEXT("Icon_Shield"), [this]() { return Picture(Player() && Player()->ShieldActive > 0.f ? TEXT("RoundOn") : TEXT("Round")); },
					[this]() { return Player() && Player()->ShieldCooldown > 0.f ? FText::AsNumber(FMath::CeilToInt32(Player()->ShieldCooldown)) : FText::GetEmpty(); },
					[this]() { return Player() && (Player()->ShieldCooldown <= 0.f || Player()->ShieldActive > 0.f); })
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, U(170.f), U(108.f))
			[
				RoundButton(Missile, 98.f, TEXT("Icon_Missile"), Plain, [this]() { return FText::AsNumber(Player() ? Player()->Missiles : 0); },
					[this]() { return Player() && Player()->Missiles > 0; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, U(66.f), U(176.f))
			[
				RoundButton(Special, 104.f, TEXT("Icon_Special"), [Charged]() { return Picture(Charged() ? TEXT("RoundHot") : TEXT("Round")); },
					[this, Charged]() { return Charged() ? ToText(Get()->GetLoadout().Ship.SpecialName) : FText::AsPercent(Player() ? Player()->SpecialCharge : 0.f); }, Charged)
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, U(178.f), U(214.f))
			[
				RoundButton(Roll, 84.f, TEXT("Icon_Roll"), [this]() { return Picture(Player() && Player()->RollLeft > 0.f ? TEXT("RoundOn") : TEXT("Round")); },
					[this]() { return Player() && Player()->RollCooldown > 0.f ? FText::AsNumber(FMath::CeilToInt32(Player()->RollCooldown)) : FText::GetEmpty(); },
					[this]() { return Player() && (Player()->RollCooldown <= 0.f || Player()->RollLeft > 0.f); })
			]
		];
	}

	// ---- Dialogue ----

	/** One side of the conversation. It keeps its last line, so both sides can be read. */
	struct FSide
	{
		FName Speaker;
		FText Text;
		bool bTalking = false;
	};

	/** Works out who is on each side. The Captain is on the left and everyone else is on the right. */
	void FollowDialogue()
	{
		const vb::Mission* M = Get();
		const vb::DialogueLine* Line = M ? M->CurrentLine() : nullptr;
		if (!Line)
		{
			ShownText.clear();
			return;
		}
		const bool bNewScene = ShownText.empty() || ShownStage != M->GetStage();
		if (!bNewScene && ShownText == Line->Text)
		{
			return;
		}
		ShownText = Line->Text;
		if (bNewScene)
		{
			ShownStage = M->GetStage();
			Left = { CaptainName, FText::GetEmpty(), false };
			Right = { MichelleName, FText::GetEmpty(), false };
		}
		const FName Speaker = SpeakerName(*Line);
		const bool bCaptain = Speaker == CaptainName;
		FSide& Talking = bCaptain ? Left : Right;
		Talking = { Speaker, ToText(Line->Text), true };
		(bCaptain ? Right : Left).bTalking = false;
	}

	TSharedRef<SWidget> BuildSide(const FSide& Side, bool bLeft)
	{
		const FSide* S = &Side;
		const auto Spoken = [S]() { return ShowIf(!S->Text.IsEmpty()); };
		const TSharedRef<SWidget> Portrait = SNew(SBox).WidthOverride(U(142.f)).HeightOverride(U(142.f))
			.Visibility_Lambda([S]() { return ShowIf(HasPicture(PortraitFor(S->Speaker))); })
			[
				SNew(SOverlay)
				+ SOverlay::Slot().Padding(U(9.f))[SNew(SImage).Image_Lambda([S]() { return Picture(PortraitFor(S->Speaker)); })]
				+ SOverlay::Slot()[SNew(SImage).Image(Picture(TEXT("Portrait")))]
			];
		const TSharedRef<SWidget> Panel = SNew(SBox).WidthOverride(U(450.f)).HeightOverride(U(132.f)).Visibility_Lambda(Spoken)
			[
				SNew(SOverlay)
				+ SOverlay::Slot().Padding(0.f, U(16.f), 0.f, 0.f)
				[
					Frame([S]() { return Picture(S->bTalking ? TEXT("PanelSelected") : TEXT("PanelSoft")); }, FMargin(24.f, 26.f, 24.f, 12.f),
						SNew(STextBlock).Font(Light(21.f)).ColorAndOpacity(Palette().White).AutoWrapText(true).Text_Lambda([S]() { return S->Text; }))
				]
				+ SOverlay::Slot().HAlign(bLeft ? HAlign_Left : HAlign_Right).VAlign(VAlign_Top).Padding(U(16.f), 0.f)
				[
					SNew(SBox).WidthOverride(U(220.f)).HeightOverride(U(38.f))
					[
						SNew(SOverlay)
						+ SOverlay::Slot()[SNew(SImage).Image(Picture(TEXT("NameTab")))]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Label([S]() { return FText::FromName(S->Speaker); }, Comic(18.f), Palette().Navy)]
					]
				]
			];
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Bottom)[bLeft ? Portrait : Panel];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Bottom)[bLeft ? Panel : Portrait];
		return Fade(Row, [S]() { return S->bTalking ? 1.f : 0.55f; });
	}

	TSharedRef<SWidget> BuildDialogue()
	{
		const auto Won = [this]() { return Get() && Get()->GetStage() == vb::EStage::Complete; };
		const TSharedRef<SWidget> Scene = SNew(SOverlay)
			.Visibility_Lambda([this]() { return ShowIf(InBridgeScene(), EVisibility::HitTestInvisible); })
			+ SOverlay::Slot()[Solid(Palette().Navy)]
			// The bridge picture is 2000 x 606. It fills the width and keeps its shape.
			+ SOverlay::Slot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(0.f, U(76.f), 0.f, 0.f)[Image(TEXT("Bridge"), 1280.f, 388.f)]
			+ SOverlay::Slot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(0.f, U(16.f), 0.f, 0.f)
			[
				SNew(SHorizontalBox).Visibility_Lambda([Won]() { return ShowIf(!Won()); })
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, U(16.f), 0.f)
				[
					Label([this]() { return FText::Format(LOCTEXT("MissionNumber", "MISSION 0{0}"), Get() ? Get()->GetMission().Number : 1); }, Body(16.f), Palette().Teal)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Label([this]() { return Get() ? ToText(Get()->GetMission().DisplayName) : FText::GetEmpty(); }, Title(24.f), Palette().White)
				]
			]
			+ SOverlay::Slot().VAlign(VAlign_Top).HAlign(HAlign_Center)
			[
				SNew(SBox).Visibility_Lambda([Won]() { return ShowIf(Won()); })[Image(TEXT("BannerWon"), 560.f, 117.f)]
			];

		return SNew(SOverlay)
			.Visibility_Lambda([this]() { return ShowIf(Get() && Get()->InDialogue()); })
			+ SOverlay::Slot()[Scene]
			+ SOverlay::Slot()
			[
				// Tapping anywhere goes to the next line.
				SNew(SVBTouchArea).OnPressed(FSimpleDelegate::CreateLambda([this]()
				{
					if (vb::Mission* M = Get())
					{
						M->NextLine();
						SoundHook()(TEXT("Talk"));
					}
				}))
				[
					SNew(SSafeZone).Padding(FMargin(U(30.f), U(20.f)))
					[
						SNew(SOverlay)
						+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, U(12.f))[BuildSide(Left, true)]
						+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, U(12.f))[BuildSide(Right, false)]
						+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)[Label(LOCTEXT("Continue", "TAP TO CONTINUE"), Body(14.f), Palette().Teal)]
					]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(U(28.f), U(12.f))
			[
				TextButton(LOCTEXT("Skip", "SKIP"), TEXT("Button"), 120.f, 52.f, 16.f, [this]()
				{
					if (vb::Mission* M = Get())
					{
						M->SkipDialogue();
					}
				})
			];
	}

	// ---- Opening film ----

	float FilmTime() const { return Game.IsValid() ? Game->GetOpeningTime() : -1.f; }

	const vb::DialogueLine* FilmLine() const
	{
		const int32 Index = vb::Opening::Line(FilmTime());
		return Index >= 0 && Index < static_cast<int32>(FilmLines.size()) ? &FilmLines[static_cast<size_t>(Index)] : nullptr;
	}

	/** Words whose letters drift apart while light crosses them. */
	TSharedRef<SWidget> BuildWords(const vb::Opening::Words& Card)
	{
		const vb::Opening::Words* Shown = &Card;
		const FString Text = UTF8_TO_TCHAR(Card.Text);
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 i = 0; i < Text.Len(); ++i)
		{
			const float Place = static_cast<float>(i) / static_cast<float>(FMath::Max(1, Text.Len() - 1));
			const TSharedRef<SOverlay> Letter = SNew(SOverlay);
			if (Card.Crossing)
			{
				// The edge of an unlit letter, drawn as an outline around nothing.
				FSlateFontInfo Edge = Film(Card.Size, true);
				Edge.OutlineSettings.OutlineSize = 1;
				Edge.OutlineSettings.OutlineColor = FLinearColor(0.19f, 0.13f, 0.09f, 1.f);
				Letter->AddSlot()
				[
					Fade(SNew(STextBlock).Font(Edge).ColorAndOpacity(FLinearColor::Black).Text(FText::FromString(Text.Mid(i, 1))),
						[this, Shown]() { return vb::Opening::LetterEdge(*Shown, FilmTime()); })
				];
			}
			Letter->AddSlot()
			[
				SNew(STextBlock).Font(Film(Card.Size, Card.Crossing)).Text(FText::FromString(Text.Mid(i, 1)))
				.ColorAndOpacity_Lambda([this, Shown, Place]()
				{
					// Dark letters are clear, not black, so that the edge behind them shows.
					const vb::Colour Light = vb::Opening::LetterLight(*Shown, FilmTime(), Place);
					const float Most = FMath::Max3(Light.R, Light.G, Light.B);
					const auto Part = [Most](float Value) { return static_cast<uint8>(FMath::RoundToInt32(255.f * Value / FMath::Max(0.001f, Most))); };
					FLinearColor Colour(FColor(Part(Light.R), Part(Light.G), Part(Light.B))); // Screen colours to linear.
					Colour.A = Most;
					return FSlateColor(Colour);
				})
			];
			Row->AddSlot().AutoWidth()
			[
				SNew(SBox).Padding_Lambda([this, Shown]() { return FMargin(U(Shown->Size * vb::Opening::Spread(*Shown, FilmTime()) * 0.5f), 0.f); })
				[
					Letter
				]
			];
		}
		// Two flexible spaces hold the words at their height on every screen shape.
		return SNew(SVerticalBox).Visibility_Lambda([this, Shown]() { return ShowIf(FilmTime() >= Shown->From && FilmTime() <= Shown->To, EVisibility::HitTestInvisible); })
			+ SVerticalBox::Slot().FillHeight(Card.Across)[SNew(SSpacer)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Row]
			+ SVerticalBox::Slot().FillHeight(1.f - Card.Across)[SNew(SSpacer)];
	}

	TSharedRef<SWidget> BuildOpening()
	{
		if (Game.IsValid())
		{
			FilmLines = Game->GetData().Scene(0, "Opening");
		}
		const auto Line = [this]() { return FilmLine(); };
		FSlateFontInfo SpeakerFont = Film(17.f, true);
		SpeakerFont.LetterSpacing = 420;
		const TSharedRef<SWidget> Bridge = SNew(SOverlay)
			+ SOverlay::Slot()[Solid(FLinearColor::Black)]
			+ SOverlay::Slot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(0.f, U(92.f), 0.f, 0.f)
			[
				// The picture leans in slowly, inside a frame that does not move.
				SNew(SBox).WidthOverride(U(1280.f)).HeightOverride(U(388.f)).Clipping(EWidgetClipping::ClipToBounds)
				[
					SNew(SBox).RenderTransformPivot(FVector2D(0.5, 0.5))
					.RenderTransform_Lambda([this]()
					{
						const float Part = FMath::Clamp((FilmTime() - vb::Opening::BridgeFrom) / (vb::Opening::BridgeTo - vb::Opening::BridgeFrom), 0.f, 1.f);
						return TOptional<FSlateRenderTransform>(FSlateRenderTransform(1.02f + 0.05f * Part));
					})
					[
						Image(TEXT("Bridge"), 1280.f, 388.f)
					]
				]
			]
			+ SOverlay::Slot().VAlign(VAlign_Top).HAlign(HAlign_Center).Padding(0.f, U(518.f), 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					Label([Line]() { return Line() ? ToText(Line()->Speaker) : FText::GetEmpty(); }, SpeakerFont, FLinearColor(0.69f, 0.36f, 0.20f))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, U(8.f), 0.f, 0.f)
				[
					SNew(SBox).WidthOverride(U(900.f))
					[
						SNew(STextBlock).Font(Film(27.f, false)).ColorAndOpacity(Palette().White).AutoWrapText(true).Justification(ETextJustify::Center)
						.Text_Lambda([Line]() { return Line() ? ToText(Line()->Text) : FText::GetEmpty(); })
					]
				]
			];
		const TSharedRef<SOverlay> Screen = SNew(SOverlay)
			.Visibility_Lambda([this]() { return ShowIf(FilmTime() >= 0.f, EVisibility::Visible); })
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this]() { return ShowIf(FilmTime() >= vb::Opening::BridgeFrom && FilmTime() < vb::Opening::BridgeTo, EVisibility::HitTestInvisible); })
				[
					Bridge
				]
			];
		// The logo comes slowly closer.
		Screen->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).RenderTransformPivot(FVector2D(0.5, 0.5))
			.Visibility_Lambda([this]() { return ShowIf(FilmTime() >= vb::Opening::LogoFrom, EVisibility::HitTestInvisible); })
			.RenderTransform_Lambda([this]()
			{
				return TOptional<FSlateRenderTransform>(FSlateRenderTransform(1.f + 0.007f * FMath::Max(0.f, FilmTime() - vb::Opening::LogoFrom)));
			})
			[
				Image(TEXT("LogoScene"), 1280.f, 720.f)
			]
		];
		Screen->AddSlot()
		[
			SNew(SBox).Visibility(EVisibility::HitTestInvisible)
			[
				Fade(Solid(FLinearColor(0.55f, 0.82f, 1.f)), [this]() { return vb::Opening::Flash(FilmTime()); })
			]
		];
		for (const vb::Opening::Words& Card : vb::Opening::Cards)
		{
			Screen->AddSlot()[BuildWords(Card)];
		}
		Screen->AddSlot()
		[
			SNew(SBox).Visibility(EVisibility::HitTestInvisible)
			[
				Fade(Solid(FLinearColor::Black), [this]() { return vb::Opening::Black(FilmTime()); })
			]
		];
		Screen->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(U(28.f), U(12.f))
		[
			SNew(SBox).Visibility_Lambda([this]() { return ShowIf(Game.IsValid() && Game->CanSkipOpening()); })
			[
				TextButton(LOCTEXT("SkipOpening", "SKIP"), TEXT("Button"), 120.f, 52.f, 16.f, [this]() { Game->SkipOpening(); })
			]
		];
		return Screen;
	}

	// ---- Pause and results ----

	TSharedRef<SWidget> Popup(TSharedRef<SWidget> Content)
	{
		return SNew(SOverlay)
			+ SOverlay::Slot()[Solid(FLinearColor(0.f, 0.002f, 0.01f, 0.72f))]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Frame(TEXT("Panel"), FMargin(46.f, 34.f), Content)];
	}

	TSharedRef<SWidget> BuildPause()
	{
		return SNew(SBox).Visibility_Lambda([this]() { return ShowIf(Get() && Paused()); })
		[
			Popup(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, U(16.f))[Label(LOCTEXT("Paused", "PAUSED"), Title(32.f), Palette().White)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(5.f))
				[TextButton(LOCTEXT("Resume", "RESUME"), TEXT("ButtonMain"), 300.f, 66.f, 20.f, [this]() { Game->SetMissionPaused(false); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(5.f))
				[TextButton(LOCTEXT("Restart", "RESTART MISSION"), TEXT("Button"), 300.f, 60.f, 17.f, [this]() { Game->RestartMission(); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(5.f))
				[TextButton(LOCTEXT("Leave", "RETURN TO HANGAR"), TEXT("Button"), 300.f, 60.f, 17.f, [this]() { Game->OpenHangar(); })])
		];
	}

	TSharedRef<SWidget> ResultRow(const FText& Name, TFunction<int32(const vb::Payout&)> Value, const FLinearColor& Colour)
	{
		return SNew(SBox).WidthOverride(U(400.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Label(Name, Light(20.f), Palette().Silver)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Label([this, Value]() { return FText::AsNumber(Get() ? Value(Get()->GetPayout()) : 0); }, Body(22.f), Colour)
			]
		];
	}

	TSharedRef<SWidget> BuildResults()
	{
		const auto Won = [this]() { return Get() && Get()->GetStage() == vb::EStage::Victory; };
		const FMargin Gap(0.f, U(4.f));
		return SNew(SBox).Visibility_Lambda([this]() { return ShowIf(Get() && Get()->Finished()); })
		[
			Popup(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SBox).WidthOverride(U(480.f)).HeightOverride(U(100.f))
					[
						SNew(SImage).Image_Lambda([Won]() { return Picture(Won() ? TEXT("BannerWon") : TEXT("BannerLost")); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, U(8.f), 0.f, U(12.f))
				[
					Label([this, Won]()
					{
						if (Won() && Get()->GetMission().Number == 6)
						{
							return LOCTEXT("ChapterDone", "Chapter one is complete. The gates are open.");
						}
						return Won() ? LOCTEXT("WonNote", "Points are saved. Spend them in the hangar.")
							: LOCTEXT("LostNote", "You keep half of the points from this attempt, and everything you own.");
					}, Light(17.f), Palette().White)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(Gap)
				[ResultRow(LOCTEXT("KillPoints", "Enemies destroyed"), [](const vb::Payout& P) { return P.KillPoints; }, Palette().White)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(Gap)
				[ResultRow(LOCTEXT("PerformancePoints", "Performance bonus"), [](const vb::Payout& P) { return P.PerformanceBonus; }, Palette().White)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(Gap)
				[ResultRow(LOCTEXT("ClearPoints", "Mission clear bonus"), [](const vb::Payout& P) { return P.ClearBonus; }, Palette().White)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, U(8.f), 0.f, U(18.f))
				[ResultRow(LOCTEXT("TotalPoints", "Points earned"), [](const vb::Payout& P) { return P.Total; }, Palette().Gold)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(U(6.f), 0.f)
					[TextButton(LOCTEXT("PlayAgain", "PLAY AGAIN"), TEXT("Button"), 220.f, 66.f, 18.f, [this]() { Game->RestartMission(); })]
					+ SHorizontalBox::Slot().AutoWidth().Padding(U(6.f), 0.f)
					[TextButton(LOCTEXT("ToHangar", "HANGAR"), TEXT("ButtonMain"), 220.f, 66.f, 20.f, [this]() { Game->OpenHangar(); })]
				])
		];
	}

	TWeakObjectPtr<AVBGameMode> Game;
	TSharedPtr<SVBTouchArea> Stick, Fire, Missile, Shield, Special, Roll;
	FSide Left, Right;
	TSharedPtr<SHorizontalBox> ControlRow;
	std::vector<vb::DialogueLine> FilmLines;
	std::string ShownText;
	vb::EStage ShownStage = vb::EStage::Defeat;
};

TSharedRef<SWidget> UVBHudWidget::RebuildWidget()
{
	Textures.Reset();
	LoadPictures(Textures);

	const UWorld* World = GetWorld();
	AVBGameMode* Game = World ? World->GetAuthGameMode<AVBGameMode>() : nullptr;
	const TWeakObjectPtr<AVBGameMode> Weak(Game);
	SoundHook() = [Weak](FName Name)
	{
		if (Weak.IsValid() && Weak->GetSounds())
		{
			Weak->GetSounds()->Play(Name, 0.8f, 0.02f);
		}
	};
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
