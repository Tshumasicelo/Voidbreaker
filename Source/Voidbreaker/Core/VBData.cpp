#include "VBData.h"

#include "VBJson.h"

#include <utility>

namespace vb
{
namespace
{
struct CombatField
{
	const char* Name;
	float CombatData::*Member;
};

#define VB_FIELD(Member) { #Member, &CombatData::Member }
const CombatField CombatFields[] = {
	VB_FIELD(FieldHalfWidth), VB_FIELD(FieldHalfHeight),
	VB_FIELD(PlayerForwardLimit), VB_FIELD(PlayerRadius), VB_FIELD(PlayerResponse), VB_FIELD(HitInvulnerableSeconds),
	VB_FIELD(ShieldRegenDelay), VB_FIELD(ShieldRegenPerSecond),
	VB_FIELD(BulletSpeed), VB_FIELD(BulletRadius), VB_FIELD(EnemyBulletRadius), VB_FIELD(SpreadDegrees),
	VB_FIELD(MissileDamage), VB_FIELD(MissileSpeed), VB_FIELD(MissileTurnDegrees), VB_FIELD(MissileCooldown), VB_FIELD(MissilesPerWave),
	VB_FIELD(ShieldAbilitySeconds), VB_FIELD(ShieldAbilityCooldown),
	VB_FIELD(SpecialChargePerKill), VB_FIELD(SpecialChargePerBossHit),
	VB_FIELD(BarrageVolleys), VB_FIELD(BarrageShots), VB_FIELD(BarrageArcDegrees), VB_FIELD(BarrageInterval),
	VB_FIELD(PickupFallSpeed), VB_FIELD(PickupRadius),
	VB_FIELD(KillsPerMultiplier), VB_FIELD(WavePause), VB_FIELD(CombatLineSeconds), VB_FIELD(MaxBullets),
};
#undef VB_FIELD

std::vector<float> Floats(const Json& Row)
{
	std::vector<float> Out;
	for (const Json& Item : Row.Elements())
	{
		Out.push_back(Item.Num());
	}
	return Out;
}

template <typename T>
const T* FindByName(const std::vector<T>& Rows, const std::string& Name)
{
	for (const T& Row : Rows)
	{
		if (Row.Name == Name)
		{
			return &Row;
		}
	}
	return nullptr;
}
}

bool GameData::Load(const FileReader& ReadFile, std::string& Error)
{
	*this = GameData();

	const auto Read = [&](const char* File, Json::Kind Expected, Json& Out)
	{
		std::string Text;
		if (!ReadFile(File, Text))
		{
			Error = std::string(File) + ": cannot be read";
			return false;
		}
		if (!Json::Parse(Text, Out, Error))
		{
			Error = std::string(File) + ": " + Error;
			return false;
		}
		if (Out.GetKind() != Expected)
		{
			Error = std::string(File) + ": unexpected layout";
			return false;
		}
		return true;
	};

	Json ShipRows, WeaponRows, UpgradeRows, EnemyRows, BossRows, PickupRows, MissionRows, DialogueRows, CombatRow, EconomyRow;
	if (!Read("ships.json", Json::Kind::Array, ShipRows) || !Read("enemies.json", Json::Kind::Array, EnemyRows)
		|| !Read("weapons.json", Json::Kind::Array, WeaponRows) || !Read("upgrades.json", Json::Kind::Array, UpgradeRows)
		|| !Read("bosses.json", Json::Kind::Array, BossRows) || !Read("pickups.json", Json::Kind::Array, PickupRows)
		|| !Read("missions.json", Json::Kind::Array, MissionRows) || !Read("dialogue.json", Json::Kind::Array, DialogueRows)
		|| !Read("combat.json", Json::Kind::Object, CombatRow) || !Read("economy.json", Json::Kind::Object, EconomyRow))
	{
		return false;
	}

	for (const Json& R : ShipRows.Elements())
	{
		ShipData S;
		S.Name = R["Name"].Str();
		S.DisplayName = R["DisplayName"].Str();
		S.Role = R["Role"].Str();
		S.Tier = R["Tier"].Int(1);
		S.Price = R["Price"].Int();
		S.UnlockMission = R["UnlockMission"].Int();
		S.Hull = R["Hull"].Num();
		S.Shield = R["Shield"].Num();
		S.Speed = R["Speed"].Num();
		S.Damage = R["Damage"].Num();
		S.FireRate = R["FireRate"].Num();
		S.Missiles = R["Missiles"].Int();
		Ships.push_back(std::move(S));
	}
	for (const Json& R : WeaponRows.Elements())
	{
		WeaponData W;
		W.Name = R["Name"].Str();
		W.DisplayName = R["DisplayName"].Str();
		W.Shots = R["Shots"].Int();
		W.DamagePerShot = R["DamagePerShot"].Num();
		W.MinShipTier = R["MinShipTier"].Int(1);
		W.Price = R["Price"].Int();
		W.UnlockMission = R["UnlockMission"].Int();
		Weapons.push_back(std::move(W));
	}
	for (const Json& R : UpgradeRows.Elements())
	{
		UpgradeData U;
		U.Name = R["Name"].Str();
		U.DisplayName = R["DisplayName"].Str();
		U.Stat = R["Stat"].Str();
		U.BonusPerLevel = R["BonusPerLevel"].Num();
		for (const Json& Cost : R["Costs"].Elements())
		{
			U.Costs.push_back(Cost.Int());
		}
		Upgrades.push_back(std::move(U));
	}
	if (Ships.empty() || Ships[0].Price != 0 || Weapons.empty() || Weapons[0].Price != 0)
	{
		Error = "the first ship and the first weapon must be free";
		return false;
	}
	for (const Json& R : EnemyRows.Elements())
	{
		EnemyData E;
		E.Name = R["Name"].Str();
		E.DisplayName = R["DisplayName"].Str();
		E.Health = R["Health"].Num();
		E.Radius = R["Radius"].Num();
		E.Speed = R["Speed"].Num();
		E.ContactDamage = R["ContactDamage"].Num();
		E.ShotDamage = R["ShotDamage"].Num();
		E.ShotInterval = R["ShotInterval"].Num();
		E.BulletSpeed = R["BulletSpeed"].Num();
		E.AimDegrees = R["AimDegrees"].Num();
		E.Points = R["Points"].Int();
		Enemies.push_back(std::move(E));
	}
	for (const Json& R : BossRows.Elements())
	{
		BossData B;
		B.Name = R["Name"].Str();
		B.DisplayName = R["DisplayName"].Str();
		B.Health = R["Health"].Num();
		B.Points = R["Points"].Int();
		B.Phases = R["Phases"].Int(1);
		const Json& T = R["Tuning"];
		if (!T.IsNull())
		{
			B.Radius = T["Radius"].Num();
			B.HalfLength = T["HalfLength"].Num();
			B.Speed = T["Speed"].Num();
			B.ContactDamage = T["ContactDamage"].Num();
			B.ShotDamage = T["ShotDamage"].Num();
			B.Warning = T["Warning"].Num();
			B.FanShots = Floats(T["FanShots"]);
			B.FanInterval = Floats(T["FanInterval"]);
			B.BulletSpeed = Floats(T["BulletSpeed"]);
			B.AimDegrees = Floats(T["AimDegrees"]);
			B.AimLead = Floats(T["AimLead"]);
			B.EscortEnemy = T["EscortEnemy"].Str();
			B.EscortCount = T["EscortCount"].Int();
			B.EscortInterval = T["EscortInterval"].Num();
			const size_t Phases = static_cast<size_t>(B.Phases);
			if (B.FanShots.size() != Phases || B.FanInterval.size() != Phases || B.BulletSpeed.size() != Phases
				|| B.AimDegrees.size() != Phases || B.AimLead.size() != Phases)
			{
				Error = "bosses.json: " + B.Name + " needs one tuning value per phase";
				return false;
			}
		}
		Bosses.push_back(std::move(B));
	}
	for (const Json& R : PickupRows.Elements())
	{
		PickupData P;
		P.Name = R["Name"].Str();
		P.DisplayName = R["DisplayName"].Str();
		P.Effect = R["Effect"].Str();
		P.Weight = R["Weight"].Num();
		P.Seconds = R["Seconds"].Num();
		P.Value = R["Value"].Num();
		Pickups.push_back(std::move(P));
	}
	for (const Json& R : MissionRows.Elements())
	{
		MissionData M;
		M.Name = R["Name"].Str();
		M.DisplayName = R["DisplayName"].Str();
		M.MiniBoss = R["MiniBoss"].Str();
		M.Boss = R["Boss"].Str();
		M.Number = R["Number"].Int();
		M.FirstClearBonus = R["FirstClearBonus"].Int();
		M.EnemyHealthScale = R["EnemyHealthScale"].Num(1.f);
		M.PointsScale = R["PointsScale"].Num(1.f);
		for (const Json& WaveRow : R["Waves"].Elements())
		{
			WaveData Wave;
			Wave.Formation = WaveRow["Formation"].Str();
			for (const Json& UnitRow : WaveRow["Units"].Elements())
			{
				UnitData Unit;
				Unit.Enemy = UnitRow["Enemy"].Str();
				Unit.Count = UnitRow["Count"].Int();
				if (FindEnemy(Unit.Enemy) < 0)
				{
					Error = "missions.json: unknown enemy " + Unit.Enemy;
					return false;
				}
				Wave.Units.push_back(std::move(Unit));
			}
			M.Waves.push_back(std::move(Wave));
		}
		if (!FindBoss(M.Boss))
		{
			Error = "missions.json: unknown boss " + M.Boss;
			return false;
		}
		Missions.push_back(std::move(M));
	}
	for (const Json& R : DialogueRows.Elements())
	{
		DialogueLine L;
		L.Mission = R["Mission"].Int();
		L.Trigger = R["Trigger"].Str();
		L.Speaker = R["Speaker"].Str();
		L.Text = R["Text"].Str();
		Dialogue.push_back(std::move(L));
	}
	for (const CombatField& Field : CombatFields)
	{
		const Json& Value = CombatRow[Field.Name];
		if (Value.GetKind() != Json::Kind::Number)
		{
			Error = std::string("combat.json: missing ") + Field.Name;
			return false;
		}
		Combat.*(Field.Member) = Value.Num();
	}
	Economy.PerformanceBonusMax = EconomyRow["PerformanceBonusMax"].Num();
	Economy.ReplayBonusShare = EconomyRow["ReplayBonusShare"].Num();
	Economy.PointsKeptOnFailure = EconomyRow["PointsKeptOnFailure"].Num();
	Economy.PickupDropChance = EconomyRow["PickupDropChance"].Num();
	Economy.ScoreMultiplierMax = EconomyRow["ScoreMultiplierMax"].Int(1);
	return true;
}

const ShipData* GameData::FindShip(const std::string& Name) const { return FindByName(Ships, Name); }
const WeaponData* GameData::FindWeapon(const std::string& Name) const { return FindByName(Weapons, Name); }
const BossData* GameData::FindBoss(const std::string& Name) const { return FindByName(Bosses, Name); }

const MissionData* GameData::FindMission(int Number) const
{
	for (const MissionData& Mission : Missions)
	{
		if (Mission.Number == Number)
		{
			return &Mission;
		}
	}
	return nullptr;
}

int GameData::FindEnemy(const std::string& Name) const
{
	for (size_t i = 0; i < Enemies.size(); ++i)
	{
		if (Enemies[i].Name == Name)
		{
			return static_cast<int>(i);
		}
	}
	return -1;
}

std::vector<DialogueLine> GameData::Scene(int Mission, const std::string& Trigger) const
{
	std::vector<DialogueLine> Out;
	for (const DialogueLine& Line : Dialogue)
	{
		if (Line.Mission == Mission && Line.Trigger == Trigger)
		{
			Out.push_back(Line);
		}
	}
	return Out;
}
}
