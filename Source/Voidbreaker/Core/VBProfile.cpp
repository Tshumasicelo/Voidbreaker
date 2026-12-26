#include "VBProfile.h"

#include "VBJson.h"

#include <algorithm>

namespace vb
{
namespace
{
constexpr int SaveVersion = 1;
constexpr int MaxPoints = 999999999;

// Detects damage and casual editing. It is not meant to stop a determined cheater.
std::string Checksum(const std::string& Text)
{
	uint32_t Hash = 2166136261u;
	for (const char C : Text)
	{
		Hash = (Hash ^ static_cast<uint8_t>(C)) * 16777619u;
	}
	return std::to_string(Hash);
}

std::string List(const std::set<std::string>& Names)
{
	std::string Out;
	for (const std::string& Name : Names)
	{
		Out += (Out.empty() ? "\"" : ", \"") + Name + "\"";
	}
	return "[" + Out + "]";
}
}

Profile::Profile(const GameData& InData) : Data(&InData)
{
	Ship = InData.Ships[0].Name;
	Weapon = InData.Weapons[0].Name;
	Ships.insert(Ship);
	Weapons.insert(Weapon);
}

int Profile::GetBestScore(int Number) const
{
	const auto Found = BestScores.find(Number);
	return Found == BestScores.end() ? 0 : Found->second;
}

const ShipData& Profile::GetShip() const { return *Data->FindShip(Ship); }
const WeaponData& Profile::GetWeapon() const { return *Data->FindWeapon(Weapon); }

int Profile::GetUpgradeLevel(const std::string& Name) const
{
	const auto Found = Upgrades.find(Name);
	return Found == Upgrades.end() ? 0 : Found->second;
}

EBuy Profile::CheckShip(const ShipData& Item) const
{
	if (Ships.count(Item.Name))
	{
		return EBuy::Owned;
	}
	return Cleared < Item.UnlockMission ? EBuy::NeedMission : (Points < Item.Price ? EBuy::NeedPoints : EBuy::Ready);
}

EBuy Profile::CheckWeapon(const WeaponData& Item) const
{
	if (Weapons.count(Item.Name))
	{
		return GetShip().Tier < Item.MinShipTier ? EBuy::NeedShip : EBuy::Owned;
	}
	return Cleared < Item.UnlockMission ? EBuy::NeedMission : (Points < Item.Price ? EBuy::NeedPoints : EBuy::Ready);
}

EBuy Profile::CheckUpgrade(const UpgradeData& Item) const
{
	const size_t Level = static_cast<size_t>(GetUpgradeLevel(Item.Name));
	return Level >= Item.Costs.size() ? EBuy::Maxed : (Points < Item.Costs[Level] ? EBuy::NeedPoints : EBuy::Ready);
}

bool Profile::BuyShip(const std::string& Name)
{
	const ShipData* Item = Data->FindShip(Name);
	if (!Item || CheckShip(*Item) != EBuy::Ready)
	{
		return false;
	}
	Points -= Item->Price;
	Ships.insert(Name);
	return SelectShip(Name);
}

bool Profile::BuyWeapon(const std::string& Name)
{
	const WeaponData* Item = Data->FindWeapon(Name);
	if (!Item || CheckWeapon(*Item) != EBuy::Ready)
	{
		return false;
	}
	Points -= Item->Price;
	Weapons.insert(Name);
	SelectWeapon(Name);
	return true;
}

bool Profile::BuyUpgrade(const std::string& Name)
{
	for (const UpgradeData& Item : Data->Upgrades)
	{
		if (Item.Name == Name && CheckUpgrade(Item) == EBuy::Ready)
		{
			Points -= Item.Costs[static_cast<size_t>(GetUpgradeLevel(Name))];
			++Upgrades[Name];
			return true;
		}
	}
	return false;
}

bool Profile::SelectShip(const std::string& Name)
{
	if (!Ships.count(Name))
	{
		return false;
	}
	Ship = Name;
	if (GetShip().Tier < GetWeapon().MinShipTier)
	{
		Weapon = Data->Weapons[0].Name; // The new ship cannot carry the old weapon.
	}
	return true;
}

bool Profile::SelectWeapon(const std::string& Name)
{
	const WeaponData* Item = Data->FindWeapon(Name);
	if (!Item || CheckWeapon(*Item) != EBuy::Owned)
	{
		return false;
	}
	Weapon = Name;
	return true;
}

int Profile::NextMission() const
{
	int Best = 1;
	for (const MissionData& Item : Data->Missions)
	{
		if (CanPlay(Item.Number))
		{
			Best = std::max(Best, Item.Number);
		}
	}
	return Best;
}

void Profile::Finish(const vb::Mission& Result)
{
	if (!Result.Finished())
	{
		return;
	}
	Points = std::min(MaxPoints, Points + Result.GetPayout().Total);
	const int Number = Result.GetMission().Number;
	if (Result.GetStage() == EStage::Victory)
	{
		Cleared = std::max(Cleared, Number);
		BestScores[Number] = std::max(GetBestScore(Number), Result.GetScore());
	}
}

ShipData Profile::WithUpgrades(ShipData Item) const
{
	for (const UpgradeData& Upgrade : Data->Upgrades)
	{
		const float Factor = 1.f + Upgrade.BonusPerLevel * static_cast<float>(GetUpgradeLevel(Upgrade.Name));
		if (Upgrade.Stat == "Damage") { Item.Damage *= Factor; }
		else if (Upgrade.Stat == "FireRate") { Item.FireRate *= Factor; }
		else if (Upgrade.Stat == "Speed") { Item.Speed *= Factor; }
		else if (Upgrade.Stat == "Hull") { Item.Hull *= Factor; }
		else if (Upgrade.Stat == "Shield") { Item.Shield *= Factor; }
	}
	return Item;
}

std::string Profile::Save() const
{
	std::string Levels, Scores;
	for (const auto& Entry : Upgrades)
	{
		Levels += (Levels.empty() ? "\"" : ", \"") + Entry.first + "\": " + std::to_string(Entry.second);
	}
	for (const auto& Entry : BestScores)
	{
		Scores += (Scores.empty() ? "\"" : ", \"") + std::to_string(Entry.first) + "\": " + std::to_string(Entry.second);
	}
	const std::string Body = "{\"Version\": " + std::to_string(SaveVersion) + ", \"Points\": " + std::to_string(Points) + ", \"Cleared\": " + std::to_string(Cleared)
		+ ", \"Ship\": \"" + Ship + "\", \"Weapon\": \"" + Weapon + "\", \"Ships\": " + List(Ships) + ", \"Weapons\": " + List(Weapons)
		+ ", \"Upgrades\": {" + Levels + "}, \"BestScores\": {" + Scores + "}, \"AutoFire\": " + (AutoFire ? "1" : "0") + ", \"LeftHanded\": " + (LeftHanded ? "1" : "0")
		+ ", \"Music\": " + (Music ? "1" : "0") + ", \"Sounds\": " + (Sounds ? "1" : "0") + ", \"Smooth\": " + (Smooth ? "1" : "0") + ", \"SeenOpening\": " + (SeenOpening ? "1" : "0") + "}";
	return Checksum(Body) + "\n" + Body;
}

bool Profile::Load(const std::string& Text)
{
	const size_t Split = Text.find('\n');
	if (Split == std::string::npos || Text.substr(0, Split) != Checksum(Text.substr(Split + 1)))
	{
		return false;
	}
	Json Row;
	std::string Error;
	if (!Json::Parse(Text.substr(Split + 1), Row, Error) || Row["Version"].Int() != SaveVersion)
	{
		return false;
	}
	// Names that no longer exist in the game data are dropped, not treated as damage.
	Profile Out(*Data);
	Out.Points = std::min(MaxPoints, std::max(0, Row["Points"].Int()));
	Out.Cleared = std::min(static_cast<int>(Data->Missions.size()), std::max(0, Row["Cleared"].Int()));
	for (const Json& Name : Row["Ships"].Elements())
	{
		if (Data->FindShip(Name.Str()))
		{
			Out.Ships.insert(Name.Str());
		}
	}
	for (const Json& Name : Row["Weapons"].Elements())
	{
		if (Data->FindWeapon(Name.Str()))
		{
			Out.Weapons.insert(Name.Str());
		}
	}
	for (const UpgradeData& Item : Data->Upgrades)
	{
		const int Level = std::min(static_cast<int>(Item.Costs.size()), std::max(0, Row["Upgrades"][Item.Name.c_str()].Int()));
		if (Level > 0)
		{
			Out.Upgrades[Item.Name] = Level;
		}
	}
	for (const MissionData& Item : Data->Missions)
	{
		const int Best = Row["BestScores"][std::to_string(Item.Number).c_str()].Int();
		if (Best > 0)
		{
			Out.BestScores[Item.Number] = Best;
		}
	}
	Out.SelectShip(Row["Ship"].Str());
	Out.SelectWeapon(Row["Weapon"].Str());
	Out.AutoFire = Row["AutoFire"].Int() != 0;
	Out.LeftHanded = Row["LeftHanded"].Int() != 0;
	Out.Music = Row["Music"].Int(1) != 0;   // On for saves made before there was sound.
	Out.Sounds = Row["Sounds"].Int(1) != 0;
	Out.Smooth = Row["Smooth"].Int() != 0;
	Out.SeenOpening = Row["SeenOpening"].Int() != 0;
	*this = Out;
	return true;
}
}
