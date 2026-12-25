// Enemies, bosses and the hazards of each region.
#include "VBMath.h"

namespace vb
{
// ---- Enemies ----

void Mission::Shoot(const Enemy& E, const EnemyData& Kind, float Limit)
{
	const Vec2 Muzzle{ E.Pos.X, E.Pos.Y - Kind.Radius };
	AddBullet(EShot::Enemy, Muzzle, Aim(AimDown(Muzzle, Ship.Pos, AimLimit(Limit)), Kind.BulletSpeed), Kind.ShotDamage, Data->Combat.EnemyBulletRadius);
	Emit(EEvent::EnemyShot, Muzzle);
}

void Mission::StepEnemies()
{
	const CombatData& C = Data->Combat;
	// Shots can be added while this runs, but enemies cannot.
	for (Enemy& E : Enemies)
	{
		const EnemyData& Kind = Data->Enemies[static_cast<size_t>(E.Type)];
		E.Age += StepSeconds;
		E.Prev = E.Pos;

		if (E.Meal)
		{
			// Fly straight into the boss.
			const float X = Commander.Pos.X - E.Pos.X, Y = Commander.Pos.Y - E.Pos.Y, Distance = std::sqrt(X * X + Y * Y);
			E.Pos.X += X / std::max(1.f, Distance) * 75.f * StepSeconds;
			E.Pos.Y += Y / std::max(1.f, Distance) * 75.f * StepSeconds;
			if (Distance < Commander.Data->Radius && Commander.Active)
			{
				E.Alive = false;
				Commander.Health = std::min(Commander.MaxHealth, Commander.Health + Commander.MaxHealth * E.StepTimer);
				Emit(EEvent::Heal, E.Pos, Commander.Data->Radius);
			}
			continue;
		}
		if (Kind.Name == "Interceptor")
		{
			StepInterceptor(E, Kind);
			continue;
		}
		if (Kind.Name == "CyberTrooper" || Kind.Name == "Sentinel" || Kind.Name == "Praetorian")
		{
			StepTrooper(E, Kind);
			continue;
		}

		E.Pos.Y -= Kind.Speed * StepSeconds;
		if (Kind.Name == "Fighter")
		{
			E.Pos.X = E.BaseX + std::sin(E.Age * 1.8f) * 55.f;
		}
		else if (Kind.Name == "Drone")
		{
			// The whole swarm weaves together and leans toward the player.
			E.BaseX += Clamp(Ship.Pos.X - E.BaseX, -45.f, 45.f) * StepSeconds * (Ship.Cloaked ? 0.f : 1.f);
			E.Pos.X = E.BaseX + std::sin(E.Age * 2.6f) * 48.f;
		}
		E.Pos.X = Clamp(E.Pos.X, -Edge, Edge);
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
			Shoot(E, Kind, Kind.AimDegrees);
		}
	}
}

// Stops at the far side, marks where it will ram, then does.
void Mission::StepInterceptor(Enemy& E, const EnemyData& Kind)
{
	const CombatData& C = Data->Combat;
	enum { Arrive, Mark, Ram };
	const float HoldY = C.FieldHalfHeight * 0.68f - static_cast<float>(E.Id % 3) * 34.f;
	E.StepTimer = CountDown(E.StepTimer);
	switch (E.Step)
	{
	case Arrive:
		E.Pos.Y -= Kind.Speed * StepSeconds;
		if (E.Pos.Y <= HoldY)
		{
			E.Step = Mark;
			// They go one after another, so there is always a way out.
			E.StepTimer = 1.f + static_cast<float>(E.Id % 5) * 0.55f;
		}
		break;
	case Mark:
	{
		// Follow the player until the last moment, then commit.
		if (E.StepTimer > 0.55f && !Ship.Cloaked)
		{
			E.Spot = Ship.Pos;
		}
		if (E.StepTimer <= 0.f)
		{
			const float X = E.Spot.X - E.Pos.X, Y = E.Spot.Y - E.Pos.Y, Distance = std::max(1.f, std::sqrt(X * X + Y * Y));
			E.Velocity = { X / Distance * Kind.Speed * 2.1f, Y / Distance * Kind.Speed * 2.1f };
			E.Step = Ram;
			Emit(EEvent::Dash, E.Pos);
		}
		break;
	}
	default:
		E.Pos.X += E.Velocity.X * StepSeconds;
		E.Pos.Y += E.Velocity.Y * StepSeconds;
		E.Alive = E.Pos.Y > -C.FieldHalfHeight - RemoveMargin && std::fabs(E.Pos.X) < C.FieldHalfWidth + RemoveMargin * 2.f;
		break;
	}
}

