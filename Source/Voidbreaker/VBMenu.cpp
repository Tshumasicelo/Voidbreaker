#include "VBMenu.h"

#include "VBTouchArea.h"

#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "VoidBreakerMenu"

using namespace VBStyle;

namespace
{
const FLinearColor Quiet(0.485f, 0.571f, 0.672f); // Silver, for notes.
const FLinearColor Faint(0.26f, 0.35f, 0.43f);    // For things that cannot be used.

/** What stops a purchase, or its price. */
FText BuyText(vb::EBuy State, int32 Price, int32 UnlockMission)
{
	switch (State)
	{
	case vb::EBuy::NeedMission: return FText::Format(LOCTEXT("NeedMission", "CLEAR MISSION {0}"), UnlockMission);
	case vb::EBuy::NeedShip: return LOCTEXT("NeedShip", "NEEDS A BIGGER SHIP");
	case vb::EBuy::Maxed: return LOCTEXT("Maxed", "MAX");
	case vb::EBuy::Owned: return LOCTEXT("Owned", "OWNED");
	default: return FText::AsNumber(Price);
	}
}
}

void SVBMenu::Construct(const FArguments& InArgs)
{
	Game = InArgs._Game;
	SetVisibility(EVisibility::SelfHitTestInvisible);

	const auto Page = [this](ETab Which, TSharedRef<SWidget> Content)
	{
		return SNew(SBox).Visibility_Lambda([this, Which]() { return TabVisibility(Which); })[Content];
	};

	ChildSlot
	[
		SNew(SSafeZone).Padding(FMargin(U(24.f), U(16.f))).Visibility(EVisibility::SelfHitTestInvisible)
		[
			SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Image(TEXT("Logo"), 310.f, 133.f)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top)[BuildTopBar()]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(0.f, U(112.f), 0.f, 0.f)
			[
				SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Page(ETab::Hangar, BuildShipPanel())]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Page(ETab::Weapons, BuildWeapons())]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Page(ETab::Upgrades, BuildUpgrades())]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Page(ETab::Missions, BuildMissions())]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[Page(ETab::Settings, BuildSettings())]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, U(82.f))[Page(ETab::Hangar, BuildShipPicker())]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom)[BuildTabs()]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)[BuildMainButton()]
		]
	];
}

const vb::ShipData* SVBMenu::ShownShip() const
{
	return Profile() ? &Game->GetData().Ships[static_cast<size_t>(Game->GetShownShip())] : nullptr;
}

bool SVBMenu::IsShownShipOwned() const
{
	return Profile() && Profile()->CheckShip(*ShownShip()) == vb::EBuy::Owned;
}

EVisibility SVBMenu::TabVisibility(ETab Which) const { return ShowIf(Tab == Which); }

void SVBMenu::Change(TFunction<bool(vb::Profile&)> Action)
{
	if (!Profile())
	{
		return;
	}
	const int32 Before = Profile()->GetPoints();
	const bool bWorked = Action(*Profile());
	if (bWorked)
	{
		Game->SaveProfile();
	}
	if (SoundHook() && (!bWorked || Profile()->GetPoints() < Before))
	{
		SoundHook()(bWorked ? TEXT("Buy") : TEXT("Deny"));
	}
}

// ---- Frame around every page ----

TSharedRef<SWidget> SVBMenu::BuildTopBar()
{
	const auto Divider = []()
	{
		return SNew(SBox).WidthOverride(U(1.f)).HeightOverride(U(36.f))[Solid(FLinearColor(0.04f, 0.62f, 0.53f, 0.45f))];
	};
	return Frame(TEXT("PanelSoft"), FMargin(20.f, 13.f), SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, U(12.f), 0.f)
		[
			SNew(SBox).Visibility(ShowIf(HasPicture(TEXT("Captain"))))[Icon(TEXT("Captain"), 46.f)]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("Pilot", "PILOT"), Body(13.f), Palette().Teal)]
			+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("PilotName", "CAPTAIN ASPECT"), Body(19.f), Palette().White)]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(16.f), 0.f)[Divider()]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(TEXT("Icon_Currency"), 38.f)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(12.f), 0.f, 0.f, 0.f)
		[
			SNew(SBox).MinDesiredWidth(U(80.f))
			[
				Label([this]() { return FText::AsNumber(Profile() ? Profile()->GetPoints() : 0); }, Body(26.f), Palette().White)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(16.f), 0.f)[Divider()]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SVBTouchArea).OnPressed(FSimpleDelegate::CreateLambda([this]() { Tab = Tab == ETab::Settings ? ETab::Hangar : ETab::Settings; }))
			[
				Icon(TEXT("Icon_Settings"), 42.f)
			]
		]);
}

