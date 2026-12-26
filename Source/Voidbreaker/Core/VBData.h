// Typed copies of Content/Data/*.json. See docs/02-game-design.md for what the values mean.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace vb
{
struct ShipData
{
	std::string Name, DisplayName, Role, Special, SpecialName, SpecialNote;
	int Tier = 1, Price = 0, UnlockMission = 0;
	float Hull = 0, Shield = 0, Speed = 0, Damage = 0, FireRate = 0;
	int Missiles = 0;
};

struct WeaponData
{
	std::string Name, DisplayName;
	int Shots = 0, MinShipTier = 1, Price = 0, UnlockMission = 0;
	float DamagePerShot = 0;
	bool Pierces = false;
	int Chains = 0; // Enemies that each hit jumps to.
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

enum class EMove : uint8_t { Strafe, Hold, Swoop, Mirror };

enum class EAttack : uint8_t
{
	Guns,   // Guns along the hull, aimed between the player and where the player will be.
	Fan,    // Shots spread over Arc degrees around the aim.
	Ring,   // Shots in every direction.
	Spiral, // Arms that turn by Arc degrees each shot.
	Wall,   // A row of shots across the field with a gap Width wide.
	Beam,   // Vertical beams that are marked for Warn seconds first.
	Summon, // Calls Count of an enemy.
	Feed,   // Calls enemies that heal the boss if they reach it.
	Orbs,   // Slow shots that follow the player.
	Charge, // Dives down the field and returns.
	Blink,  // Teleports and leaves a ring of shots behind.
	Rocks,  // Throws solid objects.
	Well,   // Gravity that bends every shot nearby.
	Shrink, // Pushes the sides of the field in to Width.
	Pull,   // Drags the player toward the boss.
	Copy,   // Fires when the player fires.
	Swap,   // Trades places with a decoy.
};

struct AttackData
{
	EAttack Kind = EAttack::Guns;
	float Every = 1, First = 0; // Seconds between uses, and before the first one.
	int Count = 1;
	float Speed = 0, Damage = 0, Aim = 0, Lead = 0, Arc = 0, Width = 0, Warn = 0, Seconds = 0;
	float Heal = 0;               // Share of full health for each meal.
	float Burst = 0, Rest = 0;    // Fires for Burst seconds, then rests.
	float Exposed = 1;            // Damage the boss takes while a beam is out.
	bool AltStyle = false;        // A crusher in place of a beam, or a wreck in place of a rock.
	std::string Enemy;
};

struct StageData
{
	EMove Move = EMove::Strafe;
	float Speed = 0;
	bool Sequence = false; // One attack at a time, in order.
	float Exposed = 1;     // Damage taken during the whole stage.
	std::vector<AttackData> Attacks;
};

struct PartData
{
	float X = 0, Health = 0;
};

struct BossData
{
	std::string Name, DisplayName;
	float Health = 0;
	int Points = 0, Phases = 1;

	// The hull is a long capsule across the field, reaching HalfLength to each side.
	float Radius = 0, HalfLength = 0, ContactDamage = 0;
	std::vector<PartData> Parts; // Armour or turrets. The hull cannot be hurt until all are gone.
	std::vector<float> Decoys;   // Where false copies fly, measured from the real one.
	std::vector<StageData> Stages; // One per phase.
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

enum class EHazard : uint8_t { None, Rocks, Blackout, Crushers, Pods, Folds };

struct MissionData
{
	std::string Name, DisplayName, MiniBoss, Boss;
	int Number = 0, FirstClearBonus = 0;
	float EnemyHealthScale = 1, PointsScale = 1;
	EHazard Hazard = EHazard::None;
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
	float OrbTurnDegrees, OrbSeconds, DyingSeconds;
	float CloakSeconds, CloakDamage, SiegeSeconds, SiegeHalfWidth, SiegeDamage, PhaseSeconds, PhaseSpeed, StormDamage, StormBossDamage;
	float ChainRange, ChainDamage, ShieldedDamage;
	float RockEvery, RockHealth, RockDamage, BlackoutEvery, BlackoutSeconds;
	float CrusherEvery, CrusherHalfWidth, CrusherWarn, CrusherSeconds, CrusherDamage;
	float PodEvery, PodHealth, PodDamage, FoldEvery, FoldHalfWidth, FoldSeconds;
	float RollSeconds, RollCooldown, RollSpeed;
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