// Troopers, sentinels and praetorians fly to a place, fight from there, and leave after a while.
void Mission::StepTrooper(Enemy& E, const EnemyData& Kind)
{
	const CombatData& C = Data->Combat;
	const bool Sentinel = Kind.Name == "Sentinel", Praetorian = Kind.Name == "Praetorian";
	enum { Arrive, Hold, Leave };
	if (E.Step == Arrive)
	{
		if (E.Spot.Y == 0.f)
		{
			// Spread over three rows, away from the edges.
			E.Spot = { Clamp(E.BaseX, -C.FieldHalfWidth * 0.8f, C.FieldHalfWidth * 0.8f), C.FieldHalfHeight * (0.42f + 0.17f * static_cast<float>(E.Id % 3)) };
			E.Shielded = Sentinel;
			E.FireTimer = 0.6f + Random() * Kind.ShotInterval;
		}
		E.Pos.Y -= Kind.Speed * 1.4f * StepSeconds;
		if (E.Pos.Y <= E.Spot.Y)
		{
			E.Step = Hold;
			E.StepTimer = Sentinel ? 15.f : 11.f;
		}
		return;
	}
	if (E.Step == Leave)
	{
		E.Shielded = false;
		E.Pos.Y -= Kind.Speed * 2.f * StepSeconds;
		E.Alive = E.Pos.Y > -C.FieldHalfHeight - RemoveMargin;
		return;
	}

	E.StepTimer -= StepSeconds;
	if (E.StepTimer <= 0.f)
	{
		E.Step = Leave;
	}

	// Drift around the spot. Praetorians also jump aside when a laser is coming.
	const float Reach = Praetorian ? 90.f : 60.f;
	const float Want = Clamp(E.Spot.X + std::sin(E.Age * 0.9f + static_cast<float>(E.Id)) * Reach, -Edge + 30.f, Edge - 30.f);
	float SpeedX = Clamp((Want - E.Pos.X) * 2.f, -Kind.Speed, Kind.Speed);
	if (Praetorian)
	{
		E.Velocity.Y = CountDown(E.Velocity.Y); // Time until it can dodge again.
		if (E.Velocity.Y <= 0.f)
		{
			for (const Bullet& B : Bullets)
			{
				if (B.Kind == EShot::Laser && B.Pos.Y < E.Pos.Y && E.Pos.Y - B.Pos.Y < 150.f && std::fabs(B.Pos.X - E.Pos.X) < 24.f)
				{
					E.Velocity = { (B.Pos.X > E.Pos.X ? -1.f : 1.f) * 330.f, 1.7f };
					Emit(EEvent::Dash, E.Pos);
					break;
				}
			}
		}
		if (E.Velocity.Y > 1.45f)
		{
			SpeedX = E.Velocity.X;
			E.Spot.X = Clamp(E.Spot.X + SpeedX * StepSeconds, -Edge + 60.f, Edge - 60.f);
		}
	}
	E.Pos.X = Clamp(E.Pos.X + SpeedX * StepSeconds, -Edge + 10.f, Edge - 10.f);

	E.FireTimer -= StepSeconds;
	if (Sentinel)
	{
		// The shield drops just before it fires and comes back a little after.
		const float Since = Kind.ShotInterval - E.FireTimer;
		E.Shielded = E.FireTimer > 0.45f && Since > 0.95f;
	}
	if (E.FireTimer <= 0.f)
	{
		if (E.BurstLeft == 0)
		{
			E.BurstLeft = Praetorian ? 3 : (Sentinel ? 1 : 2);
		}
		if (Sentinel)
		{
			for (const float Offset : { -16.f, 0.f, 16.f })
			{
				const Vec2 Muzzle{ E.Pos.X, E.Pos.Y - Kind.Radius };
				AddBullet(EShot::Enemy, Muzzle, Aim(AimDown(Muzzle, Ship.Pos, AimLimit(Kind.AimDegrees)) + Offset, Kind.BulletSpeed), Kind.ShotDamage, C.EnemyBulletRadius);
			}
			Emit(EEvent::EnemyShot, E.Pos);
		}
		else
		{
			Shoot(E, Kind, Kind.AimDegrees);
		}
		--E.BurstLeft;
		E.FireTimer = E.BurstLeft > 0 ? 0.16f : Kind.ShotInterval * (0.85f + 0.3f * Random());
	}
}

