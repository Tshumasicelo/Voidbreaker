#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

#include "VBGameMode.h"
#include "VBStyle.h"

/** The hangar screens: ships, weapons, upgrades, missions and settings. */
class SVBMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SVBMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AVBGameMode>, Game)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	enum class ETab : uint8 { Hangar, Weapons, Upgrades, Missions, Settings };

	vb::Profile* Profile() const { return Game.IsValid() ? Game->GetProfile() : nullptr; }
	const vb::ShipData* ShownShip() const;
	bool IsShownShipOwned() const;
	EVisibility TabVisibility(ETab Which) const;

	/** Runs a purchase or change, and saves if it worked. */
	void Change(TFunction<bool(vb::Profile&)> Action);

	TSharedRef<SWidget> BuildTopBar();
	TSharedRef<SWidget> BuildTabs();
	TSharedRef<SWidget> BuildTab(ETab Which, FName IconName, const FText& Name);
	TSharedRef<SWidget> BuildShipPanel();
	TSharedRef<SWidget> BuildShipPicker();
	TSharedRef<SWidget> BuildMainButton();
	TSharedRef<SWidget> BuildWeapons();
	TSharedRef<SWidget> BuildUpgrades();
	TSharedRef<SWidget> BuildMissions();
	TSharedRef<SWidget> BuildSettings();
	TSharedRef<SWidget> StatRow(FName IconName, const FText& Name, float vb::ShipData::* Stat, const FLinearColor& Colour);
	TSharedRef<SWidget> PriceButton(VBStyle::FTextSource Text, TFunction<bool()> Ready, TFunction<bool()> ShowsPrice, TFunction<void()> Action);
	TSharedRef<SWidget> Toggle(const FText& Name, const FText& Note, bool vb::Profile::* Setting);

	TWeakObjectPtr<AVBGameMode> Game;
	ETab Tab = ETab::Hangar;
};
