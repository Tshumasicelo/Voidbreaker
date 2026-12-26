// One attempt at a mission: movement, weapons, enemies, boss, scoring and dialogue flow.
//
// No engine dependency. The simulation always advances in steps of 1/60 s, so the game plays the
// same at any screen refresh rate. The field is centred on (0, 0) with +Y toward the enemy side.
#pragma once

#include "VBData.h"

#include <cstdint>
#include <string>
#include <vector>

namespace vb
{
constexpr float StepSeconds = 1.f / 60.f;

struct Vec2
{
	float X = 0, Y = 0;
};

// What the player takes into a mission: a ship with its upgrades applied, and a gun.
struct Loadout
{
	ShipData Ship;
	WeaponData Weapon;
};

struct Input
{
	Vec2 Move; // Each axis from -1 to 1.
	bool Fire = false, Missile = false, Shield = false, Special = false, Roll = false;
};

enum class EStage : uint8_t
{
	Intro,      // Dialogue
	Waves,
	MiniIntro,  // Dialogue
	MiniFight,
	BossIntro,  // Dialogue
	BossFight,
	BossDefeat, // Dialogue
	Complete,   // Dialogue
	Victory,
	Defeat,
};

enum class EShot : uint8_t { Laser, Missile, Enemy };

enum class EPickupEffect : uint8_t { SpeedMultiplier, Invulnerable, ExtraShots, FireRateMultiplier, DamageMultiplier, RestoreHull, Count };

enum class EEvent : uint8_t { PlayerShot, MissileShot, EnemyShot, Hit, Explosion, PlayerHit, ShieldHit, PlayerDestroyed, Pickup, BossWarning, BossPhase, BossDestroyed,
	PartDestroyed, BeamWarning, BeamFire, Blink, SpecialUsed, ShieldUp, Dash, Heal, Slam, Roll };

struct Event
{
	EEvent Type = EEvent::Hit;
	Vec2 Pos;
	float Size = 0;
};

struct Player
{
	Vec2 Pos, Prev, Velocity;
	float Hull = 0, MaxHull = 0, Shield = 0, MaxShield = 0;
	int Missiles = 0, MaxMissiles = 0;
	float FireCooldown = 0, MissileCooldown = 0;
	float ShieldActive = 0, ShieldCooldown = 0;
	float SpecialCharge = 0; // 0 to 1.
	int BarrageLeft = 0;
	float BarrageTimer = 0;
	float SpecialSeconds = 0; // Time left on a special that lasts.
	bool Cloaked = false, Phased = false, Sieging = false;
	float RollLeft = 0, RollCooldown = 0; // A barrel roll. Seconds left of each.
	float RollSide = 1;                   // -1 to the left, 1 to the right.
	float HitInvulnerable = 0, SinceDamage = 0;
	float EffectSeconds[static_cast<size_t>(EPickupEffect::Count)] = {};
	float EffectValue[static_cast<size_t>(EPickupEffect::Count)] = {};

	bool Has(EPickupEffect Effect) const { return EffectSeconds[static_cast<size_t>(Effect)] > 0.f; }
	bool Untouchable() const { return Phased || RollLeft > 0.f; }
	float Value(EPickupEffect Effect, float Otherwise) const { return Has(Effect) ? EffectValue[static_cast<size_t>(Effect)] : Otherwise; }
};

struct Enemy
{
	int Id = 0;
	int Type = 0; // Index into GameData::Enemies.
	Vec2 Pos, Prev;
	float BaseX = 0, Age = 0;
	float Health = 0, MaxHealth = 0;
	float FireTimer = 0;
	int BurstLeft = 0;