// ---- Bosses ----

void Mission::BeginBoss(const BossData* Which)
{
	Commander = Boss();
	Commander.Data = Which;
	Commander.MaxHealth = Commander.Health = Which->Health;
	Commander.Active = true;
	Commander.Decoys = Which->Decoys;
	for (const PartData& Part : Which->Parts)
	{
		Commander.Parts.push_back({ Part.X, Part.Health, Part.Health });
	}
	// It took its place while it was talking, so the fight starts almost at once.
	Commander.Pos = Commander.Prev = { 0.f, Data->Combat.FieldHalfHeight - Which->Radius - 4.f };
}

void Mission::EndBoss()
{
	const BossData& Kind = *Commander.Data;
	Emit(EEvent::BossDestroyed, Commander.Pos, Kind.Radius + Kind.HalfLength);
	KillPoints += static_cast<float>(Kind.Points) * Info->PointsScale;
	Score += Kind.Points * GetMultiplier();
	for (const Enemy& E : Enemies)
	{
		Emit(EEvent::Explosion, E.Pos, Data->Enemies[static_cast<size_t>(E.Type)].Radius);
	}
	Enemies.clear();
	Things.clear();
	for (Bullet& B : Bullets)
	{
		B.Alive = B.Kind != EShot::Enemy;
	}
	EraseDead(Bullets);
	EdgeTarget = Data->Combat.FieldHalfWidth;
	Commander.Active = false;
	Commander.Dying = true;
	Commander.PullSeconds = 0.f;
	DyingTimer = Data->Combat.DyingSeconds;
}

void Mission::StepBoss()
{
	Boss& B = Commander;
	B.Prev = B.Pos;
	if (!B.Active)
	{
		return;
	}
	const float HoldY = Data->Combat.FieldHalfHeight - B.Data->Radius - 30.f;
	if (B.Entering)
	{
		B.Pos.Y = std::max(HoldY, B.Pos.Y - 130.f * StepSeconds);
		B.Entering = B.Pos.Y > HoldY;
		if (!B.Entering)
		{
			B.Phase = -1; // Starts the first stage below.
		}
		else
		{
			return;
		}
	}

	// Phases split the health bar evenly. Healing never brings an earlier phase back.
	const float Lost = 1.f - B.Health / B.MaxHealth;
	const int Phase = std::min(B.Data->Phases - 1, static_cast<int>(Lost * static_cast<float>(B.Data->Phases)));
	if (Phase > B.Phase)
	{
		const bool First = B.Phase < 0;
		B.Phase = Phase;
		B.Turn = 0;
		B.BurstClock = 0.f;
		B.Dive = Boss::EDive::None;
		B.Timers.clear();
		for (const AttackData& Item : B.Data->Stages[static_cast<size_t>(Phase)].Attacks)
		{
			// A short breather before each new pattern.
			B.Timers.push_back(Item.First + (First ? 0.f : 0.9f));
		}
		if (!First)
		{
			Emit(EEvent::BossPhase, B.Pos, B.Data->Radius);
			const std::vector<DialogueLine> Words = Data->Scene(Info->Number, "BossPhase");
			if (Stage == EStage::BossFight && static_cast<size_t>(Phase - 1) < Words.size())
			{
				Say(Words[static_cast<size_t>(Phase - 1)]);
			}
		}
	}

	B.Clock += StepSeconds;
	B.PullSeconds = CountDown(B.PullSeconds);
	B.ExposedSeconds = CountDown(B.ExposedSeconds);
	if (B.ExposedSeconds <= 0.f)
	{
		B.ExposedDamage = 1.f;
	}
	const StageData& Now = B.Data->Stages[static_cast<size_t>(B.Phase)];
	if (StepDive())
	{
		return;
	}
	MoveBoss(Now);
	StepAttacks(Now);
}