TSharedRef<SWidget> SVBMenu::BuildTab(ETab Which, FName IconName, const FText& Name)
{
	return Button([this, Which]() { return Picture(Tab == Which ? TEXT("TabOn") : TEXT("Tab")); }, 158.f, 66.f,
		Fade(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(IconName, 38.f)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(9.f), 0.f, 0.f, 0.f)[Label(Name, Body(19.f), Palette().White)],
			[this, Which]() { return Tab == Which ? 1.f : 0.78f; }),
		[this, Which]() { Tab = Which; });
}

TSharedRef<SWidget> SVBMenu::BuildTabs()
{
	return SNew(SHorizontalBox).Visibility(EVisibility::SelfHitTestInvisible)
		+ SHorizontalBox::Slot().AutoWidth()[BuildTab(ETab::Hangar, TEXT("Icon_Hangar"), LOCTEXT("Hangar", "HANGAR"))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(U(10.f), 0.f, 0.f, 0.f)[BuildTab(ETab::Weapons, TEXT("Icon_Weapons"), LOCTEXT("Weapons", "WEAPONS"))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(U(10.f), 0.f, 0.f, 0.f)[BuildTab(ETab::Upgrades, TEXT("Icon_Upgrade"), LOCTEXT("Upgrades", "UPGRADES"))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(U(10.f), 0.f, 0.f, 0.f)[BuildTab(ETab::Missions, TEXT("Icon_Missions"), LOCTEXT("Missions", "MISSIONS"))];
}

/** PLAY, or BUY while looking at a ship that is not owned. */
TSharedRef<SWidget> SVBMenu::BuildMainButton()
{
	const auto Buying = [this]() { return Tab == ETab::Hangar && Profile() && !IsShownShipOwned(); };
	const auto Ready = [this, Buying]() { return !Buying() || Profile()->CheckShip(*ShownShip()) == vb::EBuy::Ready; };
	return Button([Ready]() { return Picture(Ready() ? TEXT("ButtonMain") : TEXT("ButtonOff")); }, 250.f, 92.f,
		SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox).Visibility_Lambda([Buying]() { return ShowIf(!Buying()); })
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(TEXT("Icon_Navigation"), 50.f)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(14.f), 0.f, 0.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("Play", "PLAY"), Title(29.f), Palette().White)]
				+ SVerticalBox::Slot().AutoHeight()
				[
					Label([this]() { return FText::Format(LOCTEXT("PlayMission", "MISSION 0{0}"), Profile() ? Profile()->NextMission() : 1); }, Body(14.f), Palette().White)
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox).Visibility_Lambda([Buying]() { return ShowIf(Buying()); })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(LOCTEXT("BuyShip", "BUY SHIP"), Title(20.f), Palette().White)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, U(4.f), 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(TEXT("Icon_Currency"), 24.f)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(8.f), 0.f, 0.f, 0.f)
				[
					Label([this]()
					{
						const vb::ShipData* Ship = ShownShip();
						return Ship ? FText::AsNumber(Ship->Price) : FText::GetEmpty();
					}, Body(20.f), Palette().White)
				]
			]
		],
		[this, Buying]()
		{
			if (Buying())
			{
				const std::string Name = ShownShip()->Name;
				Change([Name](vb::Profile& P) { return P.BuyShip(Name); });
			}
			else if (Profile())
			{
				Game->StartMission(Profile()->NextMission());
			}
		});
}

// ---- Hangar ----

