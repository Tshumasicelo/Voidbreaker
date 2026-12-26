#include "VBMath.h"

namespace vb
{
namespace
{
constexpr float MaxFrameSeconds = 0.1f;

// Every kind of enemy that StepEnemies knows how to fly.
const char* const BuiltEnemies[] = { "Scout", "Fighter", "Bulwark", "Drone", "Interceptor", "CyberTrooper", "Sentinel", "Praetorian" };

bool IsBuilt(const std::string& EnemyName)
{
	return std::any_of(std::begin(BuiltEnemies), std::end(BuiltEnemies), [&](const char* Name) { return EnemyName == Name; });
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
	for (const std::string& Name : { Found->Boss, Found->MiniBoss })
	{
		const BossData* FoundBoss = InData.FindBoss(Name);
		if (!Name.empty() && (!FoundBoss || FoundBoss->Stages.empty()))
		{
			return Fail("boss not built yet: " + Name);
		}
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
	Edge = EdgeTarget = InData.Combat.FieldHalfWidth;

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

// In place and in view, but not fighting yet.
void Mission::ShowBoss(const BossData* Which)
{
	BeginBoss(Which);
	Commander.Active = false;
}

void Mission::Enter(EStage Next)
{
	Stage = Next;
	Lines.clear();
	LineIndex = 0;

	// Nothing may hit the player while reading, or after the end.
	if (InDialogue() || Finished())
	{
		Bullets.clear();
		Things.clear();
		CombatLineTimer = 0;
		Blackout = BlackoutTimer = 0;
		Ship.Cloaked = Ship.Phased = Ship.Sieging = false;
		Ship.SpecialSeconds = 0;
		Ship.RollLeft = 0;
		Ship.BarrageLeft = 0;
		EdgeTarget = Data->Combat.FieldHalfWidth;
	}
	switch (Next)
	{
	case EStage::Intro: Lines = Data->Scene(Info->Number, "Intro"); break;
	case EStage::Waves: WaveTimer = Data->Combat.WavePause; break;
	case EStage::MiniIntro: ShowBoss(Data->FindBoss(Info->MiniBoss)); Lines = Data->Scene(Info->Number, "MiniBoss"); break;
	case EStage::MiniFight: BeginBoss(Data->FindBoss(Info->MiniBoss)); break;
	case EStage::BossIntro: ShowBoss(Data->FindBoss(Info->Boss)); Lines = Data->Scene(Info->Number, "BossIntro"); break;
	case EStage::BossFight: BeginBoss(Data->FindBoss(Info->Boss)); break;
	case EStage::BossDefeat: Lines = Data->Scene(Info->Number, "BossDefeat"); break;
	case EStage::Complete: Lines = Data->Scene(Info->Number, "Complete"); break;
	case EStage::Victory:
	case EStage::Defeat: break;
	}
	if (InDialogue() && Lines.empty())
	{
		SkipDialogue();
	}
}

bool Mission::InDialogue() const
{
	return Stage == EStage::Intro || Stage == EStage::MiniIntro || Stage == EStage::BossIntro || Stage == EStage::BossDefeat || Stage == EStage::Complete;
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
	case EStage::MiniIntro: Enter(EStage::MiniFight); break;
	case EStage::BossIntro: Enter(EStage::BossFight); break;
	case EStage::BossDefeat: Enter(EStage::Complete); break;
	case EStage::Complete: Enter(EStage::Victory); break;
	default: break;
	}
}

const DialogueLine* Mission::CombatLine() const
{
	return CombatLineTimer > 0.f ? &Radio : nullptr;
}

void Mission::Say(const DialogueLine& Line)
{
	Radio = Line;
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

	StepHazard();
	StepPlayer(In);
	StepEnemies();
	StepBoss();
	StepThings();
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
	if (Commander.Active && Commander.Health <= 0.f)
	{
		EndBoss();
	}
	if (Commander.Dying)
	{
		// Let the explosion finish before anyone speaks.
		DyingTimer = CountDown(DyingTimer);
		if (DyingTimer <= 0.f)
		{
			Commander.Dying = false;
			Enter(Stage == EStage::MiniFight ? EStage::BossIntro : EStage::BossDefeat);
		}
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
			Enter(Info->MiniBoss.empty() ? EStage::BossIntro : EStage::MiniIntro);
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
				Say(CombatLines[i]);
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
	E.Spot = { Pos.X, 0.f };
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
			else if (WaveInfo.Formation == "Swarm")
			{
				// Rows of five, packed closely and slightly out of line.
				Pos.X = (static_cast<float>(i % 5) - 2.f) * 70.f + (i / 5 % 2 ? 35.f : 0.f);
				Pos.Y = static_cast<float>(i / 5) * 58.f + (i % 2 ? 18.f : 0.f);
			}
			else if (WaveInfo.Formation == "Circle")
			{
				const float Turn = 6.2831853f * static_cast<float>(i) / static_cast<float>(Count), Radius = 90.f + static_cast<float>(Count) * 7.f;
				Pos = { std::sin(Turn) * Radius * 1.5f, (1.f + std::cos(Turn)) * Radius };
			}
			// "Line" and "Wall" are a single straight row for each kind of enemy.
			RowDepth = std::max(RowDepth, Pos.Y);
			SpawnEnemy(Type, { Pos.X, RowY + Pos.Y });
		}
		RowY += RowDepth + 110.f;
	}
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