void Mission::MoveBoss(const StageData& Now)
{
	Boss& B = Commander;
	const float HoldY = Data->Combat.FieldHalfHeight - B.Data->Radius - 30.f;
	const float Limit = std::max(0.f, Edge - B.Data->HalfLength - B.Data->Radius - 100.f);
	switch (Now.Move)
	{
	case EMove::Strafe:
		B.Pos.X += B.Direction * Now.Speed * StepSeconds;
		if (std::fabs(B.Pos.X) >= Limit)
		{
			B.Pos.X = Clamp(B.Pos.X, -Limit, Limit);
			B.Direction = B.Pos.X > 0.f ? -1.f : 1.f;
		}
		break;
	case EMove::Hold:
		B.Pos.X += Clamp(-B.Pos.X, -Now.Speed, Now.Speed) * StepSeconds * 0.5f;
		B.Pos.Y = HoldY + std::sin(B.Clock * 0.8f) * 12.f;
		break;
	case EMove::Swoop:
	{
		// A wide figure of eight. Speed is how fast it goes round.
		const Vec2 Want{ std::sin(B.Clock * Now.Speed) * std::max(120.f, Limit), HoldY - 45.f + std::sin(B.Clock * Now.Speed * 2.f) * 45.f };
		B.Pos.X += (Want.X - B.Pos.X) * 3.f * StepSeconds;
		B.Pos.Y += (Want.Y - B.Pos.Y) * 3.f * StepSeconds;
		break;
	}
	case EMove::Mirror:
		// Does what the player does, on the other side of the field.
		B.Pos.X += Clamp((-Ship.Pos.X * 0.8f - B.Pos.X) * 3.f, -Now.Speed, Now.Speed) * StepSeconds;
		B.Pos.Y += ((HoldY - 60.f - (Ship.Pos.Y + 216.f) * 0.5f) - B.Pos.Y) * 2.f * StepSeconds;
		break;
	}
}

// Dives down the field at a marked place, then returns. True while it lasts.
bool Mission::StepDive()
{
	Boss& B = Commander;
	const float HoldY = Data->Combat.FieldHalfHeight - B.Data->Radius - 30.f, LowY = -Data->Combat.FieldHalfHeight * 0.72f;
	switch (B.Dive)
	{
	case Boss::EDive::None:
		return false;
	case Boss::EDive::Warning:
		B.Pos.X += Clamp((B.DiveX - B.Pos.X) * 5.f, -500.f, 500.f) * StepSeconds;
		B.DiveTimer = CountDown(B.DiveTimer);
		if (B.DiveTimer <= 0.f)
		{
			B.Dive = Boss::EDive::Down;
			Emit(EEvent::Dash, B.Pos);
		}
		break;
	case Boss::EDive::Down:
		B.Pos.Y -= 720.f * StepSeconds;
		if (B.Pos.Y <= LowY)
		{
			B.Dive = Boss::EDive::Up;
			Emit(EEvent::Slam, B.Pos, B.Data->Radius);
		}
		break;
	case Boss::EDive::Up:
		B.Pos.Y += 330.f * StepSeconds;
		if (B.Pos.Y >= HoldY)
		{
			B.Pos.Y = HoldY;
			B.Dive = Boss::EDive::None;
		}
		break;
	}
	return true;
}