TSharedRef<SWidget> SVBMenu::StatRow(FName IconName, const FText& Name, float vb::ShipData::* Stat, const FLinearColor& Colour)
{
	// Bars are measured against the best ship with every upgrade bought.
	const auto Best = [this, Stat]()
	{
		float Most = 1.f;
		for (const vb::ShipData& Ship : Game->GetData().Ships)
		{
			Most = FMath::Max(Most, Ship.*Stat);
		}
		return Most * 1.25f;
	};
	const auto Value = [this, Stat]() { return Profile() ? Profile()->WithUpgrades(*ShownShip()).*Stat : 0.f; };
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, U(10.f), 0.f)[Icon(IconName, 32.f)]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(U(210.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Label(Name, Body(15.f), Palette().White)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						Label([Value]()
						{
							FNumberFormattingOptions Options;
							Options.MaximumFractionalDigits = Value() < 10.f ? 1 : 0;
							return FText::AsNumber(Value(), &Options);
						}, Body(18.f), Palette().White)
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				Bar(210.f, 12.f, [this, Value, Best]() { return Profile() ? Value() / Best() : 0.f; }, [Colour]() { return Colour; })
			]
		];
}

TSharedRef<SWidget> SVBMenu::BuildShipPanel()
{
	const FMargin Gap(0.f, U(8.f), 0.f, 0.f);
	return Frame(TEXT("Panel"), FMargin(20.f, 18.f), SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				Label([this]() { return FText::Format(LOCTEXT("ShipNumber", "SHIP 0{0} / 05"), Game.IsValid() ? Game->GetShownShip() + 1 : 1); }, Body(14.f), Palette().Teal)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				Label([this]()
				{
					const vb::ShipData* Ship = ShownShip();
					if (!Ship)
					{
						return FText::GetEmpty();
					}
					const vb::EBuy State = Profile()->CheckShip(*Ship);
					return State == vb::EBuy::Ready || State == vb::EBuy::NeedPoints ? LOCTEXT("ForSale", "FOR SALE") : BuyText(State, Ship->Price, Ship->UnlockMission);
				}, Body(13.f), Palette().Gold)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(4.f), 0.f, 0.f)
		[
			Label([this]() { return ShownShip() ? ToText(ShownShip()->DisplayName).ToUpper() : FText::GetEmpty(); }, Title(25.f), Palette().White)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Label([this]() { return ShownShip() ? ToText(ShownShip()->Role) : FText::GetEmpty(); }, Light(15.f), Quiet)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(TEXT("Icon_Laser"), LOCTEXT("Firepower", "FIREPOWER"), &vb::ShipData::Damage, Palette().Orange)]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(TEXT("Icon_Shield"), LOCTEXT("Shield", "SHIELD"), &vb::ShipData::Shield, Palette().Cyan)]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(TEXT("Icon_Armour"), LOCTEXT("Armour", "ARMOUR"), &vb::ShipData::Hull, Palette().Silver)]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(TEXT("Icon_Speed"), LOCTEXT("Speed", "SPEED"), &vb::ShipData::Speed, Palette().Blue)]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(TEXT("Icon_Energy"), LOCTEXT("FireRate", "FIRE RATE"), &vb::ShipData::FireRate, Palette().Teal)]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(TEXT("Icon_Special"), 32.f)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(10.f), 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(U(210.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Label([this]() { return ShownShip() ? ToText(ShownShip()->SpecialName) : FText::GetEmpty(); }, Body(15.f), Palette().Gold)]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Font(Light(14.f)).ColorAndOpacity(Quiet).AutoWrapText(true)
						.Text_Lambda([this]() { return ShownShip() ? ToText(ShownShip()->SpecialNote) : FText::GetEmpty(); })
					]
				]
			]
		]);
}

