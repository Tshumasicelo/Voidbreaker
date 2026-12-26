// The player's ship, shots, pickups and damage.
#include "VBMath.h"

namespace vb
{
namespace
{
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

bool TouchingBoss(Vec2 Pos, float Radius, const Boss& B)
{
	const float Reach = B.Data->HalfLength;
	const Vec2 Nearest{ Clamp(Pos.X, B.Pos.X - Reach, B.Pos.X + Reach), B.Pos.Y };
	return Touching(Pos, Radius, Nearest, B.Data->Radius);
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
	const float Speed = Gear.Ship.Speed * Ship.Value(EPickupEffect::SpeedMultiplier, 1.f) * (Ship.Phased ? C.PhaseSpeed : 1.f);
	const float Blend = 1.f - std::exp(-C.PlayerResponse * StepSeconds);
	Ship.Velocity.X += (Move.X * Speed - Ship.Velocity.X) * Blend;
	Ship.Velocity.Y += (Move.Y * Speed - Ship.Velocity.Y) * Blend;

	// A barrel roll slips sideways through anything, but cannot be used again at once.
	Ship.RollLeft = CountDown(Ship.RollLeft);
	Ship.RollCooldown = CountDown(Ship.RollCooldown);
	if (In.Roll && !Previous.Roll && Ship.RollCooldown <= 0.f)
	{
		// With the stick at rest, roll toward the middle, where there is room.
		Ship.RollSide = std::fabs(Move.X) > 0.2f ? std::copysign(1.f, Move.X) : (Ship.Pos.X > 0.f ? -1.f : 1.f);
		Ship.RollLeft = C.RollSeconds;
		Ship.RollCooldown = C.RollCooldown;
		Emit(EEvent::Roll, Ship.Pos);
	}
	if (Ship.RollLeft > 0.f)
	{
		Ship.Velocity.X = Ship.RollSide * std::max(C.RollSpeed, Speed);
	}
	Vec2 Drag{};
	if (Commander.PullSeconds > 0.f)
	{
		const float X = Commander.Pos.X - Ship.Pos.X, Y = Commander.Pos.Y - Ship.Pos.Y, Distance = std::max(1.f, std::sqrt(X * X + Y * Y));
		Drag = { X / Distance * Commander.PullSpeed, Y / Distance * Commander.PullSpeed };
	}
	Ship.Prev = Ship.Pos;
	const float LimitX = Edge - 24.f, LimitBack = C.FieldHalfHeight - 24.f;
	Ship.Pos.X = Clamp(Ship.Pos.X + (Ship.Velocity.X + Drag.X) * StepSeconds, -LimitX, LimitX);
	Ship.Pos.Y = Clamp(Ship.Pos.Y + (Ship.Velocity.Y + Drag.Y) * StepSeconds, -LimitBack, C.PlayerForwardLimit);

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
		// Missiles grow with the ship's guns, so they stay useful in later missions.
		const float Damage = C.MissileDamage * Gear.Ship.Damage / Data->Ships[0].Damage;
		AddBullet(EShot::Missile, { Ship.Pos.X, Ship.Pos.Y + 20.f }, { 0.f, C.MissileSpeed }, Damage, C.BulletRadius * 1.6f);
		Emit(EEvent::MissileShot, Ship.Pos);
	}
	if (In.Shield && !Previous.Shield && Ship.ShieldCooldown <= 0.f)
	{
		Ship.ShieldActive = C.ShieldAbilitySeconds;
		Ship.ShieldCooldown = C.ShieldAbilityCooldown;
		Emit(EEvent::ShieldUp, Ship.Pos);
	}
	if (In.Special && !Previous.Special && Ship.SpecialCharge >= 1.f)
	{
		UseSpecial();
	}
	StepSpecial();
}

void Mission::FireLaser()
{
	const CombatData& C = Data->Combat;
	const float Boost = Ship.Value(EPickupEffect::DamageMultiplier, 1.f) * (Ship.Cloaked ? C.CloakDamage : 1.f);
	const float Damage = Gear.Ship.Damage * Gear.Weapon.DamagePerShot * Boost;
	const int Extra = Gear.Weapon.Shots - 1 + static_cast<int>(Ship.Value(EPickupEffect::ExtraShots, 0.f));
	const Vec2 Muzzle{ Ship.Pos.X, Ship.Pos.Y + 22.f };
	for (int i = 0; i <= Extra; ++i)
	{
		const float Angle = (static_cast<float>(i) - static_cast<float>(Extra) * 0.5f) * C.SpreadDegrees;
		if (Bullet* Shot = AddBullet(EShot::Laser, Muzzle, Aim(Angle, C.BulletSpeed), Damage, C.BulletRadius))
		{
			Shot->Pierces = Gear.Weapon.Pierces;
			Shot->Chains = Gear.Weapon.Chains;
		}
	}
	Emit(EEvent::PlayerShot, Muzzle);
}

// ---- Specials: one for each ship ----

void Mission::UseSpecial()
{
	const CombatData& C = Data->Combat;
	const std::string& Kind = Gear.Ship.Special;
	Ship.SpecialCharge = 0.f;
	Emit(EEvent::SpecialUsed, Ship.Pos);
	if (Kind == "Cloak")
	{
		// Enemies lose their aim, and shots hit twice as hard.
		Ship.Cloaked = true;
		Ship.SpecialSeconds = C.CloakSeconds;
	}
	else if (Kind == "SiegeBeam")
	{
		Ship.Sieging = true;
		Ship.SpecialSeconds = C.SiegeSeconds;
	}
	else if (Kind == "PhaseShift")
	{
		// Fast, and nothing can touch it.
		Ship.Phased = true;
		Ship.SpecialSeconds = C.PhaseSeconds;
	}
	else if (Kind == "VoidStorm")
	{
		// Wipes away every enemy shot and hurts everything in view.
		for (Bullet& B : Bullets)
		{
			B.Alive = B.Alive && B.Kind != EShot::Enemy;
		}
		for (Enemy& E : Enemies)
		{
			if (E.Alive && E.Pos.Y < C.FieldHalfHeight + SpawnMargin)
			{
				DamageEnemy(E, Gear.Ship.Damage * C.StormDamage);
			}
		}
		for (Thing& T : Things)
		{
			T.Alive = T.Alive && !T.IsSolid();
		}
		if (Commander.Active && !Commander.Entering)
		{
			DamageBoss(Gear.Ship.Damage * C.StormBossDamage, Ship.Pos.X);
		}
	}
	else
	{
		Ship.BarrageLeft = static_cast<int>(C.BarrageVolleys);
		Ship.BarrageTimer = 0.f;
	}
}

void Mission::StepSpecial()
{
	const CombatData& C = Data->Combat;
	Ship.SpecialSeconds = CountDown(Ship.SpecialSeconds);
	if (Ship.SpecialSeconds <= 0.f)
	{
		Ship.Cloaked = Ship.Phased = Ship.Sieging = false;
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
	if (Ship.Sieging)
	{
		// A wide beam from the nose to the far edge that passes through everything.
		const float Damage = Gear.Ship.Damage * Gear.Ship.FireRate * C.SiegeDamage * StepSeconds;
		for (Enemy& E : Enemies)
		{
			const float Reach = C.SiegeHalfWidth + Data->Enemies[static_cast<size_t>(E.Type)].Radius;
			if (E.Alive && E.Pos.Y > Ship.Pos.Y && E.Pos.Y < C.FieldHalfHeight + SpawnMargin && std::fabs(E.Pos.X - Ship.Pos.X) < Reach)
			{
				DamageEnemy(E, Damage);
			}
		}
		for (Thing& T : Things)
		{
			if (T.IsSolid() && T.Pos.Y > Ship.Pos.Y && std::fabs(T.Pos.X - Ship.Pos.X) < C.SiegeHalfWidth + T.Radius)
			{
				T.Health -= Damage;
			}
		}
		if (Commander.Active && !Commander.Entering
			&& std::fabs(Commander.Pos.X - Ship.Pos.X) < C.SiegeHalfWidth + Commander.Data->HalfLength + Commander.Data->Radius)
		{
			DamageBoss(Damage, Ship.Pos.X);
		}
	}
}

// ---- Shots and pickups ----

Bullet* Mission::AddBullet(EShot Kind, Vec2 Pos, Vec2 Velocity, float Damage, float Radius)
{
	if (static_cast<float>(Bullets.size()) >= Data->Combat.MaxBullets)
	{
		return nullptr;
	}
	Bullet B;
	B.Id = NextId++;
	B.Kind = Kind;
	B.Pos = B.Prev = Pos;
	B.Velocity = Velocity;
	B.Damage = Damage;
	B.Radius = Radius;
	Bullets.push_back(B);
	return &Bullets.back();
}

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
				B.Velocity = Steer(B.Pos, B.Velocity, Target, C.MissileTurnDegrees * StepSeconds);
			}
		}
		else if (B.Homing > 0.f)
		{
			B.Homing = CountDown(B.Homing);
			if (!Ship.Cloaked)
			{
				B.Velocity = Steer(B.Pos, B.Velocity, Ship.Pos, C.OrbTurnDegrees * StepSeconds);
			}
		}
		for (const Thing& T : Things)
		{
			// Gravity bends shots from both sides.
			if (T.Kind == EThing::Well && T.Active())
			{
				const float X = T.Pos.X - B.Pos.X, Y = T.Pos.Y - B.Pos.Y, Distance2 = X * X + Y * Y;
				if (Distance2 < 200.f * 200.f && Distance2 > 100.f)
				{
					B.Velocity = Steer(B.Pos, B.Velocity, T.Pos, 95.f * StepSeconds);
				}
			}
		}
		B.Pos.X += B.Velocity.X * StepSeconds;
		B.Pos.Y += B.Velocity.Y * StepSeconds;
		B.Alive = B.Alive && std::fabs(B.Pos.X) < C.FieldHalfWidth + RemoveMargin && std::fabs(B.Pos.Y) < C.FieldHalfHeight + RemoveMargin;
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
	for (size_t Index = 0; Index < Bullets.size(); ++Index)
	{
		Bullet& B = Bullets[Index];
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
		// A shot hits one target, unless it pierces.
		for (Enemy& E : Enemies)
		{
			// Enemies cannot be hit before they arrive on screen.
			if (!E.Alive || E.Id == B.LastHit || E.Pos.Y >= C.FieldHalfHeight + SpawnMargin * 0.5f
				|| !Touching(B.Pos, B.Radius, E.Pos, Data->Enemies[static_cast<size_t>(E.Type)].Radius))
			{
				continue;
			}
			B.LastHit = E.Id;
			B.Alive = B.Pierces;
			// Shields stop shots from the front. Missiles curve around them.
			const bool Blocked = E.Shielded && B.Kind != EShot::Missile;
			Emit(Blocked ? EEvent::ShieldHit : EEvent::Hit, B.Pos);
			DamageEnemy(E, B.Damage * (Blocked ? C.ShieldedDamage : 1.f));
			if (B.Chains > 0)
			{
				Chain(B, E.Pos);
			}
			break;
		}
		for (Thing& T : Things)
		{
			if (B.Alive && T.Alive && T.IsSolid() && Touching(B.Pos, B.Radius, T.Pos, T.Radius))
			{
				B.Alive = false;
				T.Health -= B.Damage;
				Emit(EEvent::Hit, B.Pos);
				if (T.Kind == EThing::Pod && T.Health > 0.f && !T.Fired)
				{
					// Alien growths answer the first shot that hurts them.
					T.Fired = true;
					for (int i = 0; i < T.Shots; ++i)
					{
						const float Offset = (static_cast<float>(i) - static_cast<float>(T.Shots - 1) * 0.5f) * 14.f;
						AddBullet(EShot::Enemy, T.Pos, Aim(AimDown(T.Pos, Ship.Pos, AimLimit(70.f)) + Offset, T.ShotSpeed), T.Damage, C.EnemyBulletRadius * 1.2f);
					}
					Emit(EEvent::EnemyShot, T.Pos);
				}
				break;
			}
		}
		Bullet& Same = Bullets[Index]; // A pod's shots may have moved the list.
		if (Same.Alive && Commander.Active && !Commander.Entering && Commander.Health > 0.f)
		{
			if (TouchingBoss(Same.Pos, Same.Radius, Commander))
			{
				Same.Alive = false;
				Emit(Commander.Armoured() ? EEvent::ShieldHit : EEvent::Hit, Same.Pos);
				DamageBoss(Same.Damage, Same.Pos.X);
			}
			for (const float Decoy : Commander.Decoys)
			{
				// False copies soak up shots.
				if (Same.Alive && Touching(Same.Pos, Same.Radius, { Commander.Pos.X + Decoy, Commander.Pos.Y }, Commander.Data->Radius))
				{
					Same.Alive = false;
					Emit(EEvent::ShieldHit, Same.Pos);
				}
			}
		}
	}

	for (Enemy& E : Enemies)
	{
		const EnemyData& Kind = Data->Enemies[static_cast<size_t>(E.Type)];
		if (E.Alive && Touching(E.Pos, Kind.Radius, Ship.Pos, C.PlayerRadius) && !Ship.Untouchable())
		{
			E.Alive = false; // Rammed enemies are destroyed but give no points, as in the original.
			Emit(EEvent::Explosion, E.Pos, Kind.Radius);
			DamagePlayer(Kind.ContactDamage);
		}
	}
	for (Thing& T : Things)
	{
		if (T.IsSolid() && T.Alive)
		{
			if (T.Health <= 0.f)
			{
				T.Alive = false;
				Emit(EEvent::Explosion, T.Pos, T.Radius);
			}
			else if (Touching(T.Pos, T.Radius, Ship.Pos, C.PlayerRadius) && !Ship.Untouchable())
			{
				T.Alive = false;
				Emit(EEvent::Explosion, T.Pos, T.Radius);
				DamagePlayer(T.Damage);
			}
		}
		else if (T.IsLane() && T.Active() && std::fabs(T.Pos.X - Ship.Pos.X) < T.Radius + C.PlayerRadius * 0.6f)
		{
			DamagePlayer(T.Damage);
		}
	}
	if (Commander.Active && TouchingBoss(Ship.Pos, C.PlayerRadius, Commander))
	{
		DamagePlayer(Commander.Data->ContactDamage);
	}
}