void Mission::StepAttacks(const StageData& Now)
{
	Boss& B = Commander;
	constexpr float Notice = 0.25f; // A flash this long before each volley.
	if (Now.Sequence)
	{
		float& Timer = B.Timers[B.Turn];
		Timer -= StepSeconds;
		if (Timer <= 0.f)
		{
			const AttackData& Item = Now.Attacks[B.Turn];
			B.Turn = (B.Turn + 1) % Now.Attacks.size();
			B.Timers[B.Turn] = Item.Every;
			Attack(Item);
		}
		return;
	}
	B.BurstClock += StepSeconds;
	for (size_t i = 0; i < Now.Attacks.size() && i < B.Timers.size(); ++i)
	{
		const AttackData& Item = Now.Attacks[i];
		if (Item.Burst > 0.f && std::fmod(B.BurstClock, Item.Burst + Item.Rest) > Item.Burst)
		{
			continue;
		}
		const float Before = B.Timers[i];
		B.Timers[i] -= StepSeconds;
		if (Before > Notice && B.Timers[i] <= Notice && Item.Every > 1.f)
		{
			Emit(EEvent::BossWarning, { B.Pos.X, B.Pos.Y - B.Data->Radius }, 20.f);
		}
		if (B.Timers[i] <= 0.f)
		{
			B.Timers[i] += Item.Every;
			Attack(Item);
			if (B.Dive != Boss::EDive::None)
			{
				return;
			}
		}
	}
}