TSharedRef<SWidget> SVBMenu::BuildShipPicker()
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox).Visibility(EVisibility::SelfHitTestInvisible);
	const int32 Count = Game.IsValid() ? static_cast<int32>(Game->GetData().Ships.size()) : 0;
	for (int32 i = 0; i < Count; ++i)
	{
		const auto Owned = [this, i]() { return Profile() && Profile()->CheckShip(Game->GetData().Ships[static_cast<size_t>(i)]) == vb::EBuy::Owned; };
		Row->AddSlot().AutoWidth().Padding(U(4.f), 0.f)
		[
			Button([this, i]() { return Picture(Game->GetShownShip() == i ? TEXT("PanelSelected") : TEXT("PanelSoft")); }, 124.f, 56.f,
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Icon([Owned]() { return Picture(Owned() ? TEXT("Icon_Hangar") : TEXT("Icon_Lock")); }, 28.f)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(6.f), 0.f, 0.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Label(FText::Format(LOCTEXT("PickNumber", "0{0}"), i + 1), Body(11.f), Palette().Teal)]
					+ SVerticalBox::Slot().AutoHeight()[Label(ToText(Game->GetData().Ships[static_cast<size_t>(i)].DisplayName).ToUpper(), Body(14.f), Palette().White)]
				],
				[this, i]() { Game->ShowShip(i); })
		];
	}
	return Row;
}

// ---- Weapons and upgrades ----

TSharedRef<SWidget> SVBMenu::PriceButton(FTextSource Text, TFunction<bool()> Ready, TFunction<bool()> ShowsPrice, TFunction<void()> Action)
{
	return Button([Ready]() { return Picture(Ready() ? TEXT("Button") : TEXT("ButtonOff")); }, 176.f, 52.f,
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, U(6.f), 0.f)
		[
			SNew(SBox).Visibility_Lambda([ShowsPrice]() { return ShowIf(ShowsPrice()); })[Icon(TEXT("Icon_Currency"), 24.f)]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Body(16.f)).Text_Lambda([Text]() { return Text(); })
			.ColorAndOpacity_Lambda([Ready]() { return FSlateColor(Ready() ? Palette().White : Faint); })
		],
		Action);
}

