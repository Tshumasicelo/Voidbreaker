// The player's progress: points, ships, weapons, upgrades, cleared missions and settings.
//
// Every purchase is checked here, so no screen can spend points the player does not have.
#pragma once

#include "VBMission.h"

#include <map>
#include <set>
#include <string>

namespace vb
{
enum class EBuy
{
	Owned,
	Ready,
	NeedMission, // An earlier mission has to be cleared first.
	NeedShip,    // The selected ship is too small for this weapon.
	NeedPoints,
	Maxed,
};

class Profile
{
public:
	explicit Profile(const GameData& InData);

	int GetPoints() const { return Points; }
	int GetCleared() const { return Cleared; } // The highest mission cleared, or 0.
	int GetBestScore(int Number) const;
	const ShipData& GetShip() const;
	const WeaponData& GetWeapon() const;
	int GetUpgradeLevel(const std::string& Name) const;

	EBuy CheckShip(const ShipData& Item) const;
	EBuy CheckWeapon(const WeaponData& Item) const;
	EBuy CheckUpgrade(const UpgradeData& Item) const;

	// Each returns false and changes nothing if it is not allowed.
	bool BuyShip(const std::string& Name);
	bool BuyWeapon(const std::string& Name);
	bool BuyUpgrade(const std::string& Name);
	bool SelectShip(const std::string& Name);
	bool SelectWeapon(const std::string& Name);

	bool CanPlay(int Number) const { return Number >= 1 && Number <= Cleared + 1 && Mission::IsPlayable(*Data, Number); }
	int NextMission() const; // The furthest mission that can be played.
	void Finish(const vb::Mission& Result);

	// A ship's values with the permanent upgrades added.
	ShipData WithUpgrades(ShipData Ship) const;
	Loadout GetLoadout() const { return { WithUpgrades(GetShip()), GetWeapon() }; }

	// Settings.
	bool AutoFire = false;
	bool LeftHanded = false;
	bool Music = true;
	bool Sounds = true;
	bool Smooth = false; // A softer picture that is faster to draw.
	bool SeenOpening = false;

	std::string Save() const;
	// Returns false and leaves the profile unchanged if the text is damaged or edited.
	bool Load(const std::string& Text);

private:
	const GameData* Data;
	int Points = 0, Cleared = 0;
	std::set<std::string> Ships, Weapons;
	std::string Ship, Weapon;
	std::map<std::string, int> Upgrades;
	std::map<int, int> BestScores;
};
}