void Mission::Attack(const AttackData& Item)
{
	Boss& B = Commander;
	const CombatData& C = Data->Combat;
	const float Size = C.EnemyBulletRadius * 1.4f;
	const int Count = Item.Count;
	const Vec2 Front{ B.Pos.X, B.Pos.Y - B.Data->Radius * 0.7f };
	const auto Lead = [&](Vec2 From, float Share)
	{
		const float Arrival = std::max(0.f, From.Y - Ship.Pos.Y) / std::max(1.f, Item.Speed);
		return Vec2{ Ship.Pos.X + Ship.Velocity.X * Arrival * Share, Ship.Pos.Y };
	};
	const auto Fire = [&](Vec2 From, float Angle)
	{
		return AddBullet(EShot::Enemy, From, Aim(Angle, Item.Speed), Item.Damage, Size);
	};

	switch (Item.Kind)
	{
	case EAttack::Guns:
		for (int i = 0; i < Count; ++i)
		{
			const float Slot = static_cast<float>(i) - static_cast<float>(Count - 1) * 0.5f;
			const Vec2 Muzzle{ B.Pos.X + Slot * 2.f * B.Data->HalfLength / static_cast<float>(Count), Front.Y };
			// The guns share the work: the first aims at the player and the last aims furthest ahead.
			const Vec2 Target = Lead(Muzzle, Item.Lead * static_cast<float>(i) / static_cast<float>(std::max(1, Count - 1)));
			Fire(Muzzle, AimDown(Muzzle, Target, AimLimit(Item.Aim)));
		}
		Emit(EEvent::EnemyShot, B.Pos);
		break;

	case EAttack::Fan:
	{
		const float Centre = AimDown(Front, Lead(Front, Item.Lead), AimLimit(Item.Aim));
		for (int i = 0; i < Count; ++i)
		{
			Fire(Front, Centre + (Count > 1 ? (static_cast<float>(i) / static_cast<float>(Count - 1) - 0.5f) * Item.Arc : 0.f));
		}
		Emit(EEvent::EnemyShot, B.Pos);
		break;
	}

	case EAttack::Ring:
	case EAttack::Spiral:
		B.SpinAngle = std::fmod(B.SpinAngle + (Item.Kind == EAttack::Spiral ? Item.Arc : 360.f / static_cast<float>(Count) * 0.5f), 360.f);
		for (int i = 0; i < Count; ++i)
		{
			Fire(B.Pos, B.SpinAngle + 360.f * static_cast<float>(i) / static_cast<float>(Count));
		}
		Emit(EEvent::EnemyShot, B.Pos);
		break;

	case EAttack::Wall:
	{
		// The gap is always close enough to reach.
		const float Reach = Edge - Item.Width * 0.5f - 20.f;
		const float Gap = Clamp(Ship.Pos.X + (Random() - 0.5f) * 520.f, -Reach, Reach);
		for (float X = -Edge + 12.f; X < Edge; X += 42.f)
		{
			if (std::fabs(X - Gap) > Item.Width * 0.5f)
			{
				Fire({ X, C.FieldHalfHeight * 0.55f }, 180.f);
			}
		}
		Emit(EEvent::EnemyShot, B.Pos);
		break;
	}

	case EAttack::Beam:
		for (int i = 0; i < Count; ++i)
		{
			// The first one is where the player is. The others split the rest of the field.
			const float Spacing = 2.f * Edge / static_cast<float>(Count);
			float X = Ship.Pos.X + static_cast<float>(i) * Spacing;
			X = X > Edge ? X - 2.f * Edge : X;
			AddLane(Item.AltStyle ? EThing::Crusher : EThing::Beam, X, Item.Width, Item.Warn, Item.Seconds, Item.Damage);
		}
		if (Item.Exposed > 1.f)
		{
			B.ExposedSeconds = Item.Warn + Item.Seconds;
			B.ExposedDamage = Item.Exposed;
		}
		break;

	case EAttack::Summon:
	case EAttack::Feed:
	{
		const int Type = Data->FindEnemy(Item.Enemy);
		for (int i = 0; i < Count; ++i)
		{
			const float Side = i % 2 ? 1.f : -1.f, Depth = static_cast<float>(i / 2);
			if (Item.Kind == EAttack::Summon)
			{
				SpawnEnemy(Type, { Side * (Edge * 0.55f - Depth * 110.f), C.FieldHalfHeight + SpawnMargin + Depth * 50.f });
				continue;
			}
			// Meals come in from the sides, low enough to be shot.
			SpawnEnemy(Type, { Side * (Edge + 20.f), 10.f + Depth * 70.f });
			Enemies.back().Meal = true;
			Enemies.back().StepTimer = Item.Heal;
		}
		break;
	}

	case EAttack::Orbs:
		for (int i = 0; i < Count; ++i)
		{
			const float Angle = 180.f + (static_cast<float>(i) - static_cast<float>(Count - 1) * 0.5f) * 38.f;
			if (Bullet* Orb = Fire(Front, Angle))
			{
				Orb->Homing = C.OrbSeconds;
				Orb->Radius *= 1.3f;
			}
		}
		Emit(EEvent::EnemyShot, B.Pos);
		break;

	case EAttack::Charge:
	{
		const float Limit = Edge - B.Data->HalfLength - 40.f;
		B.Dive = Boss::EDive::Warning;
		B.DiveTimer = Item.Warn;
		B.DiveX = Clamp(Ship.Pos.X, -Limit, Limit);
		Emit(EEvent::BeamWarning, { B.DiveX, 0.f }, B.Data->HalfLength + B.Data->Radius);
		break;
	}

	case EAttack::Blink:
	{
		Emit(EEvent::Blink, B.Pos, B.Data->Radius);
		Thing Echo;
		Echo.Id = NextId++;
		Echo.Kind = EThing::Echo;
		Echo.Pos = Echo.Prev = B.Pos;
		Echo.Radius = B.Data->Radius;
		Echo.Warn = 0.7f;
		Echo.Seconds = 0.1f;
		Echo.Damage = Item.Damage;
		Echo.ShotSpeed = Item.Speed;
		Echo.Shots = Count;
		Things.push_back(Echo);
		const float Limit = std::max(60.f, Edge - B.Data->HalfLength - B.Data->Radius - 90.f);
		// Land on the other side as often as not.
		B.Pos.X = Clamp((B.Pos.X > 0.f ? -1.f : 1.f) * (0.2f + 0.8f * Random()) * Limit, -Limit, Limit);
		B.Prev = B.Pos;
		Emit(EEvent::Blink, B.Pos, B.Data->Radius);
		break;
	}

	case EAttack::Rocks:
		for (int i = 0; i < Count; ++i)
		{
			const float Offset = (static_cast<float>(i) - static_cast<float>(Count - 1) * 0.5f) * 26.f;
			AddRock(Item.AltStyle ? EThing::Wreck : EThing::Rock, Front, Aim(AimDown(Front, Ship.Pos, AimLimit(55.f)) + Offset, Item.Speed), 24.f, Item.Damage);
		}
		Emit(EEvent::EnemyShot, B.Pos);
		break;

	case EAttack::Well:
		for (int i = 0; i < Count; ++i)
		{
			Thing Pit;
			Pit.Id = NextId++;
			Pit.Kind = EThing::Well;
			Pit.Pos = Pit.Prev = { (static_cast<float>(i) - static_cast<float>(Count - 1) * 0.5f) * 460.f + (Random() - 0.5f) * 140.f, 20.f + Random() * 70.f };
			Pit.Radius = 34.f;
			Pit.Warn = 0.9f;
			Pit.Seconds = Item.Seconds;
			Things.push_back(Pit);
		}
		break;

	case EAttack::Shrink:
		EdgeTarget = Item.Width;
		EdgeTimer = Item.Seconds;
		Emit(EEvent::Slam, B.Pos, 0.f);
		break;

	case EAttack::Pull:
		B.PullSeconds = Item.Seconds;
		B.PullSpeed = Item.Speed;
		Emit(EEvent::BossWarning, Front, 30.f);
		break;

	case EAttack::Copy:
		if (Ship.FireCooldown > 0.f) // The player has just fired.
		{
			Fire(Front, AimDown(Front, Lead(Front, Item.Lead), AimLimit(Item.Aim)));
			Emit(EEvent::EnemyShot, Front);
		}
		break;

	case EAttack::Swap:
		if (!B.Decoys.empty())
		{
			// Move into a copy's place and leave a copy behind.
			const size_t Pick = static_cast<size_t>(Random() * static_cast<float>(B.Decoys.size())) % B.Decoys.size();
			const float Jump = B.Decoys[Pick];
			for (float& Decoy : B.Decoys)
			{
				Decoy -= Jump;
			}
			B.Decoys[Pick] = -Jump;
			B.Pos.X += Jump;
			B.Prev = B.Pos;
			Emit(EEvent::Blink, B.Pos, B.Data->Radius * 3.f);
		}
		break;
	}
}