TSharedRef<SWidget> SVBMenu::BuildWeapons()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("WeaponsTitle", "WEAPONS"), Title(20.f), Palette().White)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(4.f))[Label(LOCTEXT("WeaponsNote", "One main gun at a time. Missiles are always fitted."), Light(15.f), Quiet)];
	const TCHAR* const Icons[] = { TEXT("Icon_Laser"), TEXT("Icon_Weapons"), TEXT("Icon_Target"), TEXT("Icon_Energy") };
	const size_t Count = Game.IsValid() ? Game->GetData().Weapons.size() : 0;
	for (size_t i = 0; i < Count; ++i)
	{
		const auto Item = [this, i]() -> const vb::WeaponData& { return Game->GetData().Weapons[i]; };
		const auto State = [this, Item]() { return Profile() ? Profile()->CheckWeapon(Item()) : vb::EBuy::NeedMission; };
		const auto Fitted = [this, Item]() { return Profile() && Profile()->GetWeapon().Name == Item().Name; };
		List->AddSlot().AutoHeight().Padding(0.f, U(8.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(Icons[FMath::Min(static_cast<int32>(i), 3)], 46.f)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(14.f), 0.f)
			[
				SNew(SBox).WidthOverride(U(236.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Label(ToText(Item().DisplayName).ToUpper(), Body(19.f), Palette().White)]
					+ SVerticalBox::Slot().AutoHeight()
					[
						Label(FText::Format(LOCTEXT("WeaponDetail", "{0} {0}|plural(one=shot,other=shots), {1} damage each"), Item().Shots, FText::AsPercent(Item().DamagePerShot)), Light(14.f), Quiet)
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				PriceButton(
					[State, Item, Fitted]()
					{
						if (State() == vb::EBuy::Owned)
						{
							return Fitted() ? LOCTEXT("Fitted", "FITTED") : LOCTEXT("Fit", "FIT");
						}
						return BuyText(State(), Item().Price, Item().UnlockMission);
					},
					[State, Fitted]() { return State() == vb::EBuy::Ready || (State() == vb::EBuy::Owned && !Fitted()); },
					[State]() { return State() == vb::EBuy::Ready || State() == vb::EBuy::NeedPoints; },
					[this, State, Item]()
					{
						const std::string Name = Item().Name;
						const bool bOwned = State() == vb::EBuy::Owned;
						Change([Name, bOwned](vb::Profile& P) { return bOwned ? P.SelectWeapon(Name) : P.BuyWeapon(Name); });
					})
			]
		];
	}
	return Frame(TEXT("Panel"), FMargin(20.f, 18.f), List);
}

TSharedRef<SWidget> SVBMenu::BuildUpgrades()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("UpgradesTitle", "UPGRADE CENTRE"), Title(20.f), Palette().White)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(4.f))[Label(LOCTEXT("UpgradesNote", "Permanent. Every ship you own gets these."), Light(15.f), Quiet)];
	const size_t Count = Game.IsValid() ? Game->GetData().Upgrades.size() : 0;
	for (size_t i = 0; i < Count; ++i)
	{
		const auto Item = [this, i]() -> const vb::UpgradeData& { return Game->GetData().Upgrades[i]; };
		const auto Level = [this, Item]() { return Profile() ? Profile()->GetUpgradeLevel(Item().Name) : 0; };
		const auto State = [this, Item]() { return Profile() ? Profile()->CheckUpgrade(Item()) : vb::EBuy::NeedPoints; };
		const std::string& Stat = Item().Stat;
		const TCHAR* IconName = Stat == "Damage" ? TEXT("Icon_Laser") : Stat == "FireRate" ? TEXT("Icon_Energy") : Stat == "Speed" ? TEXT("Icon_Speed")
			: Stat == "Hull" ? TEXT("Icon_Armour") : TEXT("Icon_Shield");

		const TSharedRef<SHorizontalBox> Steps = SNew(SHorizontalBox);
		for (int32 Step = 0; Step < static_cast<int32>(Item().Costs.size()); ++Step)
		{
			Steps->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, U(4.f), 0.f)
			[
				Bar(30.f, 10.f, [Level, Step]() { return Level() > Step ? 1.f : 0.f; }, []() { return Palette().Cyan; })
			];
		}
		Steps->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(U(6.f), 0.f, 0.f, 0.f)
		[
			Label([State, Level, Item]()
			{
				const float Bonus = Item().BonusPerLevel * static_cast<float>(State() == vb::EBuy::Maxed ? Level() : Level() + 1);
				return FText::Format(State() == vb::EBuy::Maxed ? LOCTEXT("BonusNow", "+{0}") : LOCTEXT("BonusNext", "+{0} NEXT"), FText::AsPercent(Bonus));
			}, Body(14.f), Palette().Teal)
		];

		List->AddSlot().AutoHeight().Padding(0.f, U(7.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Icon(IconName, 44.f)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(U(14.f), 0.f)
			[
				SNew(SBox).WidthOverride(U(262.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Label(ToText(Item().DisplayName).ToUpper(), Body(19.f), Palette().White)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(4.f), 0.f, 0.f)[Steps]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				PriceButton(
					[State, Level, Item]()
					{
						const size_t Next = FMath::Min(static_cast<size_t>(Level()), Item().Costs.size() - 1);
						return BuyText(State(), Item().Costs[Next], 0);
					},
					[State]() { return State() == vb::EBuy::Ready; },
					[State]() { return State() != vb::EBuy::Maxed; },
					[this, Item]()
					{
						const std::string Name = Item().Name;
						Change([Name](vb::Profile& P) { return P.BuyUpgrade(Name); });
					})
			]
		];
	}
	return Frame(TEXT("Panel"), FMargin(20.f, 18.f), List);
}

// ---- Missions ----

