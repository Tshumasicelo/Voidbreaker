// Typed copies of Content/Data/*.json. See docs/02-game-design.md for what the values mean.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace vb
{
struct ShipData
{
	std::string Name, DisplayName, Role;
	int Tier = 1, Price = 0, UnlockMission = 0;
	float Hull = 0, Shield = 0, Speed = 0, Damage = 0, FireRate = 0;
	int Missiles = 0;
};

struct WeaponData
{
	std::string Name, DisplayName;
	int Shots = 0, MinShipTier = 1, Price = 0, UnlockMission = 0;
	float DamagePerShot = 0;
};

struct UpgradeData
{
	std::string Name, DisplayName, Stat;
	float BonusPerLevel = 0;
	std::vector<int> Costs; // One per level.
};

struct EnemyData
{
	std::string Name, DisplayName;
	float Health = 0, Radius = 0, Speed = 0, ContactDamage = 0, ShotDamage = 0, ShotInterval = 0, BulletSpeed = 0;
	float AimDegrees = 0; // How far shots may turn toward the player.
	int Points = 0;
};

struct BossData
{
	std::string Name, DisplayName;
	float Health = 0;
	int Points = 0, Phases = 1;

	// Combat values. Radius is 0 until the boss has been built.
	// The hull is a long capsule across the field, reaching HalfLength to each side.
	float Radius = 0, HalfLength = 0, Speed = 0, ContactDamage = 0, ShotDamage = 0, Warning = 0, EscortInterval = 0;
	std::vector<float> FanShots, FanInterval, BulletSpeed, AimDegrees; // One value per phase.
	std::vector<float> AimLead; // 0 aims at the player, 1 at where the player will be when the shot arrives.
	std::string EscortEnemy;
	int EscortCount = 0;
};

struct PickupData
{
	std::string Name, DisplayName, Effect;
	float Weight = 0, Seconds = 0, Value = 0;
};

struct UnitData
{
	std::string Enemy;
	int Count = 0;
};

struct WaveData
{
	std::string Formation;
	std::vector<UnitData> Units;
};

struct MissionData
{
	std::string Name, DisplayName, MiniBoss, Boss;
	int Number = 0, FirstClearBonus = 0;
	float EnemyHealthScale = 1, PointsScale = 1;
	std::vector<WaveData> Waves;
};

struct DialogueLine
{
	int Mission = 0;
	std::string Trigger, Speaker, Text;
};

struct CombatData
{
	float FieldHalfWidth, FieldHalfHeight;
	float PlayerForwardLimit; // How far up the field the player can fly.
	float PlayerRadius, PlayerResponse, HitInvulnerableSeconds;
	float ShieldRegenDelay, ShieldRegenPerSecond;
	float BulletSpeed, BulletRadius, EnemyBulletRadius, SpreadDegrees;
	float MissileDamage, MissileSpeed, MissileTurnDegrees, MissileCooldown, MissilesPerWave;
	float ShieldAbilitySeconds, ShieldAbilityCooldown;
	float SpecialChargePerKill, SpecialChargePerBossHit;
	float BarrageVolleys, BarrageShots, BarrageArcDegrees, BarrageInterval;
	float PickupFallSpeed, PickupRadius;
	float KillsPerMultiplier, WavePause, CombatLineSeconds, MaxBullets;
};

struct EconomyData
{
	float PerformanceBonusMax = 0, ReplayBonusShare = 0, PointsKeptOnFailure = 0, PickupDropChance = 0;
	int ScoreMultiplierMax = 1;
};

struct GameData
{
	std::vector<ShipData> Ships;
	std::vector<WeaponData> Weapons;
	std::vector<UpgradeData> Upgrades;
	std::vector<EnemyData> Enemies;
	std::vector<BossData> Bosses;
	std::vector<PickupData> Pickups;
	std::vector<MissionData> Missions;
	std::vector<DialogueLine> Dialogue;
	CombatData Combat{};
	EconomyData Economy;

	// ReadFile receives a name such as "ships.json" and returns false if it cannot be read.
	using FileReader = std::function<bool(const std::string& Name, std::string& OutText)>;
	bool Load(const FileReader& ReadFile, std::string& Error);

	const ShipData* FindShip(const std::string& Name) const;
	const WeaponData* FindWeapon(const std::string& Name) const;
	const BossData* FindBoss(const std::string& Name) const;
	const MissionData* FindMission(int Number) const;
	int FindEnemy(const std::string& Name) const; // Index, or -1.
	std::vector<DialogueLine> Scene(int Mission, const std::string& Trigger) const;
};
}
