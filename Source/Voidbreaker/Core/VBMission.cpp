#include "VBMission.h"

#include <algorithm>
#include <cmath>

namespace vb
{
namespace
{
constexpr float DegreesToRadians = 3.14159265f / 180.f;
constexpr float SpawnMargin = 40.f;   // Enemies start this far above the field.
constexpr float RemoveMargin = 60.f;  // Objects are removed this far outside it.
constexpr float MaxFrameSeconds = 0.1f;

struct EffectName
{
	const char* Name;
	EPickupEffect Effect;
};

const EffectName EffectNames[] = {
	{ "SpeedMultiplier", EPickupEffect::SpeedMultiplier },
	{ "Invulnerable", EPickupEffect::Invulnerable },
	{ "ExtraShots", EPickupEffect::ExtraShots },
	{ "FireRateMultiplier", EPickupEffect::FireRateMultiplier },
	{ "DamageMultiplier", EPickupEffect::DamageMultiplier },
	{ "RestoreHull", EPickupEffect::RestoreHull },
};

// Enemy behaviours that exist so far. The rest arrive with the missions that introduce them.
const char* const BuiltEnemies[] = { "Scout", "Fighter", "Bulwark" };

bool IsBuilt(const std::string& EnemyName)
{
	return std::any_of(std::begin(BuiltEnemies), std::end(BuiltEnemies), [&](const char* Name) { return EnemyName == Name; });
}

bool Touching(Vec2 A, float RadiusA, Vec2 B, float RadiusB)
{
	const float X = A.X - B.X, Y = A.Y - B.Y, R = RadiusA + RadiusB;
	return X * X + Y * Y < R * R;
}

bool TouchingBoss(Vec2 Pos, float Radius, const Boss& B)
{
	const float Reach = B.Data->HalfLength;
	const Vec2 Nearest{ std::min(B.Pos.X + Reach, std::max(B.Pos.X - Reach, Pos.X)), B.Pos.Y };
	return Touching(Pos, Radius, Nearest, B.Data->Radius);
}

// 0 degrees points up the field and positive angles turn to the right.
Vec2 Aim(float Degrees, float Speed)
{
	return { std::sin(Degrees * DegreesToRadians) * Speed, std::cos(Degrees * DegreesToRadians) * Speed };
}

// Angle for a shot that travels down the field, turned toward Target by at most Limit degrees.
float AimDown(Vec2 From, Vec2 Target, float Limit)
{
	const float Down = std::max(1.f, From.Y - Target.Y);
	const float Offset = std::atan2(Target.X - From.X, Down) / DegreesToRadians;
	return 180.f - std::min(Limit, std::max(-Limit, Offset));
}

float CountDown(float Timer) { return std::max(0.f, Timer - StepSeconds); }

template <typename T>
void EraseDead(std::vector<T>& Items)
{
	Items.erase(std::remove_if(Items.begin(), Items.end(), [](const T& Item) { return !Item.Alive; }), Items.end());
}
}

bool Mission::IsPlayable(const GameData& InData, int MissionNumber, std::string* Reason)
{
	const auto Fail = [&](const std::string& Why)
	{
		if (Reason)
		{
			*Reason = Why;
		}
		return false;
	};
	const MissionData* Found = InData.FindMission(MissionNumber);
	if (!Found)
	{
		return Fail("unknown mission");
	}
	const BossData* FoundBoss = InData.FindBoss(Found->Boss);
	if (!FoundBoss || FoundBoss->Radius <= 0.f || !Found->MiniBoss.empty())
	{
		return Fail("mission " + std::to_string(MissionNumber) + " has bosses that are not built yet");
	}
	for (const WaveData& WaveInfo : Found->Waves)
	{
		for (const UnitData& Unit : WaveInfo.Units)
		{
			if (!IsBuilt(Unit.Enemy))
			{
				return Fail("enemy not built yet: " + Unit.Enemy);
			}
		}
	}
	return true;
}

bool Mission::Start(const GameData& InData, int MissionNumber, const Loadout& InLoadout, bool FirstClear, uint32_t Seed, std::string& Error)
{
	if (!IsPlayable(InData, MissionNumber, &Error))
	{
		return false;
	}
	if (InLoadout.Ship.Hull <= 0.f || InLoadout.Ship.FireRate <= 0.f || InLoadout.Weapon.Shots < 1)
	{
		Error = "the ship or weapon has no data";
		return false;
	}
	const Loadout Chosen = InLoadout; // It may belong to this mission, which is about to be cleared.

	*this = Mission();
	Data = &InData;
	Info = InData.FindMission(MissionNumber);
	Gear = Chosen;
	IsFirstClear = FirstClear;
	RandomState = Seed ? Seed : 1u;
	CombatLines = InData.Scene(MissionNumber, "Combat");

	Ship.MaxHull = Ship.Hull = Chosen.Ship.Hull;
	Ship.MaxShield = Ship.Shield = Chosen.Ship.Shield;
	Ship.MaxMissiles = Ship.Missiles = Chosen.Ship.Missiles;
	Ship.Pos = Ship.Prev = { 0.f, -InData.Combat.FieldHalfHeight * 0.6f };
	Commander.Data = InData.FindBoss(Info->Boss);
	Commander.MaxHealth = Commander.Health = Commander.Data->Health;

	Enter(EStage::Intro);
	return true;
}

float Mission::Random()
{
	// xorshift32
	RandomState ^= RandomState << 13;
	RandomState ^= RandomState >> 17;
	RandomState ^= RandomState << 5;
	return static_cast<float>(RandomState >> 8) / 16777216.f;
}

void Mission::Emit(EEvent Type, Vec2 Pos, float Size)
{
	Events.push_back({ Type, Pos, Size });
}

// ---- Mission flow ----

void Mission::Enter(EStage Next)
{
	Stage = Next;
	Lines.clear();
	LineIndex = 0;
	switch (Next)
	{
	case EStage::Intro:
		Lines = Data->Scene(Info->Number, "Intro");
		break;
	case EStage::Waves:
		WaveTimer = Data->Combat.WavePause;
		break;
	case EStage::BossIntro:
		// Clear the field so nothing hits the player while reading.
		Bullets.clear();
		CombatLineTimer = 0;
		Lines = Data->Scene(Info->Number, "BossIntro");
		break;
	case EStage::BossFight:
	{
		Commander.Active = true;
		Commander.Pos = Commander.Prev = { 0.f, Data->Combat.FieldHalfHeight + Commander.Data->Radius + SpawnMargin };
		Commander.FanTimer = Commander.Data->FanInterval[0];
		Commander.EscortTimer = 0.f;
		break;
	}
	case EStage::BossDefeat:
		Bullets.clear();
		for (Enemy& E : Enemies)
		{
			Emit(EEvent::Explosion, E.Pos, Data->Enemies[static_cast<size_t>(E.Type)].Radius);
		}
		Enemies.clear();
		Commander.Active = false;
		Lines = Data->Scene(Info->Number, "BossDefeat");
		break;
	case EStage::Complete:
		Lines = Data->Scene(Info->Number, "Complete");
		break;
	case EStage::Victory:
	case EStage::Defeat:
		Bullets.clear();
		CombatLineTimer = 0;
		break;
	}
	if (InDialogue() && Lines.empty())
	{
		SkipDialogue();
	}
}

bool Mission::InDialogue() const
{
	return Stage == EStage::Intro || Stage == EStage::BossIntro || Stage == EStage::BossDefeat || Stage == EStage::Complete;
}

const DialogueLine* Mission::CurrentLine() const
{
	return InDialogue() && LineIndex < Lines.size() ? &Lines[LineIndex] : nullptr;
}

void Mission::NextLine()
{
	if (InDialogue() && ++LineIndex >= Lines.size())
	{
		SkipDialogue();
	}
}

void Mission::SkipDialogue()
{
	switch (Stage)
	{
	case EStage::Intro: Enter(EStage::Waves); break;
	case EStage::BossIntro: Enter(EStage::BossFight); break;
	case EStage::BossDefeat: Enter(EStage::Complete); break;
	case EStage::Complete: Enter(EStage::Victory); break;
	default: break;
	}
}

const DialogueLine* Mission::CombatLine() const
{
	return CombatLineTimer > 0.f && CombatIndex < CombatLines.size() ? &CombatLines[CombatIndex] : nullptr;
}

void Mission::SetCombatLine(size_t Index)
{
	CombatIndex = Index;
	CombatLineTimer = Data->Combat.CombatLineSeconds;
}

void Mission::Advance(float RealSeconds, const Input& In)
{
	if (InDialogue() || Finished())
	{
		Accumulator = 0;
		Previous = In;
		return;
	}
	// A long stall slows the game down instead of making it jump.
	Accumulator += static_cast<double>(std::min(std::max(RealSeconds, 0.f), MaxFrameSeconds));
	while (Accumulator >= static_cast<double>(StepSeconds) && !InDialogue() && !Finished())
	{
		Accumulator -= static_cast<double>(StepSeconds);
		Step(In);
	}
}

void Mission::Step(const Input& In)
{
	CombatLineTimer = CountDown(CombatLineTimer);

	StepPlayer(In);
	StepEnemies();
	StepBoss();
	StepBullets();
	StepPickups();
	Collide();
	RemoveDead();
	Previous = In;

	if (Ship.Hull <= 0.f)
	{
		Emit(EEvent::PlayerDestroyed, Ship.Pos, 60.f);
		Enter(EStage::Defeat);
		return;
	}
	if (Stage == EStage::BossFight && Commander.Health <= 0.f)
	{
		Emit(EEvent::BossDestroyed, Commander.Pos, Commander.Data->Radius);
		KillPoints += static_cast<float>(Commander.Data->Points) * Info->PointsScale;
		Score += Commander.Data->Points * GetMultiplier();
		Enter(EStage::BossDefeat);
		return;
	}
	if (Stage == EStage::Waves && Enemies.empty())
	{
		WaveTimer = CountDown(WaveTimer);
		if (WaveTimer > 0.f)
		{
			return;
		}
		if (static_cast<size_t>(Wave) == Info->Waves.size())
		{
			Enter(EStage::BossIntro);
			return;
		}
		SpawnWave(Info->Waves[static_cast<size_t>(Wave)]);
		if (++Wave > 1)
		{
			Ship.Missiles = std::min(Ship.MaxMissiles, Ship.Missiles + static_cast<int>(Data->Combat.MissilesPerWave));
		}
		WaveTimer = Data->Combat.WavePause;

		// Spread the radio lines over the waves: with 3 lines and 6 waves, on waves 1, 3 and 5.
		const size_t Total = Info->Waves.size(), Count = CombatLines.size(), Index = static_cast<size_t>(Wave - 1);
		for (size_t i = 0; i < Count; ++i)
		{
			if (i * Total / Count == Index)
			{
				SetCombatLine(i);
			}
		}
	}
}

// ---- Spawning ----

void Mission::SpawnEnemy(int Type, Vec2 Pos)
{
	const EnemyData& Kind = Data->Enemies[static_cast<size_t>(Type)];
	Enemy E;
	E.Id = NextId++;
	E.Type = Type;
	E.Pos = E.Prev = Pos;
	E.BaseX = Pos.X;
	E.MaxHealth = E.Health = Kind.Health * Info->EnemyHealthScale;
	// Start partway through the interval so a formation does not fire in one volley.
	E.FireTimer = Kind.ShotInterval * (0.25f + 0.75f * Random());
	Enemies.push_back(E);
	++Spawned;
}

void Mission::SpawnWave(const WaveData& WaveInfo)
{
	const float Top = Data->Combat.FieldHalfHeight + SpawnMargin;
	const float Usable = Data->Combat.FieldHalfWidth * 0.75f;
	float RowY = Top;
	for (const UnitData& Unit : WaveInfo.Units)
	{
		const int Type = Data->FindEnemy(Unit.Enemy);
		const int Count = Unit.Count;
		const float Spacing = Count > 1 ? std::min(130.f, 2.f * Usable / static_cast<float>(Count - 1)) : 0.f;
		float RowDepth = 0.f;
		for (int i = 0; i < Count; ++i)
		{
			const float FromCentre = static_cast<float>(i) - static_cast<float>(Count - 1) * 0.5f;
			Vec2 Pos{ FromCentre * Spacing, 0.f };
			if (WaveInfo.Formation == "V")
			{
				Pos.Y = std::fabs(FromCentre) * 45.f;
			}
			else if (WaveInfo.Formation == "Column")
			{
				Pos.X = (i % 2 ? 1.f : -1.f) * 160.f;
				Pos.Y = static_cast<float>(i) * 80.f;
			}
			else if (WaveInfo.Formation == "Pincer")
			{
				const float Side = i % 2 ? 1.f : -1.f;
				Pos.X = Side * (Usable - static_cast<float>(i / 2) * 70.f);
				Pos.Y = static_cast<float>(i / 2) * 70.f;
			}
			// "Line" and "Wall" are a single straight row for each kind of enemy.
			RowDepth = std::max(RowDepth, Pos.Y);
			SpawnEnemy(Type, { Pos.X, RowY + Pos.Y });
		}
		RowY += RowDepth + 110.f;
	}
}

// ---- Player ----

void Mission::StepPlayer(const Input& In)
{
	const CombatData& C = Data->Combat;
	for (float& Seconds : Ship.EffectSeconds)
	{
		Seconds = CountDown(Seconds);
	}
	Ship.FireCooldown -= StepSeconds;
	Ship.MissileCooldown = CountDown(Ship.MissileCooldown);
	Ship.ShieldActive = CountDown(Ship.ShieldActive);
	Ship.ShieldCooldown = CountDown(Ship.ShieldCooldown);
	Ship.HitInvulnerable = CountDown(Ship.HitInvulnerable);
	Ship.SinceDamage += StepSeconds;
	if (Ship.SinceDamage >= C.ShieldRegenDelay)
	{
		Ship.Shield = std::min(Ship.MaxShield, Ship.Shield + C.ShieldRegenPerSecond * StepSeconds);
	}

	// Limit diagonal movement to the same top speed as straight movement.
	Vec2 Move = In.Move;
	const float Length = std::sqrt(Move.X * Move.X + Move.Y * Move.Y);
	if (Length > 1.f)
	{
		Move.X /= Length;
		Move.Y /= Length;
	}
	const float Speed = Gear.Ship.Speed * Ship.Value(EPickupEffect::SpeedMultiplier, 1.f);
	const float Blend = 1.f - std::exp(-C.PlayerResponse * StepSeconds);
	Ship.Velocity.X += (Move.X * Speed - Ship.Velocity.X) * Blend;
	Ship.Velocity.Y += (Move.Y * Speed - Ship.Velocity.Y) * Blend;
	Ship.Prev = Ship.Pos;
	const float LimitX = C.FieldHalfWidth - 24.f, LimitBack = C.FieldHalfHeight - 24.f;
	Ship.Pos.X = std::min(LimitX, std::max(-LimitX, Ship.Pos.X + Ship.Velocity.X * StepSeconds));
	Ship.Pos.Y = std::min(C.PlayerForwardLimit, std::max(-LimitBack, Ship.Pos.Y + Ship.Velocity.Y * StepSeconds));

	if (In.Fire)
	{
		// Adding to the cooldown keeps fire rates exact when they do not divide evenly into 60.
		while (Ship.FireCooldown <= 0.f)
		{
			FireLaser();
			Ship.FireCooldown += 1.f / (Gear.Ship.FireRate * Ship.Value(EPickupEffect::FireRateMultiplier, 1.f));
		}
	}
	Ship.FireCooldown = std::max(0.f, Ship.FireCooldown);

	if (In.Missile && !Previous.Missile && Ship.Missiles > 0 && Ship.MissileCooldown <= 0.f)
	{
		--Ship.Missiles;
		Ship.MissileCooldown = C.MissileCooldown;
		AddBullet(EShot::Missile, { Ship.Pos.X, Ship.Pos.Y + 20.f }, { 0.f, C.MissileSpeed }, C.MissileDamage, C.BulletRadius * 1.6f);
		Emit(EEvent::MissileShot, Ship.Pos);
	}
	if (In.Shield && !Previous.Shield && Ship.ShieldCooldown <= 0.f)
	{
		Ship.ShieldActive = C.ShieldAbilitySeconds;
		Ship.ShieldCooldown = C.ShieldAbilityCooldown;
	}
	if (In.Special && !Previous.Special && Ship.SpecialCharge >= 1.f)
	{
		Ship.SpecialCharge = 0.f;
		Ship.BarrageLeft = static_cast<int>(C.BarrageVolleys);
		Ship.BarrageTimer = 0.f;
	}
	Ship.BarrageTimer = CountDown(Ship.BarrageTimer);
	if (Ship.BarrageLeft > 0 && Ship.BarrageTimer <= 0.f)
	{
		--Ship.BarrageLeft;
		Ship.BarrageTimer = C.BarrageInterval;
		const int Shots = static_cast<int>(C.BarrageShots);
		for (int i = 0; i < Shots; ++i)
		{
			const float Part = static_cast<float>(i) / static_cast<float>(Shots - 1) - 0.5f;
			AddBullet(EShot::Laser, Ship.Pos, Aim(Part * C.BarrageArcDegrees, C.BulletSpeed), Gear.Ship.Damage, C.BulletRadius);
		}
		Emit(EEvent::PlayerShot, Ship.Pos);
	}
}

void Mission::FireLaser()
{
	const CombatData& C = Data->Combat;
	const float Damage = Gear.Ship.Damage * Gear.Weapon.DamagePerShot * Ship.Value(EPickupEffect::DamageMultiplier, 1.f);
	const int Extra = Gear.Weapon.Shots - 1 + static_cast<int>(Ship.Value(EPickupEffect::ExtraShots, 0.f));
	const Vec2 Muzzle{ Ship.Pos.X, Ship.Pos.Y + 22.f };
	for (int i = 0; i <= Extra; ++i)
	{
		const float Angle = (static_cast<float>(i) - static_cast<float>(Extra) * 0.5f) * C.SpreadDegrees;
		AddBullet(EShot::Laser, Muzzle, Aim(Angle, C.BulletSpeed), Damage, C.BulletRadius);
	}
	Emit(EEvent::PlayerShot, Muzzle);
}

void Mission::AddBullet(EShot Kind, Vec2 Pos, Vec2 Velocity, float Damage, float Radius)
{
	if (static_cast<float>(Bullets.size()) >= Data->Combat.MaxBullets)
	{
		return;
	}
	Bullet B;
	B.Id = NextId++;
	B.Kind = Kind;
	B.Pos = B.Prev = Pos;
	B.Velocity = Velocity;
	B.Damage = Damage;
	B.Radius = Radius;
	Bullets.push_back(B);
}

// ---- Enemies ----

void Mission::StepEnemies()
{
	const CombatData& C = Data->Combat;
	for (Enemy& E : Enemies)
	{
		const EnemyData& Kind = Data->Enemies[static_cast<size_t>(E.Type)];
		E.Age += StepSeconds;
		E.Prev = E.Pos;
		E.Pos.Y -= Kind.Speed * StepSeconds;
		if (Kind.Name == "Fighter")
		{
			E.Pos.X = E.BaseX + std::sin(E.Age * 1.8f) * 55.f;
		}
		if (E.Pos.Y < -C.FieldHalfHeight - RemoveMargin)
		{
			E.Alive = false; // Escaped. It gives no points.
			continue;
		}

		// Only fire while on screen, and not from behind the player's edge of the field.
		if (Kind.ShotInterval <= 0.f || E.Pos.Y > C.FieldHalfHeight || E.Pos.Y < -C.FieldHalfHeight * 0.5f)
		{
			continue;
		}
		E.FireTimer -= StepSeconds;
		if (E.FireTimer <= 0.f)
		{
			E.FireTimer = Kind.ShotInterval * (0.7f + 0.6f * Random());
			const Vec2 Muzzle{ E.Pos.X, E.Pos.Y - Kind.Radius };
			AddBullet(EShot::Enemy, Muzzle, Aim(AimDown(Muzzle, Ship.Pos, Kind.AimDegrees), Kind.BulletSpeed), Kind.ShotDamage, C.EnemyBulletRadius);
			Emit(EEvent::EnemyShot, Muzzle);
		}
	}
}

void Mission::StepBoss()
{
	Boss& B = Commander;
	if (!B.Active)
	{
		return;
	}
	const CombatData& C = Data->Combat;
	const BossData& Kind = *B.Data;
	B.Prev = B.Pos;
	const float HoldY = C.FieldHalfHeight - Kind.Radius - 30.f;
	if (B.Entering)
	{
		B.Pos.Y = std::max(HoldY, B.Pos.Y - 130.f * StepSeconds);
		B.Entering = B.Pos.Y > HoldY;
		return;
	}

	// Phases split the health bar evenly.
	const float Lost = 1.f - B.Health / B.MaxHealth;
	const int Phase = std::min(Kind.Phases - 1, static_cast<int>(Lost * static_cast<float>(Kind.Phases)));
	if (Phase > B.Phase)
	{
		B.Phase = Phase;
		B.FanTimer = 1.2f; // A short breather before the new pattern.
		B.Warned = false;
		Emit(EEvent::BossPhase, B.Pos, Kind.Radius);
	}
	const size_t P = static_cast<size_t>(B.Phase);

	const float Limit = std::max(0.f, C.FieldHalfWidth - Kind.HalfLength - Kind.Radius - 100.f);
	B.Pos.X += B.Direction * Kind.Speed * StepSeconds;
	if (std::fabs(B.Pos.X) >= Limit)
	{
		B.Pos.X = std::min(Limit, std::max(-Limit, B.Pos.X));
		B.Direction = B.Pos.X > 0.f ? -1.f : 1.f;
	}

	B.FanTimer -= StepSeconds;
	if (!B.Warned && B.FanTimer <= Kind.Warning)
	{
		B.Warned = true;
		Emit(EEvent::BossWarning, { B.Pos.X, B.Pos.Y - Kind.Radius }, 20.f);
	}
	if (B.FanTimer <= 0.f)
	{
		B.FanTimer += Kind.FanInterval[P];
		B.Warned = false;
		const int Shots = static_cast<int>(Kind.FanShots[P]);
		const float Arrival = std::max(0.f, B.Pos.Y - Ship.Pos.Y) / Kind.BulletSpeed[P];
		for (int i = 0; i < Shots; ++i)
		{
			const float Slot = static_cast<float>(i) - static_cast<float>(Shots - 1) * 0.5f;
			const Vec2 Muzzle{ B.Pos.X + Slot * 2.f * Kind.HalfLength / static_cast<float>(Shots), B.Pos.Y - Kind.Radius * 0.7f };
			// The guns share the work: the first aims at the player and the last aims furthest ahead.
			const float Lead = Kind.AimLead[P] * static_cast<float>(i) / static_cast<float>(std::max(1, Shots - 1));
			const Vec2 Target{ Ship.Pos.X + Ship.Velocity.X * Arrival * Lead, Ship.Pos.Y };
			AddBullet(EShot::Enemy, Muzzle, Aim(AimDown(Muzzle, Target, Kind.AimDegrees[P]), Kind.BulletSpeed[P]), Kind.ShotDamage, C.EnemyBulletRadius * 1.4f);
		}
		Emit(EEvent::EnemyShot, B.Pos);
	}

	if (B.Phase > 0 && Kind.EscortCount > 0)
	{
		B.EscortTimer -= StepSeconds;
		if (B.EscortTimer <= 0.f)
		{
			B.EscortTimer = Kind.EscortInterval;
			const int Type = Data->FindEnemy(Kind.EscortEnemy);
			for (int i = 0; Type >= 0 && i < Kind.EscortCount; ++i)
			{
				const float Side = i % 2 ? 1.f : -1.f;
				const float Depth = static_cast<float>(i / 2);
				SpawnEnemy(Type, { Side * (C.FieldHalfWidth * 0.55f - Depth * 110.f), C.FieldHalfHeight + SpawnMargin + Depth * 50.f });
			}
		}
	}
}

// ---- Bullets and pickups ----

void Mission::StepBullets()
{
	const CombatData& C = Data->Combat;
	for (Bullet& B : Bullets)
	{
		B.Prev = B.Pos;
		if (B.Kind == EShot::Missile)
		{
			// Turn toward the closest target.
			float Best = 1e12f;
			Vec2 Target = B.Pos;
			const auto Consider = [&](Vec2 Pos)
			{
				const float X = Pos.X - B.Pos.X, Y = Pos.Y - B.Pos.Y, Distance = X * X + Y * Y;
				if (Distance < Best && Pos.Y < C.FieldHalfHeight + SpawnMargin)
				{
					Best = Distance;
					Target = Pos;
				}
			};
			for (const Enemy& E : Enemies)
			{
				Consider(E.Pos);
			}
			if (Commander.Active)
			{
				Consider(Commander.Pos);
			}
			if (Best < 1e12f)
			{
				const float Pi = 180.f * DegreesToRadians;
				const float Now = std::atan2(B.Velocity.X, B.Velocity.Y);
				float Turn = std::atan2(Target.X - B.Pos.X, Target.Y - B.Pos.Y) - Now;
				Turn = Turn > Pi ? Turn - 2.f * Pi : (Turn < -Pi ? Turn + 2.f * Pi : Turn);
				const float Limit = C.MissileTurnDegrees * DegreesToRadians * StepSeconds;
				Turn = std::min(Limit, std::max(-Limit, Turn));
				B.Velocity = Aim((Now + Turn) / DegreesToRadians, C.MissileSpeed);
			}
		}
		B.Pos.X += B.Velocity.X * StepSeconds;
		B.Pos.Y += B.Velocity.Y * StepSeconds;
		B.Alive = std::fabs(B.Pos.X) < C.FieldHalfWidth + RemoveMargin && std::fabs(B.Pos.Y) < C.FieldHalfHeight + RemoveMargin;
	}
}

void Mission::StepPickups()
{
	const CombatData& C = Data->Combat;
	for (Pickup& P : Pickups)
	{
		P.Prev = P.Pos;
		P.Pos.Y -= C.PickupFallSpeed * StepSeconds;
		if (P.Pos.Y < -C.FieldHalfHeight - RemoveMargin)
		{
			P.Alive = false;
		}
		else if (Touching(P.Pos, C.PickupRadius, Ship.Pos, C.PlayerRadius))
		{
			P.Alive = false;
			Collect(Data->Pickups[static_cast<size_t>(P.Type)]);
			Emit(EEvent::Pickup, P.Pos);
		}
	}
}

void Mission::Collect(const PickupData& Item)
{
	for (const EffectName& Known : EffectNames)
	{
		if (Item.Effect == Known.Name)
		{
			if (Known.Effect == EPickupEffect::RestoreHull)
			{
				Ship.Hull = std::min(Ship.MaxHull, Ship.Hull + Item.Value);
				return;
			}
			const size_t Index = static_cast<size_t>(Known.Effect);
			Ship.EffectSeconds[Index] = Item.Seconds;
			Ship.EffectValue[Index] = Item.Value;
			return;
		}
	}
}

// ---- Damage ----

void Mission::Collide()
{
	const CombatData& C = Data->Combat;
	for (Bullet& B : Bullets)
	{
		if (!B.Alive)
		{
			continue;
		}
		if (B.Kind == EShot::Enemy)
		{
			if (Touching(B.Pos, B.Radius, Ship.Pos, C.PlayerRadius))
			{
				B.Alive = false;
				DamagePlayer(B.Damage);
			}
			continue;
		}
		// Each bullet hits one target at most.
		for (Enemy& E : Enemies)
		{
			// Enemies cannot be hit before they arrive on screen.
			if (E.Alive && E.Pos.Y < C.FieldHalfHeight + SpawnMargin * 0.5f
				&& Touching(B.Pos, B.Radius, E.Pos, Data->Enemies[static_cast<size_t>(E.Type)].Radius))
			{
				B.Alive = false;
				Emit(EEvent::Hit, B.Pos);
				DamageEnemy(E, B.Damage);
				break;
			}
		}
		if (B.Alive && Commander.Active && !Commander.Entering && Commander.Health > 0.f
			&& TouchingBoss(B.Pos, B.Radius, Commander))
		{
			B.Alive = false;
			Emit(EEvent::Hit, B.Pos);
			DamageBoss(B.Damage);
		}
	}

	for (Enemy& E : Enemies)
	{
		const EnemyData& Kind = Data->Enemies[static_cast<size_t>(E.Type)];
		if (E.Alive && Touching(E.Pos, Kind.Radius, Ship.Pos, C.PlayerRadius))
		{
			E.Alive = false; // Rammed enemies are destroyed but give no points, as in the original.
			Emit(EEvent::Explosion, E.Pos, Kind.Radius);
			DamagePlayer(Kind.ContactDamage);
		}
	}
	if (Commander.Active && TouchingBoss(Ship.Pos, C.PlayerRadius, Commander))
	{
		DamagePlayer(Commander.Data->ContactDamage);
	}
}

void Mission::DamageEnemy(Enemy& Target, float Damage)
{
	Target.Health -= Damage;
	if (Target.Health > 0.f)
	{
		return;
	}
	const EnemyData& Kind = Data->Enemies[static_cast<size_t>(Target.Type)];
	Target.Alive = false;
	Emit(EEvent::Explosion, Target.Pos, Kind.Radius);
	KillPoints += static_cast<float>(Kind.Points) * Info->PointsScale;
	Score += Kind.Points * GetMultiplier();
	++Kills;
	++ComboKills;
	Ship.SpecialCharge = std::min(1.f, Ship.SpecialCharge + Data->Combat.SpecialChargePerKill);

	if (Random() < Data->Economy.PickupDropChance)
	{
		float Total = 0.f;
		for (const PickupData& Item : Data->Pickups)
		{
			Total += Item.Weight;
		}
		float Roll = Random() * Total;
		size_t Chosen = 0;
		while (Chosen + 1 < Data->Pickups.size() && Roll >= Data->Pickups[Chosen].Weight)
		{
			Roll -= Data->Pickups[Chosen].Weight;
			++Chosen;
		}
		Pickup P;
		P.Id = NextId++;
		P.Type = static_cast<int>(Chosen);
		P.Pos = P.Prev = Target.Pos;
		Pickups.push_back(P);
	}
}

void Mission::DamageBoss(float Damage)
{
	Commander.Health = std::max(0.f, Commander.Health - Damage);
	Ship.SpecialCharge = std::min(1.f, Ship.SpecialCharge + Data->Combat.SpecialChargePerBossHit);
}

void Mission::DamagePlayer(float Damage)
{
	if (Ship.HitInvulnerable > 0.f)
	{
		return;
	}
	if (Ship.ShieldActive > 0.f || Ship.Has(EPickupEffect::Invulnerable))
	{
		Emit(EEvent::ShieldHit, Ship.Pos);
		return;
	}
	Ship.HitInvulnerable = Data->Combat.HitInvulnerableSeconds;
	Ship.SinceDamage = 0.f;
	const float Absorbed = std::min(Ship.Shield, Damage);
	Ship.Shield -= Absorbed;
	Ship.Hull = std::max(0.f, Ship.Hull - (Damage - Absorbed));
	if (Damage > Absorbed)
	{
		ComboKills = 0; // The multiplier only survives while the hull is untouched.
		Emit(EEvent::PlayerHit, Ship.Pos);
	}
	else
	{
		Emit(EEvent::ShieldHit, Ship.Pos);
	}
}

void Mission::RemoveDead()
{
	EraseDead(Enemies);
	EraseDead(Bullets);
	EraseDead(Pickups);
}

// ---- Results ----

int Mission::GetMultiplier() const
{
	return std::min(Data->Economy.ScoreMultiplierMax, 1 + ComboKills / static_cast<int>(Data->Combat.KillsPerMultiplier));
}

Payout Mission::GetPayout() const
{
	Payout Out;
	if (Stage == EStage::Defeat)
	{
		Out.KillPoints = static_cast<int>(std::lround(KillPoints * Data->Economy.PointsKeptOnFailure));
	}
	else
	{
		// Performance is half remaining hull and half enemies destroyed.
		const float HullPart = Ship.Hull / Ship.MaxHull;
		const float KillPart = Spawned > 0 ? static_cast<float>(Kills) / static_cast<float>(Spawned) : 0.f;
		const float Performance = 0.5f * (HullPart + KillPart);
		Out.KillPoints = static_cast<int>(std::lround(KillPoints));
		Out.PerformanceBonus = static_cast<int>(std::lround(KillPoints * Data->Economy.PerformanceBonusMax * Performance));
		Out.ClearBonus = static_cast<int>(std::lround(static_cast<float>(Info->FirstClearBonus) * (IsFirstClear ? 1.f : Data->Economy.ReplayBonusShare)));
	}
	Out.Total = Out.KillPoints + Out.PerformanceBonus + Out.ClearBonus;
	return Out;
}
}