TSharedRef<SWidget> SVBMenu::BuildMissions()
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox).Visibility(EVisibility::SelfHitTestInvisible);
	TSharedPtr<SHorizontalBox> Row;
	const size_t Count = Game.IsValid() ? Game->GetData().Missions.size() : 0;
	for (size_t i = 0; i < Count; ++i)
	{
		if (i % 3 == 0)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, U(10.f))[SAssignNew(Row, SHorizontalBox).Visibility(EVisibility::SelfHitTestInvisible)];
		}
		const int32 Number = Game->GetData().Missions[i].Number;
		const bool bBuilt = vb::Mission::IsPlayable(Game->GetData(), Number);
		const auto Open = [this, Number]() { return Profile() && Profile()->CanPlay(Number); };
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, U(10.f), 0.f)
		[
			SNew(SBox).WidthOverride(U(246.f)).HeightOverride(U(150.f))
			[
				SNew(SVBTouchArea).OnPressed(FSimpleDelegate::CreateLambda([this, Open, Number]()
				{
					if (Open())
					{
						Game->StartMission(Number);
					}
				}))
				[
					Frame([Open]() { return Picture(Open() ? TEXT("PanelSelected") : TEXT("PanelSoft")); }, FMargin(20.f, 16.f),
						Fade(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f)[Label(FText::Format(LOCTEXT("MissionNumber", "MISSION 0{0}"), Number), Body(14.f), Palette().Teal)]
							+ SHorizontalBox::Slot().AutoWidth()[Icon([Open]() { return Picture(Open() ? TEXT("Icon_Missions") : TEXT("Icon_Lock")); }, 38.f)]
						]
						+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Font(Title(15.f)).ColorAndOpacity(Palette().White).AutoWrapText(true).Text(ToText(Game->GetData().Missions[i].DisplayName))
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							Label([this, Open, Number, bBuilt]()
							{
								if (Open())
								{
									const int32 Best = Profile()->GetBestScore(Number);
									return Best > 0 ? FText::Format(LOCTEXT("Best", "BEST SCORE {0}"), Best) : LOCTEXT("TapToStart", "TAP TO START");
								}
								return bBuilt ? FText::Format(LOCTEXT("ClearFirst", "CLEAR MISSION {0} FIRST"), Number - 1) : LOCTEXT("NotBuilt", "NOT AVAILABLE");
							}, Body(14.f), Quiet)
						], [Open]() { return Open() ? 1.f : 0.65f; }))
				]
			]
		];
	}
	return Rows;
}

// ---- Settings ----

TSharedRef<SWidget> SVBMenu::Toggle(const FText& Name, const FText& Note, bool vb::Profile::* Setting)
{
	const auto On = [this, Setting]() { return Profile() && Profile()->*Setting; };
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(U(300.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Label(Name, Body(19.f), Palette().White)]
				+ SVerticalBox::Slot().AutoHeight()[Label(Note, Light(14.f), Quiet)]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			Button([On]() { return Picture(On() ? TEXT("TabOn") : TEXT("ButtonOff")); }, 110.f, 50.f,
				Label([On]() { return On() ? LOCTEXT("On", "ON") : LOCTEXT("Off", "OFF"); }, Body(18.f), Palette().White),
				[this, Setting]()
				{
					Change([Setting](vb::Profile& P)
					{
						P.*Setting = !(P.*Setting);
						return true;
					});
					Game->ApplySoundSettings();
					Game->ApplyGraphicsSettings();
				})
		];
}

TSharedRef<SWidget> SVBMenu::BuildSettings()
{
	return Frame(TEXT("Panel"), FMargin(20.f, 18.f), SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Label(LOCTEXT("SettingsTitle", "SETTINGS"), Title(20.f), Palette().White)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(12.f), 0.f, 0.f)
		[Toggle(LOCTEXT("AutoFire", "AUTO-FIRE"), LOCTEXT("AutoFireNote", "The laser fires without holding the button."), &vb::Profile::AutoFire)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(12.f), 0.f, 0.f)
		[Toggle(LOCTEXT("LeftHanded", "LEFT-HANDED"), LOCTEXT("LeftHandedNote", "Swaps the stick and the buttons."), &vb::Profile::LeftHanded)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(12.f), 0.f, 0.f)
		[Toggle(LOCTEXT("Music", "MUSIC"), LOCTEXT("MusicNote", "A track for each region and boss."), &vb::Profile::Music)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(12.f), 0.f, 0.f)
		[Toggle(LOCTEXT("Sounds", "SOUND EFFECTS"), LOCTEXT("SoundsNote", "Weapons, explosions and buttons."), &vb::Profile::Sounds)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, U(12.f), 0.f, 0.f)
		[Toggle(LOCTEXT("Smooth", "SMOOTH MODE"), LOCTEXT("SmoothNote", "A softer picture that runs faster."), &vb::Profile::Smooth)]);
}

#undef LOCTEXT_NAMESPACE