// ---- Things in the field ----

void Mission::AddLane(EThing Kind, float X, float HalfWidth, float Warn, float Seconds, float Damage)
{
	Thing Lane;
	Lane.Id = NextId++;
	Lane.Kind = Kind;
	Lane.Pos = Lane.Prev = { Clamp(X, -Edge + 10.f, Edge - 10.f), 0.f };
	Lane.Radius = HalfWidth;
	Lane.Warn = Warn;
	Lane.Seconds = Seconds;
	Lane.Damage = Damage;
	Things.push_back(Lane);
	Emit(EEvent::BeamWarning, Lane.Pos, HalfWidth);
}

void Mission::AddRock(EThing Kind, Vec2 Pos, Vec2 Velocity, float Radius, float Damage)
{
	Thing Rock;
	Rock.Id = NextId++;
	Rock.Kind = Kind;
	Rock.Pos = Rock.Prev = Pos;
	Rock.Velocity = Velocity;
	Rock.Radius = Radius;
	Rock.Health = (Kind == EThing::Pod ? Data->Combat.PodHealth : Data->Combat.RockHealth) * Info->EnemyHealthScale;
	Rock.Damage = Damage;
	Things.push_back(Rock);
}

void Mission::StepThings()
{
	const CombatData& C = Data->Combat;
	for (Thing& T : Things)
	{
		const bool Before = T.Active();
		T.Age += StepSeconds;
		T.Prev = T.Pos;
		T.Pos.X += T.Velocity.X * StepSeconds;
		T.Pos.Y += T.Velocity.Y * StepSeconds;
		if (T.IsSolid())
		{
			T.Alive = T.Alive && T.Pos.Y > -C.FieldHalfHeight - RemoveMargin && std::fabs(T.Pos.X) < C.FieldHalfWidth + 2.f * RemoveMargin;
			continue;
		}
		if (T.IsLane() && !Before && T.Active())
		{
			Emit(T.Kind == EThing::Beam ? EEvent::BeamFire : EEvent::Slam, T.Pos, T.Radius);
		}
		if (T.Kind == EThing::Echo && T.Active() && !T.Fired)
		{
			T.Fired = true;
			for (int i = 0; i < T.Shots; ++i)
			{
				AddBullet(EShot::Enemy, T.Pos, Aim(360.f * static_cast<float>(i) / static_cast<float>(T.Shots), T.ShotSpeed), T.Damage, C.EnemyBulletRadius * 1.4f);
			}
			Emit(EEvent::EnemyShot, T.Pos);
		}
		T.Alive = T.Alive && T.Age < T.Warn + T.Seconds;
	}
}