	// What it is doing now. The meaning of Step depends on the kind of enemy.
	int Step = 0;
	float StepTimer = 0;
	Vec2 Velocity, Spot; // Spot is where it holds, or where it will ram.
	bool Shielded = false;
	bool Meal = false;   // Flies to the boss to heal it.
	bool Alive = true;
};

// Things in the field that are neither ships nor shots.
enum class EThing : uint8_t { Rock, Wreck, Pod, Beam, Crusher, Well, Echo };

struct Thing
{
	int Id = 0;
	EThing Kind = EThing::Rock;
	Vec2 Pos, Prev, Velocity;
	float Radius = 0;    // Half the width, for beams and crushers.
	float Health = 0;
	float Age = 0, Warn = 0, Seconds = 0;
	float Damage = 0, ShotSpeed = 0;
	int Shots = 0;
	bool Fired = false, Alive = true;

	bool IsLane() const { return Kind == EThing::Beam || Kind == EThing::Crusher; }
	bool IsSolid() const { return Kind == EThing::Rock || Kind == EThing::Wreck || Kind == EThing::Pod; }
	bool Active() const { return Age >= Warn; }
};

struct BossPart
{
	float X = 0, Health = 0, MaxHealth = 0;
};

struct Boss
{
	const BossData* Data = nullptr;
	Vec2 Pos, Prev;
	float Health = 0, MaxHealth = 0;
	int Phase = 0; // Starts at 0.
	float Direction = 1, Clock = 0;
	bool Entering = true, Active = false;
	bool Dying = false;       // The wreck is still in view, but the fight is over.
	std::vector<BossPart> Parts;
	std::vector<float> Decoys;
	std::vector<float> Timers; // One per attack in the current stage.
	size_t Turn = 0;           // The next attack, in stages that go in order.
	float BurstClock = 0, SpinAngle = 0;
	float ExposedSeconds = 0, ExposedDamage = 1;
	float PullSeconds = 0, PullSpeed = 0;
	bool Warned = false;

	enum class EDive : uint8_t { None, Warning, Down, Up };
	EDive Dive = EDive::None;
	float DiveTimer = 0, DiveX = 0, DiveDamage = 0;

	bool Armoured() const { return !Parts.empty(); }
};

struct Bullet
{
	int Id = 0;
	EShot Kind = EShot::Laser;
	Vec2 Pos, Prev, Velocity;
	float Damage = 0, Radius = 0;
	float Homing = 0; // Seconds left of following the player.
	bool Pierces = false;
	int Chains = 0, LastHit = 0;
	bool Alive = true;
};

struct Pickup
{
	int Id = 0;
	int Type = 0; // Index into GameData::Pickups.
	Vec2 Pos, Prev;
	bool Alive = true;
};

struct Payout
{
	int KillPoints = 0, PerformanceBonus = 0, ClearBonus = 0, Total = 0;
};

class Mission
{
public:
	// True if every enemy and boss in the mission has been built.
	static bool IsPlayable(const GameData& InData, int MissionNumber, std::string* Reason = nullptr);

	// GameData must outlive the mission. Fails if the mission is not playable yet.
	bool Start(const GameData& InData, int MissionNumber, const Loadout& InLoadout, bool FirstClear, uint32_t Seed, std::string& Error);

	void Advance(float RealSeconds, const Input& In);

	// Dialogue. Tapping goes to the next line, and skipping goes to the end of the scene.
	bool InDialogue() const;
	// A boss is talking before its fight. GetBoss() is in place but not active.
	bool InBossIntro() const { return Stage == EStage::MiniIntro || Stage == EStage::BossIntro; }
	const DialogueLine* CurrentLine() const;
	void NextLine();
	void SkipDialogue();
	const DialogueLine* CombatLine() const; // Short radio message during combat, or null.

	EStage GetStage() const { return Stage; }
	bool Finished() const { return Stage == EStage::Victory || Stage == EStage::Defeat; }
	Payout GetPayout() const;

