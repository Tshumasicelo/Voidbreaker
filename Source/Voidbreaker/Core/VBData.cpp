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
	VB_FIELD(OrbTurnDegrees), VB_FIELD(OrbSeconds), VB_FIELD(DyingSeconds), VB_FIELD(CloakSeconds), VB_FIELD(CloakDamage),
	VB_FIELD(SiegeSeconds), VB_FIELD(SiegeHalfWidth), VB_FIELD(SiegeDamage), VB_FIELD(PhaseSeconds), VB_FIELD(PhaseSpeed),
	VB_FIELD(StormDamage), VB_FIELD(StormBossDamage), VB_FIELD(ChainRange), VB_FIELD(ChainDamage), VB_FIELD(ShieldedDamage),
	VB_FIELD(RockEvery), VB_FIELD(RockHealth), VB_FIELD(RockDamage), VB_FIELD(BlackoutEvery), VB_FIELD(BlackoutSeconds),
	VB_FIELD(CrusherEvery), VB_FIELD(CrusherHalfWidth), VB_FIELD(CrusherWarn), VB_FIELD(CrusherSeconds), VB_FIELD(CrusherDamage),
	VB_FIELD(PodEvery), VB_FIELD(PodHealth), VB_FIELD(PodDamage), VB_FIELD(FoldEvery), VB_FIELD(FoldHalfWidth),
	VB_FIELD(FoldSeconds), VB_FIELD(RollSeconds), VB_FIELD(RollCooldown), VB_FIELD(RollSpeed),
};
#undef VB_FIELD

// Turns a word from a data file into a value. Returns false if the word is unknown.
template <typename E, size_t N>
bool FromWord(const char* const (&Words)[N], const std::string& Word, E& Out)
{
	for (size_t i = 0; i < N; ++i)
	{
		if (Word == Words[i])
		{
			Out = static_cast<E>(i);
			return true;
		}
	}
	return false;
}

// In the same order as the enums.
const char* const MoveWords[] = { "Strafe", "Hold", "Swoop", "Mirror" };
const char* const AttackWords[] = { "Guns", "Fan", "Ring", "Spiral", "Wall", "Beam", "Summon", "Feed", "Orbs", "Charge", "Blink", "Rocks", "Well", "Shrink", "Pull", "Copy", "Swap" };
const char* const HazardWords[] = { "None", "Rocks", "Blackout", "Crushers", "Pods", "Folds" };

bool ReadStage(const Json& Row, StageData& Out, std::string& Error)
{
	if (!FromWord(MoveWords, Row["Move"].Str(), Out.Move))
	{
		Error = "unknown move " + Row["Move"].Str();
		return false;
	}
	Out.Speed = Row["Speed"].Num();
	Out.Sequence = Row["Sequence"].Flag();
	Out.Exposed = Row["Exposed"].Num(1.f);
	for (const Json& A : Row["Attacks"].Elements())
	{
		AttackData Attack;
		if (!FromWord(AttackWords, A["Kind"].Str(), Attack.Kind))
		{
			Error = "unknown attack " + A["Kind"].Str();
			return false;
		}
		Attack.Every = A["Every"].Num(1.f);
		Attack.First = A["First"].Num(Attack.Every);
		Attack.Count = A["Count"].Int(1);
		Attack.Speed = A["Speed"].Num();
		Attack.Damage = A["Damage"].Num();
		Attack.Aim = A["Aim"].Num();
		Attack.Lead = A["Lead"].Num();
		Attack.Arc = A["Arc"].Num();
		Attack.Width = A["Width"].Num();
		Attack.Warn = A["Warn"].Num();
		Attack.Seconds = A["Seconds"].Num();
		Attack.Heal = A["Heal"].Num();
		Attack.Burst = A["Burst"].Num();
		Attack.Rest = A["Rest"].Num();
		Attack.Exposed = A["Exposed"].Num(1.f);
		Attack.AltStyle = !A["Style"].IsNull();
		Attack.Enemy = A["Enemy"].Str();
		if (Attack.Every <= 0.f || Attack.Count < 1)
		{
			Error = "an attack needs a positive Every and Count";
			return false;
		}
		Out.Attacks.push_back(std::move(Attack));
	}
	if (Out.Attacks.empty())
	{
		Error = "a stage has no attacks";
		return false;
	}
	return true;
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
		S.Special = R["Special"].Str();
		S.SpecialName = R["SpecialName"].Str();
		S.SpecialNote = R["SpecialNote"].Str();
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
		W.Pierces = R["Pierces"].Flag();
		W.Chains = R["Chains"].Int();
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
		B.Radius = T["Radius"].Num();
		B.HalfLength = T["HalfLength"].Num();
		B.ContactDamage = T["ContactDamage"].Num();
		for (const Json& Part : T["Parts"].Elements())
		{
			B.Parts.push_back({ Part.At(0).Num(), Part.At(1).Num() });
		}
		for (const Json& Decoy : T["Decoys"].Elements())
		{
			B.Decoys.push_back(Decoy.Num());
		}
		for (const Json& StageRow : T["Stages"].Elements())
		{
			StageData Stage;
			if (!ReadStage(StageRow, Stage, Error))
			{
				Error = "bosses.json: " + B.Name + ": " + Error;
				return false;
			}
			for (const AttackData& Attack : Stage.Attacks)
			{
				if ((Attack.Kind == EAttack::Summon || Attack.Kind == EAttack::Feed) && FindEnemy(Attack.Enemy) < 0)
				{
					Error = "bosses.json: " + B.Name + " calls an unknown enemy " + Attack.Enemy;
					return false;
				}
			}
			B.Stages.push_back(std::move(Stage));
		}
		if (B.Radius <= 0.f || B.Stages.size() != static_cast<size_t>(B.Phases))
		{
			Error = "bosses.json: " + B.Name + " needs a radius and one stage per phase";
			return false;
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
		if (!FromWord(HazardWords, R["HazardKind"].Str(), M.Hazard))
		{
			Error = "missions.json: unknown hazard in " + M.Name;
			return false;
		}
		if (!FindBoss(M.Boss) || (!M.MiniBoss.empty() && !FindBoss(M.MiniBoss)))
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