// What each region does to the player during the waves.
void Mission::StepHazard()
{
	const CombatData& C = Data->Combat;

	// The sides of the field move smoothly, whoever moved them.
	EdgeTimer = CountDown(EdgeTimer);
	if (EdgeTimer <= 0.f)
	{
		EdgeTarget = C.FieldHalfWidth;
	}
	Edge += Clamp(EdgeTarget - Edge, -110.f * StepSeconds, 110.f * StepSeconds);
	BlackoutTimer = CountDown(BlackoutTimer);
	Blackout = Clamp(Blackout + (BlackoutTimer > 0.f ? 1.f : -1.f) * StepSeconds * 1.6f, 0.f, 1.f);

	if (Stage != EStage::Waves || Info->Hazard == EHazard::None)
	{
		return;
	}
	HazardTimer += StepSeconds;
	const auto Due = [&](float Every)
	{
		if (HazardTimer < Every)
		{
			return false;
		}
		HazardTimer -= Every;
		return true;
	};
	const float Across = (Random() - 0.5f) * 2.f * (C.FieldHalfWidth - 60.f);
	switch (Info->Hazard)
	{
	case EHazard::Rocks:
		if (Due(C.RockEvery))
		{
			AddRock(EThing::Rock, { Across, C.FieldHalfHeight + SpawnMargin }, { (Random() - 0.5f) * 70.f, -90.f - Random() * 70.f }, 20.f + Random() * 16.f, C.RockDamage);
		}
		break;
	case EHazard::Blackout:
		if (Due(C.BlackoutEvery))
		{
			BlackoutTimer = C.BlackoutSeconds;
		}
		break;
	case EHazard::Crushers:
		if (Due(C.CrusherEvery))
		{
			// Half of them aim at the player and half do not.
			AddLane(EThing::Crusher, Random() < 0.5f ? Ship.Pos.X : Across, C.CrusherHalfWidth, C.CrusherWarn, C.CrusherSeconds, C.CrusherDamage);
		}
		break;
	case EHazard::Pods:
		if (Due(C.PodEvery))
		{
			AddRock(EThing::Pod, { Across, C.FieldHalfHeight + SpawnMargin }, { 0.f, -48.f }, 26.f, C.PodDamage);
			Things.back().Shots = 3;
			Things.back().ShotSpeed = 200.f;
		}
		break;
	case EHazard::Folds:
		if (Due(C.FoldEvery))
		{
			EdgeTarget = C.FoldHalfWidth;
			EdgeTimer = C.FoldSeconds;
			Emit(EEvent::Slam, {}, 0.f);
		}
		break;
	case EHazard::None:
		break;
	}
}
}