	const GameData& GetData() const { return *Data; }
	const MissionData& GetMission() const { return *Info; }
	const Loadout& GetLoadout() const { return Gear; }
	const Player& GetPlayer() const { return Ship; }
	const Boss& GetBoss() const { return Commander; }
	const std::vector<Enemy>& GetEnemies() const { return Enemies; }
	const std::vector<Bullet>& GetBullets() const { return Bullets; }
	const std::vector<Pickup>& GetPickups() const { return Pickups; }
	const std::vector<Thing>& GetThings() const { return Things; }
	float GetBlackout() const { return Blackout; } // 0 is full light and 1 is dark.
	float GetEdge() const { return Edge; }         // How far the field reaches to each side now.
	const std::vector<Event>& GetEvents() const { return Events; }
	void ClearEvents() { Events.clear(); }

	int GetWave() const { return Wave; } // 1-based once waves have started.
	int GetScore() const { return Score; }
	int GetMultiplier() const;
	float GetSpecialCharge() const { return Ship.SpecialCharge; }
	float InterpolationAlpha() const { return static_cast<float>(Accumulator / static_cast<double>(StepSeconds)); }
	int GetKills() const { return Kills; }
	int GetSpawned() const { return Spawned; }

private:
	void Step(const Input& In);
	void Enter(EStage Next);
	void SpawnWave(const WaveData& WaveInfo);
	void SpawnEnemy(int Type, Vec2 Pos);
	void StepPlayer(const Input& In);
	void StepEnemies();
	void StepTrooper(Enemy& E, const EnemyData& Kind);
	void StepInterceptor(Enemy& E, const EnemyData& Kind);
	void Shoot(const Enemy& E, const EnemyData& Kind, float Limit);
	void StepBoss();
	void MoveBoss(const StageData& Now);
	bool StepDive();
	void StepAttacks(const StageData& Now);
	void Attack(const AttackData& Item);
	void ShowBoss(const BossData* Which);
	void BeginBoss(const BossData* Which);
	void EndBoss();
	float AimLimit(float Limit) const { return Ship.Cloaked ? 0.f : Limit; }
	void StepHazard();
	void StepThings();
	void AddLane(EThing Kind, float X, float HalfWidth, float Warn, float Seconds, float Damage);
	void AddRock(EThing Kind, Vec2 Pos, Vec2 Velocity, float Radius, float Damage);
	void UseSpecial();
	void StepSpecial();
	void StepBullets();
	void StepPickups();
	void Collide();
	void RemoveDead();
	Bullet* AddBullet(EShot Kind, Vec2 Pos, Vec2 Velocity, float Damage, float Radius); // Null if there are too many.
	void FireLaser();
	void DamageEnemy(Enemy& Target, float Damage);
	void DamageBoss(float Damage, float X);
	void Chain(const Bullet& From, Vec2 Pos);
	void DamagePlayer(float Damage);
	void Collect(const PickupData& Item);
	void Emit(EEvent Type, Vec2 Pos, float Size = 0);
	void Say(const DialogueLine& Line);
	float Random(); // 0 up to, but not including, 1.

	const GameData* Data = nullptr;
	const MissionData* Info = nullptr;
	Loadout Gear;

	EStage Stage = EStage::Intro;
	std::vector<DialogueLine> Lines, CombatLines;
	DialogueLine Radio;
	size_t LineIndex = 0;
	float CombatLineTimer = 0;

	Player Ship;
	Boss Commander;
	std::vector<Enemy> Enemies;
	std::vector<Bullet> Bullets;
	std::vector<Pickup> Pickups;
	std::vector<Thing> Things;
	std::vector<Event> Events;

	Input Previous;
	double Accumulator = 0;
	uint32_t RandomState = 1;
	int NextId = 1;
	int Wave = 0, Kills = 0, Spawned = 0, ComboKills = 0;
	int Score = 0;
	float KillPoints = 0, WaveTimer = 0, DyingTimer = 0;
	float HazardTimer = 0, Blackout = 0, BlackoutTimer = 0;
	float Edge = 0, EdgeTarget = 0, EdgeTimer = 0;
	bool IsFirstClear = true;
};
}