void Mission::Chain(const Bullet& From, Vec2 Pos)
{
	const float Range = Data->Combat.ChainRange, Damage = From.Damage * Data->Combat.ChainDamage;
	int Left = From.Chains;
	for (Enemy& E : Enemies)
	{
		if (Left > 0 && E.Alive && E.Id != From.LastHit && Touching(E.Pos, 0.f, Pos, Range))
		{
			--Left;
			Emit(EEvent::Hit, E.Pos);
			DamageEnemy(E, Damage);
		}
	}
}

void Mission::DamageEnemy(Enemy& Target, float Damage)
{
	if (!Target.Alive)
	{
		return;
	}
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

void Mission::DamageBoss(float Damage, float X)
{
	Ship.SpecialCharge = std::min(1.f, Ship.SpecialCharge + Data->Combat.SpecialChargePerBossHit * (Ship.Sieging ? 0.f : 1.f));
	if (Commander.Armoured())
	{
		// Armour takes the hit nearest to where the shot landed.
		size_t Nearest = 0;
		for (size_t i = 1; i < Commander.Parts.size(); ++i)
		{
			if (std::fabs(Commander.Pos.X + Commander.Parts[i].X - X) < std::fabs(Commander.Pos.X + Commander.Parts[Nearest].X - X))
			{
				Nearest = i;
			}
		}
		BossPart& Part = Commander.Parts[Nearest];
		Part.Health -= Damage;
		if (Part.Health <= 0.f)
		{
			Emit(EEvent::PartDestroyed, { Commander.Pos.X + Part.X, Commander.Pos.Y }, 40.f);
			Commander.Parts.erase(Commander.Parts.begin() + static_cast<std::ptrdiff_t>(Nearest));
		}
		return;
	}
	const float Exposed = Commander.Data->Stages[static_cast<size_t>(Commander.Phase)].Exposed;
	Commander.Health = std::max(0.f, Commander.Health - Damage * Exposed * Commander.ExposedDamage);
}

void Mission::DamagePlayer(float Damage)
{
	if (Ship.HitInvulnerable > 0.f || Ship.Untouchable() || Commander.Dying)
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
	EraseDead(Things);
}
}
