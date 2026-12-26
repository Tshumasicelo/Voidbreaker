// Tests for the game rules in Source/Voidbreaker/Core. Run with tests/run.sh.
#include "bot.h"

#include "../Source/Voidbreaker/Core/VBCamera.h"
#include "../Source/Voidbreaker/Core/VBJson.h"
#include "../Source/Voidbreaker/Core/VBMeshes.h"
#include "../Source/Voidbreaker/Core/VBOpening.h"
#include "../Source/Voidbreaker/Core/VBProfile.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>

static int Failures = 0;

#define EXPECT(Condition) \
	do { if (!(Condition)) { ++Failures; std::printf("  FAILED %s:%d  %s\n", __FILE__, __LINE__, #Condition); } } while (0)

static std::string DataDir;
static vb::GameData Data;

static bool ReadFile(const std::string& Name, std::string& Out)
{
	std::ifstream File(DataDir + "/" + Name, std::ios::binary);
	std::stringstream Buffer;
	Buffer << File.rdbuf();
	Out = Buffer.str();
	return File.good();
}

static vb::Mission NewMission(uint32_t Seed = 7, const vb::Loadout* Gear = nullptr, int Number = 1)
{
	const vb::Loadout Starter{ Data.Ships[0], Data.Weapons[0] };
	vb::Mission M;
	std::string Error;
	EXPECT(M.Start(Data, Number, Gear ? *Gear : Starter, true, Seed, Error));
	return M;
}

struct Run
{
	vb::EStage End = vb::EStage::Intro;
	float Seconds = 0, BossSeconds = 0, MiniSeconds = 0;
	float Hull = 0;
	size_t MaxBullets = 0;
	int BossesSeen = 0;
	vb::Payout Payout;
	int Kills = 0, Spawned = 0, Score = 0;
};

static Run Play(uint32_t Seed, Bot Player, const std::function<void(vb::Mission&)>& Each = nullptr, const vb::Loadout* Gear = nullptr, vb::Mission* Result = nullptr, int Number = 1)
{
	vb::Mission M = NewMission(Seed, Gear, Number);
	Run R;
	bool BossWasActive = false;
	for (int i = 0; i < 60 * 60 * 15 && !M.Finished(); ++i)
	{
		if (M.InDialogue())
		{
			M.NextLine();
			continue;
		}
		M.Advance(vb::StepSeconds, Player.Think(M));
		R.Seconds += vb::StepSeconds;
		R.BossSeconds += M.GetBoss().Active && M.GetStage() == vb::EStage::BossFight ? vb::StepSeconds : 0.f;
		R.MiniSeconds += M.GetBoss().Active && M.GetStage() == vb::EStage::MiniFight ? vb::StepSeconds : 0.f;
		R.BossesSeen += M.GetBoss().Active && !BossWasActive;
		BossWasActive = M.GetBoss().Active;
		R.MaxBullets = std::max(R.MaxBullets, M.GetBullets().size());
		if (Each)
		{
			Each(M);
		}
		M.ClearEvents();
	}
	R.End = M.GetStage();
	R.Hull = M.GetPlayer().Hull;
	R.Payout = M.GetPayout();
	R.Kills = M.GetKills();
	R.Spawned = M.GetSpawned();
	R.Score = M.GetScore();
	if (Result)
	{
		*Result = M;
	}
	return R;
}

static void SkipToCombat(vb::Mission& M)
{
	while (M.InDialogue())
	{
		M.NextLine();
	}
}

static void TestJson()
{
	vb::Json J;
	std::string Error;
	EXPECT(vb::Json::Parse("{\"a\": [1, -2.5, \"x\\\"y\"], \"b\": null, \"c\": true}", J, Error));
	EXPECT(J["a"].Size() == 3 && J["a"].At(1).Num() == -2.5f && J["a"].At(2).Str() == "x\"y");
	EXPECT(J["b"].IsNull() && J["missing"]["deeper"].IsNull() && J["a"].At(99).IsNull());
	for (const char* Bad : { "", "{", "[1,", "[1 2]", "{\"a\" 1}", "\"open", "[1] x", "{a:1}", "nul" })
	{
		EXPECT(!vb::Json::Parse(Bad, J, Error));
	}
	EXPECT(!vb::Json::Parse(std::string(5000, '['), J, Error)); // Must not overflow the stack.
}

static void TestData()
{
	EXPECT(Data.Ships.size() == 5 && Data.Enemies.size() == 8 && Data.Bosses.size() == 11 && Data.Missions.size() == 6);
	EXPECT(Data.Dialogue.size() == 100 && Data.Scene(1, "Intro").size() == 3);
	vb::GameData Broken;
	std::string Error;
	EXPECT(!Broken.Load([](const std::string& Name, std::string& Out) { return Name != "combat.json" && ReadFile(Name, Out); }, Error));
	EXPECT(Error.find("combat.json") != std::string::npos);
	EXPECT(!Broken.Load([](const std::string& Name, std::string& Out)
	{
		ReadFile(Name, Out);
		const size_t At = Out.find("\"PlayerRadius\"");
		if (At != std::string::npos) { Out.replace(At, 14, "\"PlayerRadiux\""); }
		return true;
	}, Error));
	EXPECT(Error.find("PlayerRadius") != std::string::npos);
}

static void TestEveryMissionStarts()
{
	for (const vb::MissionData& Item : Data.Missions)
	{
		std::string Reason;
		EXPECT(vb::Mission::IsPlayable(Data, Item.Number, &Reason));
	}
	vb::Mission M;
	std::string Error;
	EXPECT(!M.Start(Data, 7, { Data.Ships[0], Data.Weapons[0] }, true, 1, Error) && !Error.empty());

	// Words that the rules do not know are refused when the data loads.
	const char* const Edits[][3] = { { "bosses.json", "\"Kind\": \"Orbs\"", "\"Kind\": \"Orbz\"" }, { "bosses.json", "\"Move\": \"Swoop\"", "\"Move\": \"Swop\"" }, { "missions.json", "\"Folds\"", "\"Foldz\"" } };
	for (const auto& Edit : Edits)
	{
		vb::GameData Broken;
		EXPECT(!Broken.Load([&](const std::string& Name, std::string& Out)
		{
			ReadFile(Name, Out);
			const size_t At = Name == Edit[0] ? Out.find(Edit[1]) : std::string::npos;
			if (At != std::string::npos) { Out.replace(At, std::string(Edit[1]).size(), Edit[2]); }
			return true;
		}, Error));
	}
}

static void TestDialogueFlow()
{
	vb::Mission M = NewMission();
	EXPECT(M.InDialogue() && M.CurrentLine() && M.CurrentLine()->Speaker == "MRS. MICHELLE");
	M.Advance(1.f, {});
	EXPECT(M.GetEnemies().empty()); // Nothing moves while the player reads.
	M.NextLine();
	EXPECT(M.CurrentLine()->Speaker == "CAPTAIN ASPECT");
	M.SkipDialogue();
	EXPECT(M.GetStage() == vb::EStage::Waves && !M.CurrentLine());
}

static void TestOneWaveAtATime()
{
	vb::Mission M = NewMission();
	SkipToCombat(M);
	for (int i = 0; i < 180; ++i)
	{
		M.Advance(vb::StepSeconds, {});
	}
	EXPECT(M.GetWave() == 1 && M.GetEnemies().size() == 4); // The original spawned two waves here.
	EXPECT(M.CombatLine() != nullptr);
}

static void TestSpeedAndFireRate()
{
	vb::Mission M = NewMission();
	SkipToCombat(M);
	vb::Input Right;
	Right.Move = { 1, 0 };
	for (int i = 0; i < 60; ++i) { M.Advance(vb::StepSeconds, Right); }
	EXPECT(std::fabs(M.GetPlayer().Velocity.X - 270.f) < 1.f); // Original speed: 4.5 px x 60.
	vb::Input Diagonal;
	Diagonal.Move = { -1, 1 };
	for (int i = 0; i < 60; ++i) { M.Advance(vb::StepSeconds, Diagonal); }
	const vb::Vec2 V = M.GetPlayer().Velocity;
	EXPECT(std::sqrt(V.X * V.X + V.Y * V.Y) < 271.f);

	vb::Mission F = NewMission();
	SkipToCombat(F);
	vb::Input Fire;
	Fire.Fire = true;
	int Shots = 0;
	for (int i = 0; i < 600; ++i)
	{
		F.Advance(vb::StepSeconds, Fire);
		for (const vb::Event& E : F.GetEvents()) { Shots += E.Type == vb::EEvent::PlayerShot; }
		F.ClearEvents();
	}
	EXPECT(Shots >= 50 && Shots <= 51); // 5 per second for 10 s.
}

static void TestSameAtAnyRefreshRate()
{
	const auto Distance = [](int Rate)
	{
		vb::Mission M = NewMission();
		SkipToCombat(M);
		vb::Input In;
		In.Move = { 1, 0.5f };
		In.Fire = true;
		for (int i = 0; i < Rate * 2; ++i) { M.Advance(1.f / static_cast<float>(Rate), In); }
		return M.GetPlayer().Pos;
	};
	const vb::Vec2 At60 = Distance(60);
	for (int Rate : { 30, 90, 120, 144 })
	{
		const vb::Vec2 Pos = Distance(Rate);
		EXPECT(std::fabs(Pos.X - At60.X) < 5.f && std::fabs(Pos.Y - At60.Y) < 5.f); // Within one step.
	}
	vb::Mission M = NewMission();
	SkipToCombat(M);
	vb::Input In;
	In.Move = { 1, 0 };
	M.Advance(30.f, In); // A long stall must not fast-forward the game.
	EXPECT(M.GetPlayer().Pos.X < 40.f);
}

static void TestDefeatAndRestart()
{
	Bot Still;
	Still.Dodges = false;
	Still.UsesAbilities = false;
	bool AnyDefeat = false;
	for (uint32_t Seed = 1; Seed <= 40 && !AnyDefeat; ++Seed)
	{
		const Run R = Play(Seed, Still);
		if (R.End != vb::EStage::Defeat) { continue; }
		AnyDefeat = true;
		EXPECT(R.Hull == 0.f && R.Payout.ClearBonus == 0 && R.Payout.PerformanceBonus == 0);
		EXPECT(R.Payout.Total == R.Payout.KillPoints && R.Payout.Total > 0);
	}
	EXPECT(AnyDefeat);
	vb::Mission M = NewMission(3);
	Bot B;
	for (int i = 0; i < 3000; ++i) { if (M.InDialogue()) { M.NextLine(); } else { M.Advance(vb::StepSeconds, B.Think(M)); } }
	std::string Error;
	EXPECT(M.Start(Data, 1, M.GetLoadout(), true, 3, Error)); // Restart leaves nothing behind.
	EXPECT(M.GetWave() == 0 && M.GetScore() == 0 && M.GetEnemies().empty() && M.GetBullets().empty() && M.GetPlayer().Hull == 100.f);
}

static void TestInvariantsAndReplay()
{
	const auto Each = [](vb::Mission& M)
	{
		const vb::Player& P = M.GetPlayer();
		EXPECT(P.Hull >= 0 && P.Hull <= P.MaxHull && P.Shield >= 0 && P.Shield <= P.MaxShield); // The original let health pass 100.
		EXPECT(std::fabs(P.Pos.X) <= 616.f && P.Pos.Y >= -336.f && P.Pos.Y <= 60.f);
		EXPECT(M.GetMultiplier() >= 1 && M.GetMultiplier() <= 5 && P.Missiles >= 0 && P.Missiles <= P.MaxMissiles);
		std::set<int> Ids;
		for (const vb::Enemy& E : M.GetEnemies()) { EXPECT(E.Health > 0 && Ids.insert(E.Id).second); }
		for (const vb::Bullet& B : M.GetBullets()) { EXPECT(std::isfinite(B.Pos.X) && Ids.insert(B.Id).second); }
	};
	const Run A = Play(11, Bot(), Each), B = Play(11, Bot());
	EXPECT(A.Score == B.Score && A.Seconds == B.Seconds && A.Hull == B.Hull); // Same seed, same game.
	EXPECT(A.MaxBullets < 300);
}

static void TestBalance()
{
	int Wins = 0;
	const int Games = 200;
	float Seconds = 0, BossSeconds = 0, Hull = 0, Points = 0, KillShare = 0;
	size_t MaxBullets = 0;
	for (uint32_t Seed = 1; Seed <= static_cast<uint32_t>(Games); ++Seed)
	{
		const Run R = Play(Seed, Bot());
		EXPECT(R.End == vb::EStage::Victory || R.End == vb::EStage::Defeat); // Never gets stuck.
		EXPECT(R.BossesSeen <= 1); // The original kept bringing the boss back.
		MaxBullets = std::max(MaxBullets, R.MaxBullets);
		if (R.End == vb::EStage::Victory)
		{
			++Wins;
			Seconds += R.Seconds;
			BossSeconds += R.BossSeconds;
			Hull += R.Hull;
			Points += static_cast<float>(R.Payout.Total);
			KillShare += static_cast<float>(R.Kills) / static_cast<float>(R.Spawned);
			EXPECT(R.Payout.ClearBonus == 2000);
		}
	}
	Bot Still;
	Still.Dodges = false;
	Still.UsesAbilities = false;
	int StillWins = 0;
	for (uint32_t Seed = 1; Seed <= static_cast<uint32_t>(Games); ++Seed) { StillWins += Play(Seed, Still).End == vb::EStage::Victory; }

	const float N = static_cast<float>(std::max(1, Wins));
	std::printf("  Mission 1, Vanguard, %d bot games: %d won. Averages for wins: %.0f s, boss %.0f s, hull left %.0f, %.0f%% destroyed, %.0f points. Most bullets at once: %zu\n",
		Games, Wins, static_cast<double>(Seconds / N), static_cast<double>(BossSeconds / N), static_cast<double>(Hull / N),
		static_cast<double>(100 * KillShare / N), static_cast<double>(Points / N), MaxBullets);
	std::printf("  Without dodging or abilities: %d of %d won\n", StillWins, Games);
	EXPECT(Wins >= Games * 8 / 10);  // The first mission teaches, so a careful player should usually win.
	EXPECT(StillWins <= Games / 2);  // But dodging has to matter.
	EXPECT(BossSeconds / N >= 35.f && BossSeconds / N <= 120.f);
}

static void TestBuying()
{
	vb::Profile P(Data);
	const vb::ShipData &Phantom = Data.Ships[1], &Nova = Data.Ships[2];
	EXPECT(P.GetPoints() == 0 && P.GetShip().Name == "Vanguard" && P.NextMission() == 1);
	EXPECT(P.CheckShip(Phantom) == vb::EBuy::NeedMission && !P.BuyShip("Phantom") && !P.SelectShip("Phantom") && !P.BuyShip("Nothing"));
	EXPECT(P.CheckUpgrade(Data.Upgrades[0]) == vb::EBuy::NeedPoints && !P.BuyUpgrade("LaserDamage") && P.GetPoints() == 0);

	// Earn points by really playing.
	int Expected = 0;
	for (uint32_t Seed = 1; Seed <= 2; ++Seed)
	{
		vb::Mission Result;
		const vb::Loadout Gear = P.GetLoadout();
		Expected += Play(Seed, Bot(), nullptr, &Gear, &Result).Payout.Total;
		P.Finish(Result);
	}
	EXPECT(P.GetPoints() == Expected && P.GetCleared() == 1 && P.GetBestScore(1) > 0);
	EXPECT(P.NextMission() == 2 && !P.CanPlay(3));
	EXPECT(P.CheckShip(Nova) == vb::EBuy::NeedMission);

	EXPECT(P.CheckShip(Phantom) == vb::EBuy::Ready && P.BuyShip("Phantom") && P.GetShip().Name == "Phantom");
	EXPECT(P.GetPoints() == Expected - Phantom.Price && !P.BuyShip("Phantom"));
	const float Before = P.GetLoadout().Ship.Damage;
	EXPECT(P.BuyUpgrade("LaserDamage") && P.GetUpgradeLevel("LaserDamage") == 1);
	EXPECT(std::fabs(P.GetLoadout().Ship.Damage - Before * 1.08f) < 0.01f && P.GetPoints() == Expected - Phantom.Price - 800);
	EXPECT(P.SelectShip("Vanguard") && P.GetLoadout().Ship.Damage > Data.Ships[0].Damage); // Upgrades follow the player.
	while (P.BuyUpgrade("Speed")) {}
	EXPECT(P.GetPoints() >= 0);
}

static void TestSaving()
{
	vb::Profile P(Data);
	vb::Mission Result;
	Play(4, Bot(), nullptr, nullptr, &Result);
	P.Finish(Result);
	P.BuyWeapon("Spread");
	P.BuyUpgrade("Armour");
	P.LeftHanded = true;
	const std::string Text = P.Save();

	vb::Profile Q(Data);
	EXPECT(Q.Load(Text) && Q.Save() == Text);
	EXPECT(Q.Music && Q.Sounds && !Q.Smooth && !Q.SeenOpening);
	Q.Smooth = true;
	Q.Sounds = false;
	vb::Profile Kept(Data);
	EXPECT(Kept.Load(Q.Save()) && Kept.Smooth && !Kept.Sounds && Kept.Music);
	Q.Smooth = false;
	Q.Sounds = true;
	EXPECT(Q.GetWeapon().Name == "Spread" && Q.GetUpgradeLevel("Armour") == 1 && Q.LeftHanded && Q.GetCleared() == 1);

	// A damaged or edited file is refused, and what was loaded before stays.
	std::string Edited = Text;
	Edited.replace(Edited.find("\"Points\": ") + 10, 1, "9");
	for (const std::string& Bad : { std::string(), std::string("hello"), Text.substr(0, Text.size() / 2), Edited })
	{
		EXPECT(!Q.Load(Bad) && Q.Save() == Text);
	}
}

static void TestSpreadCannon()
{
	const vb::Loadout Gear{ Data.Ships[0], *Data.FindWeapon("Spread") };
	vb::Mission M = NewMission(7, &Gear);
	SkipToCombat(M);
	vb::Input Fire;
	Fire.Fire = true;
	M.Advance(vb::StepSeconds, Fire);
	EXPECT(M.GetBullets().size() == 3);
	EXPECT(Play(5, Bot(), nullptr, &Gear).End == vb::EStage::Victory);
}

// Buys the best ship it can, then upgrades with what is left over.
static void Shop(vb::Profile& P)
{
	for (size_t i = Data.Ships.size(); i-- > 0;)
	{
		if (Data.Ships[i].Tier > P.GetShip().Tier && P.BuyShip(Data.Ships[i].Name))
		{
			break;
		}
	}
	const int Keep = P.GetPoints() * 6 / 10; // Saves the rest for the next ship.
	for (bool Bought = true; Bought;)
	{
		Bought = false;
		for (const vb::UpgradeData& Item : Data.Upgrades)
		{
			const size_t Level = static_cast<size_t>(P.GetUpgradeLevel(Item.Name));
			if (Level < Item.Costs.size() && P.GetPoints() - Item.Costs[Level] >= Keep && P.BuyUpgrade(Item.Name))
			{
				Bought = true;
			}
		}
	}
}

// The whole game in one save: play, earn, buy, and try again after losing.
static void PlayCampaigns(const char* Label, const Bot& Player, float MostTries)
{
	const int Games = 10;
	float Tries[7] = {}, Boss[7] = {}, Mini[7] = {}, Seconds[7] = {}, Hull[7] = {};
	std::map<std::string, int> ShipsUsed[7];
	int Finished = 0;
	for (int Game = 0; Game < Games; ++Game)
	{
		vb::Profile P(Data);
		int Attempts = 0;
		while (P.GetCleared() < 6 && Attempts < 80)
		{
			const int Number = P.NextMission();
			const vb::Loadout Gear = P.GetLoadout();
			vb::Mission Result;
			const Run R = Play(static_cast<uint32_t>(Game * 100 + ++Attempts), Player, nullptr, &Gear, &Result, Number);
			EXPECT(R.End == vb::EStage::Victory || R.End == vb::EStage::Defeat);
			EXPECT(R.MaxBullets < 300);
			Tries[Number] += 1;
			if (R.End == vb::EStage::Victory)
			{
				Boss[Number] += R.BossSeconds; Mini[Number] += R.MiniSeconds; Seconds[Number] += R.Seconds;
				Hull[Number] += R.Hull / Result.GetPlayer().MaxHull;
				++ShipsUsed[Number][Gear.Ship.Name];
			}
			P.Finish(Result);
			// The save must survive every step of the campaign.
			vb::Profile Copy(Data);
			EXPECT(Copy.Load(P.Save()) && Copy.Save() == P.Save());
			Shop(P);
		}
		Finished += P.GetCleared() == 6;
	}
	std::printf("  %s: %d of %d campaigns finished\n  mission  tries  length  mini-boss  boss  hull left  ship\n", Label, Finished, Games);
	for (int i = 1; i <= 6; ++i)
	{
		const float N = static_cast<float>(std::max(1, Finished));
		std::string Used;
		for (const auto& Entry : ShipsUsed[i]) { Used += Entry.first + " x" + std::to_string(Entry.second) + " "; }
		const auto D = [&](float Value) { return static_cast<double>(Value / N); };
		std::printf("     %d     %4.1f   %4.0f s   %4.0f s   %4.0f s   %3.0f%%     %s\n", i, D(Tries[i]), D(Seconds[i]), D(Mini[i]), D(Boss[i]), 100 * D(Hull[i]), Used.c_str());
		EXPECT(Tries[i] / N <= MostTries);
		EXPECT(Boss[i] / N >= 25.f && Boss[i] / N <= 150.f);
		EXPECT(Mini[i] / N <= 75.f);
	}
	EXPECT(Finished == Games);
}

static void TestCampaign()
{
	PlayCampaigns("Careful player", Bot(), 2.f);
	PlayCampaigns("Casual player", Bot::Casual(), 5.f);
}

static void TestBarrelRoll()
{
	const vb::CombatData& C = Data.Combat;
	vb::Mission M;
	std::string Error;
	EXPECT(M.Start(Data, 1, { Data.Ships[0], Data.Weapons[0] }, false, 3, Error));
	M.SkipDialogue();
	vb::Input In;
	In.Move.X = -1;
	In.Roll = true;
	const float From = M.GetPlayer().Pos.X;
	M.Advance(vb::StepSeconds, In);
	EXPECT(M.GetPlayer().Untouchable() && M.GetPlayer().RollSide < 0);
	// Holding the button gives one roll, and it ends.
	for (int i = 0; i < 40; ++i) { M.Advance(vb::StepSeconds, In); }
	EXPECT(!M.GetPlayer().Untouchable() && M.GetPlayer().RollCooldown > 0);
	EXPECT(From - M.GetPlayer().Pos.X > C.RollSpeed * C.RollSeconds * 0.9f);
	In.Roll = false;
	M.Advance(vb::StepSeconds, In);
	In.Roll = true;
	M.Advance(vb::StepSeconds, In);
	EXPECT(!M.GetPlayer().Untouchable()); // Not again until the cooldown is over.
	In.Roll = false;
	In.Move.X = 0;
	while (M.GetPlayer().RollCooldown > 0 && !M.Finished()) { M.Advance(vb::StepSeconds, In); }
	In.Roll = true;
	M.Advance(vb::StepSeconds, In);
	EXPECT(M.GetPlayer().Untouchable() && M.GetPlayer().RollSide > 0); // Left of the middle, so it rolls right.
	// Rolling into the edge never leaves the field.
	In.Move.X = 1;
	for (int i = 0; i < 60 * 30 && !M.Finished() && !M.InDialogue(); ++i)
	{
		In.Roll = !In.Roll;
		M.Advance(vb::StepSeconds, In);
		EXPECT(std::fabs(M.GetPlayer().Pos.X) <= C.FieldHalfWidth);
	}
}

// The canyon must repeat without a seam and stay under the field. Windows must face outward.
static void TestScenery()
{
	const vb::Mesh Ridge = vb::BuildModel(vb::EModel::Ridge), Again = vb::BuildModel(vb::EModel::Ridge);
	EXPECT(Ridge.size() == 1 && Ridge[0].Surface == vb::ESurface::Land);
	std::map<int, float> Near, Far;
	float Highest = 0, Lowest = 1e9f, Middle = 0;
	for (size_t i = 0; i < Ridge[0].Positions.size(); ++i)
	{
		const vb::Vec3 P = Ridge[0].Positions[i];
		EXPECT(P.Z == Again[0].Positions[i].Z && Ridge[0].Normals[i].Z > 0);
		Highest = std::max(Highest, P.Z);
		Lowest = std::min(Lowest, P.Z);
		if (std::fabs(P.Y) < 300) { Middle = std::max(Middle, P.Z); }
		const int Key = static_cast<int>(std::lround(P.Y * 10));
		if (P.X < -vb::RidgeLength / 2 + 0.01f) { Near[Key] = P.Z; }
		if (P.X > vb::RidgeLength / 2 - 0.01f) { Far[Key] = P.Z; }
	}
	EXPECT(Near.size() == 89 && Near == Far);
	EXPECT(Lowest > -80 && Highest < 760 && Highest > 380 && Middle < 260);
	std::printf("  Canyon: %.0f to %.0f high, %.0f in the middle\n", static_cast<double>(Lowest), static_cast<double>(Highest), static_cast<double>(Middle));

	size_t Windows = 0;
	for (const vb::MeshSection& Section : vb::BuildModel(vb::EModel::Habitat))
	{
		for (size_t i = 0; Section.Surface == vb::ESurface::Room && i < Section.Positions.size(); ++i, ++Windows)
		{
			const vb::Vec3 P = Section.Positions[i], N = Section.Normals[i];
			EXPECT(P.X * N.X + P.Y * N.Y > 0);
		}
	}
	EXPECT(Windows == 24);
}

static void TestOpening()
{
	using namespace vb::Opening;
	// Each of the four lines gets its time, and the shots follow one another.
	EXPECT(Data.Scene(0, "Opening").size() == static_cast<size_t>((BridgeTo - BridgeFrom) / LineSeconds));
	EXPECT(Line(BridgeFrom - 0.1f) == -1 && Line(BridgeFrom + 0.1f) == 0 && Line(BridgeTo - 0.1f) == 3 && Line(BridgeTo + 0.1f) == -1);
	EXPECT(OrbitTo < PassTo && PassTo < FirstSignal && FirstSignal + SignalGap * Signals < SignalsTo && SignalsTo <= BridgeFrom && BridgeTo <= TitleFrom && TitleTo < LogoFrom && LogoFrom < End);
	EXPECT(Show(5, 0, 10) > 0.99f && Show(0, 0, 10) == 0.f && Show(10, 0, 10) == 0.f && Show(-5, 0, 10) == 0.f);
	EXPECT(Black(0) == 1.f && Black(End) == 1.f && Black(OrbitTo) == 1.f && Black(TitleTo) == 1.f && Black(5) == 0.f && Black(24) == 0.f && Black(32) == 0.f);

	// The gate faces us at the flash, and is the size of the ring in the logo.
	const Scene Last = Shot(LogoFrom - 0.001f);
	EXPECT(Last.Models.size() == 1 && Last.Models[0].Model == vb::EModel::Gate && std::fabs(Last.Models[0].Yaw) < 0.5f && Flash(LogoFrom) > 0.99f && Flash(LogoFrom - 1) == 0.f && Flash(End) < 0.01f);
	const float Tall = std::tan(FieldOfView * 0.5f * 3.14159f / 180.f);
	int Lamps = 0;
	Scene Before = Shot(0);
	for (int i = 0; i < static_cast<int>(End * 60); ++i)
	{
		const float Time = static_cast<float>(i) / 60.f;
		const Scene Now = Shot(Time);
		Lamps = std::max(Lamps, static_cast<int>(Now.Lamps.size()));
		EXPECT(Now.SunLevel > 0 && Now.Fill >= 0 && Now.Stars > 0);
		const bool SameShot = Before.Models.size() == Now.Models.size() && (Now.Models.empty() || Before.Models[0].Model == Now.Models[0].Model);
		for (size_t m = 0; m < Now.Models.size(); ++m)
		{
			const Placed &P = Now.Models[m];
			EXPECT(P.At.X > 100 && P.Size > 0);
			// Nothing jumps between two frames of a shot. Measured in half screen heights.
			if (SameShot) { EXPECT(std::fabs(P.At.Z / P.At.X - Before.Models[m].At.Z / Before.Models[m].At.X) < 0.05f * Tall && std::fabs(P.At.Y / P.At.X - Before.Models[m].At.Y / Before.Models[m].At.X) < 0.05f * Tall); }
		}
		// The small ship is always in the picture, on every screen shape.
		if (Time < OrbitTo) { EXPECT(std::fabs(Now.Models[0].At.Z / Now.Models[0].At.X) < 0.95f * Tall && std::fabs(Now.Models[0].At.Y / Now.Models[0].At.X) < 0.9f * Tall); }
		Before = Now;
	}
	EXPECT(Lamps == Signals);

	for (const Words& Card : Cards)
	{
		// No words run across a cut, and every letter is brightly lit at some moment.
		for (const float Cut : { OrbitTo, PassTo, SignalsTo, BridgeTo, TitleTo, LogoFrom }) { EXPECT(Card.To <= Cut || Card.From >= Cut); }
		EXPECT(Card.From > 0 && Card.To < End);
		for (const float Part : { 0.f, 0.25f, 0.5f, 0.75f, 1.f })
		{
			float Brightest = 0, Warmest = 0;
			for (float Time = Card.From; Time < Card.To; Time += 0.05f)
			{
				const vb::Colour L = LetterLight(Card, Time, Part);
				EXPECT(L.R >= 0 && L.R <= 1 && L.G >= 0 && L.G <= 1 && L.B >= 0 && L.B <= 1);
				Brightest = std::max(Brightest, L.G);
				Warmest = std::max(Warmest, L.R - L.B);
			}
			EXPECT(Brightest > 0.7f && (!Card.Crossing || Warmest > 0.4f));
		}
		EXPECT(LetterLight(Card, Card.From - 0.01f, 0.5f).G == 0.f && LetterLight(Card, Card.To, 0.5f).G < 0.01f);
	}
}

// The rules of each kind of foe, one at a time.
static void TestFoes()
{
	const vb::Loadout Gear{ Data.Ships[2], Data.Weapons[0] };
	std::set<int> Types;
	std::set<vb::EThing> Things;
	std::set<std::string> Bosses;
	bool Shielded = false, Armoured = false, Diving = false, Decoys = false, Pulled = false, Healed = false, Narrow = false, Dark = false;
	for (int Number = 1; Number <= 6; ++Number)
	{
		Play(31, Bot(), [&](vb::Mission& M)
		{
			for (const vb::Enemy& E : M.GetEnemies()) { Types.insert(E.Type); Shielded = Shielded || E.Shielded; }
			for (const vb::Thing& T : M.GetThings()) { Things.insert(T.Kind); }
			const vb::Boss& B = M.GetBoss();
			if (M.InBossIntro()) { EXPECT(B.Data && !B.Active && B.Pos.Y < Data.Combat.FieldHalfHeight && M.GetPlayer().SpecialSeconds <= 0.f && !M.GetPlayer().Sieging); } // In view while it talks.
			if (B.Active)
			{
				Bosses.insert(B.Data->Name);
				Armoured = Armoured || B.Armoured(); Diving = Diving || B.Dive == vb::Boss::EDive::Down;
				Decoys = Decoys || !B.Decoys.empty(); Pulled = Pulled || B.PullSeconds > 0;
				if (B.Armoured()) { EXPECT(B.Health == B.MaxHealth); } // Nothing gets past the armour.
			}
			for (const vb::Event& E : M.GetEvents()) { Healed = Healed || E.Type == vb::EEvent::Heal; }
			Narrow = Narrow || M.GetEdge() < 450; Dark = Dark || M.GetBlackout() > 0.9f;
		}, &Gear, nullptr, Number);
	}
	EXPECT(Types.size() == 8 && Bosses.size() == 11 && Things.size() == 7);
	EXPECT(Shielded && Armoured && Diving && Decoys && Pulled && Healed && Narrow && Dark);
}

static void TestSpecials()
{
	for (const vb::ShipData& Ship : Data.Ships) { EXPECT(!Ship.SpecialName.empty() && !Ship.SpecialNote.empty()); }
	for (const vb::ShipData& Ship : Data.Ships)
	{
		// Charge up on the first waves, then compare using the special with not using it.
		const vb::Loadout Gear{ Ship, Data.Weapons[0] };
		vb::Mission M = NewMission(21, &Gear);
		SkipToCombat(M);
		Bot Careful;
		Careful.UsesAbilities = false;
		for (int i = 0; i < 60 * 200 && M.GetSpecialCharge() < 1.f && !M.InDialogue() && !M.Finished(); ++i) { M.Advance(vb::StepSeconds, Careful.Think(M)); }
		EXPECT(M.GetSpecialCharge() >= 1.f);
		vb::Input Use;
		Use.Special = true;
		M.ClearEvents();
		M.Advance(vb::StepSeconds, Use);
		bool Used = false;
		for (const vb::Event& E : M.GetEvents()) { Used = Used || E.Type == vb::EEvent::SpecialUsed; }
		EXPECT(Used && M.GetSpecialCharge() < 0.5f);
		if (Ship.Special != "Barrage" && Ship.Special != "VoidStorm") { EXPECT(M.GetPlayer().SpecialSeconds > 2.f); }
	}
}

static void TestCameraFraming()
{
	const vb::CombatData& C = Data.Combat;
	for (const float Aspect : { 4.f / 3.f, 16.f / 9.f, 19.5f / 9.f, 21.f / 9.f })
	{
		for (float X = -616; X <= 616; X += 77)
		{
			for (float Y = -336; Y <= C.PlayerForwardLimit; Y += 44)
			{
				const vb::CameraView V = vb::FollowCamera({ X, Y }, C, Aspect);
				// The ship is always fully visible, in the lower half of the screen.
				const vb::ScreenPoint Ship = vb::Project(V, X, Y, 0, Aspect);
				EXPECT(std::fabs(Ship.X) < 0.75f && Ship.Y > -0.9f && Ship.Y < 0.f);
				// The far edge of the field, where enemies arrive, is visible above it.
				const vb::ScreenPoint Far = vb::Project(V, V.X, C.FieldHalfHeight, 0, Aspect);
				EXPECT(Far.Y > Ship.Y + 0.25f && Far.Y < 0.8f);
			}
		}
	}
}

static void TestModels()
{
	for (int i = 0; i < static_cast<int>(vb::EModel::Count); ++i)
	{
		const vb::Mesh Model = vb::BuildModel(static_cast<vb::EModel>(i));
		EXPECT(!Model.empty());
		size_t Triangles = 0;
		for (const vb::MeshSection& Section : Model)
		{
			EXPECT(!Section.Positions.empty() && Section.Positions.size() % 3 == 0 && Section.Positions.size() == Section.Normals.size());
			Triangles += Section.Positions.size() / 3;
			for (size_t t = 0; t < Section.Positions.size(); t += 3)
			{
				// Same winding as Unreal's own box mesh: the cross product points into the model.
				const vb::Vec3 A = Section.Positions[t], B = Section.Positions[t + 1], C = Section.Positions[t + 2], N = Section.Normals[t];
				const vb::Vec3 U{ B.X - A.X, B.Y - A.Y, B.Z - A.Z }, V{ C.X - A.X, C.Y - A.Y, C.Z - A.Z };
				EXPECT((U.Y * V.Z - U.Z * V.Y) * N.X + (U.Z * V.X - U.X * V.Z) * N.Y + (U.X * V.Y - U.Y * V.X) * N.Z < 0);
			}
		}
		EXPECT(Triangles < 20000);
	}
}

int main(int Count, char** Arguments)
{
	DataDir = Count > 1 ? Arguments[1] : "Content/Data";
	std::string Error;
	if (!Data.Load(ReadFile, Error))
	{
		std::printf("Cannot load data: %s\n", Error.c_str());
		return 1;
	}
	const struct { const char* Name; void (*Test)(); } Tests[] = {
		{ "JSON reader", TestJson },
		{ "Game data", TestData },
		{ "Every mission starts", TestEveryMissionStarts },
		{ "Dialogue flow", TestDialogueFlow },
		{ "One wave at a time", TestOneWaveAtATime },
		{ "Movement speed and fire rate", TestSpeedAndFireRate },
		{ "Same at any refresh rate", TestSameAtAnyRefreshRate },
		{ "Defeat and restart", TestDefeatAndRestart },
		{ "Limits and repeatability", TestInvariantsAndReplay },
		{ "Buying and upgrading", TestBuying },
		{ "Saving and loading", TestSaving },
		{ "Spread cannon", TestSpreadCannon },
		{ "Camera framing", TestCameraFraming },
		{ "Models", TestModels },
		{ "Barrel roll", TestBarrelRoll },
		{ "Scenery", TestScenery },
		{ "Opening film", TestOpening },
		{ "Enemies, bosses and hazards", TestFoes },
		{ "Specials", TestSpecials },
		{ "Balance", TestBalance },
		{ "Whole campaign", TestCampaign },
	};
	// Names after the data folder run only those tests. "-Name" leaves one out.
	const std::set<std::string> Asked(Arguments + std::min(Count, 2), Arguments + Count);
	const bool Only = !Asked.empty() && Asked.begin()->front() != '-';
	int Ran = 0;
	for (const auto& T : Tests)
	{
		if (Only ? !Asked.count(T.Name) : Asked.count(std::string("-") + T.Name) > 0)
		{
			continue;
		}
		++Ran;
		const int Before = Failures;
		std::printf("%s\n", T.Name);
		T.Test();
		std::printf("  %s\n", Failures == Before ? "ok" : "FAILED");
	}
	std::printf("\n%s (%d of %zu tests run)\n", Failures ? "TESTS FAILED" : "All passed", Ran, std::size(Tests));
	return Failures || Ran == 0 ? 1 : 0;
}
