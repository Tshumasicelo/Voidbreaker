// Lets the phone app use the game's rules, models and opening film, which are the same C++ as in the Unreal project.
// Everything goes out as short JSON texts, except the models, which are read straight from memory.
#include "../Source/Voidbreaker/Core/VBMeshes.h"
#include "../Source/Voidbreaker/Core/VBOpening.h"
#include "../Source/Voidbreaker/Core/VBProfile.h"

#ifdef VB_TEST
#include "../tests/bot.h"
#endif

#include <emscripten/emscripten.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>

using namespace vb;

namespace
{
std::map<std::string, std::string> Files;
GameData Data;
std::unique_ptr<Profile> Save;
Mission Game;
bool bPlaying = false;
std::string Out, Problem;
std::vector<float> Points;

void Put(const char* Format, ...)
{
	char Text[512];
	va_list Args;
	va_start(Args, Format);
	const int Length = std::vsnprintf(Text, sizeof(Text), Format, Args);
	va_end(Args);
	Out.append(Text, static_cast<size_t>(std::min(Length, static_cast<int>(sizeof(Text)) - 1)));
}

void PutText(const std::string& Text)
{
	Out += '"';
	for (const char Letter : Text)
	{
		if (Letter == '"' || Letter == '\\') { Out += '\\'; }
		if (static_cast<unsigned char>(Letter) >= 32) { Out += Letter; }
	}
	Out += '"';
}

// Calls Write for each item, with commas between them.
template <typename List, typename F>
void PutList(const char* Name, const List& Items, F Write)
{
	Put("\"%s\":[", Name);
	bool bFirst = true;
	for (const auto& Item : Items)
	{
		if (!bFirst) { Out += ','; }
		bFirst = false;
		Write(Item);
	}
	Out += ']';
}

double D(float Value) { return static_cast<double>(Value); }
}

extern "C"
{
EMSCRIPTEN_KEEPALIVE void vb_file(const char* Name, const char* Text) { Files[Name] = Text; }

// Returns an empty text, or what went wrong.
EMSCRIPTEN_KEEPALIVE const char* vb_boot()
{
	Problem.clear();
	const bool bLoaded = Data.Load([](const std::string& Name, std::string& Text)
	{
		const auto Found = Files.find(Name);
		if (Found == Files.end()) { return false; }
		Text = Found->second;
		return true;
	}, Problem);
	if (bLoaded) { Save = std::make_unique<Profile>(Data); }
	return Problem.c_str();
}

EMSCRIPTEN_KEEPALIVE int vb_load(const char* Text) { return Save->Load(Text); }

EMSCRIPTEN_KEEPALIVE const char* vb_save()
{
	Out = Save->Save();
	return Out.c_str();
}

// Everything the hangar screens show.
EMSCRIPTEN_KEEPALIVE const char* vb_profile()
{
	Out = "{";
	Put("\"points\":%d,\"cleared\":%d,\"next\":%d,\"ship\":", Save->GetPoints(), Save->GetCleared(), Save->NextMission());
	PutText(Save->GetShip().Name);
	Out += ",\"weapon\":";
	PutText(Save->GetWeapon().Name);
	Out += ',';
	PutList("ships", Data.Ships, [](const ShipData& S)
	{
		const ShipData Now = Save->WithUpgrades(S);
		Put("{\"state\":%d,\"Damage\":%g,\"Hull\":%g,\"Shield\":%g,\"Speed\":%g,\"FireRate\":%g}", static_cast<int>(Save->CheckShip(S)), D(Now.Damage), D(Now.Hull), D(Now.Shield), D(Now.Speed), D(Now.FireRate));
	});
	Out += ',';
	PutList("weapons", Data.Weapons, [](const WeaponData& W) { Put("%d", static_cast<int>(Save->CheckWeapon(W))); });
	Out += ',';
	PutList("upgrades", Data.Upgrades, [](const UpgradeData& U) { Put("{\"state\":%d,\"level\":%d}", static_cast<int>(Save->CheckUpgrade(U)), Save->GetUpgradeLevel(U.Name)); });
	Out += ',';
	PutList("missions", Data.Missions, [](const MissionData& M) { Put("{\"open\":%d,\"best\":%d}", Save->CanPlay(M.Number), Save->GetBestScore(M.Number)); });
	Put(",\"set\":{\"AutoFire\":%d,\"LeftHanded\":%d,\"Music\":%d,\"Sounds\":%d,\"Smooth\":%d,\"SeenOpening\":%d}}",
		Save->AutoFire, Save->LeftHanded, Save->Music, Save->Sounds, Save->Smooth, Save->SeenOpening);
	return Out.c_str();
}

EMSCRIPTEN_KEEPALIVE int vb_act(const char* What, const char* Name)
{
	const std::string Kind = What, Item = Name;
	if (Kind == "BuyShip") { return Save->BuyShip(Item); }
	if (Kind == "BuyWeapon") { return Save->BuyWeapon(Item); }
	if (Kind == "BuyUpgrade") { return Save->BuyUpgrade(Item); }
	if (Kind == "SelectShip") { return Save->SelectShip(Item); }
	if (Kind == "SelectWeapon") { return Save->SelectWeapon(Item); }
	const std::map<std::string, bool Profile::*> Switches = { { "AutoFire", &Profile::AutoFire }, { "LeftHanded", &Profile::LeftHanded }, { "Music", &Profile::Music },
		{ "Sounds", &Profile::Sounds }, { "Smooth", &Profile::Smooth }, { "SeenOpening", &Profile::SeenOpening } };
	const auto Found = Switches.find(Item);
	if (Kind == "Switch" && Found != Switches.end())
	{
		(*Save).*(Found->second) = !((*Save).*(Found->second));
		return 1;
	}
	return 0;
}

EMSCRIPTEN_KEEPALIVE int vb_start(int Number, uint32_t Seed)
{
	Problem.clear();
	bPlaying = Save->CanPlay(Number) && Game.Start(Data, Number, Save->GetLoadout(), Number > Save->GetCleared(), Seed, Problem);
	return bPlaying;
}

EMSCRIPTEN_KEEPALIVE void vb_tick(float Seconds, float X, float Y, int Buttons)
{
	if (!bPlaying) { return; }
	Input In;
	In.Move = { X, Y };
	In.Fire = (Buttons & 1) || Save->AutoFire;
	In.Missile = Buttons & 2;
	In.Shield = Buttons & 4;
	In.Special = Buttons & 8;
	In.Roll = Buttons & 16;
	Game.Advance(Seconds, In);
}

EMSCRIPTEN_KEEPALIVE void vb_next() { Game.NextLine(); }
EMSCRIPTEN_KEEPALIVE void vb_skip() { Game.SkipDialogue(); }

// Pays out a finished mission. Call once.
EMSCRIPTEN_KEEPALIVE const char* vb_finish()
{
	const Payout P = Game.GetPayout();
	Save->Finish(Game);
	Out = "{";
	Put("\"won\":%d,\"mission\":%d,\"score\":%d,\"kills\":%d,\"bonus\":%d,\"clear\":%d,\"total\":%d}", Game.GetStage() == EStage::Victory, Game.GetMission().Number, Game.GetScore(),
		P.KillPoints, P.PerformanceBonus, P.ClearBonus, P.Total);
	return Out.c_str();
}

// Everything to draw now. Places are blended between the last two steps, so movement is smooth at any refresh rate.
EMSCRIPTEN_KEEPALIVE const char* vb_frame()
{
	const Player& P = Game.GetPlayer();
	const Boss& B = Game.GetBoss();
	const float A = Game.InterpolationAlpha();
	const auto Mix = [A](Vec2 From, Vec2 To) { return Vec2{ From.X + (To.X - From.X) * A, From.Y + (To.Y - From.Y) * A }; };
	const Vec2 At = Mix(P.Prev, P.Pos);
	const bool bTalk = Game.InDialogue();
	Out = "{";
	Put("\"st\":%d,\"p\":[%.1f,%.1f,%.1f,%.1f],\"h\":[%.1f,%.1f,%.1f,%.1f],\"ms\":%d,\"sp\":%.3f,\"sa\":%.2f,\"sd\":%.1f,\"sc\":%d,\"x\":%d,\"w\":%d,\"bk\":%.2f,\"ed\":%.1f,\"q\":%d,\"rl\":%.3f,\"rs\":%.0f,\"rc\":%.1f,",
		static_cast<int>(Game.GetStage()), D(At.X), D(At.Y), D(P.Velocity.X), D(P.Velocity.Y), D(P.Hull), D(P.MaxHull), D(P.Shield), D(P.MaxShield), P.Missiles, D(P.SpecialCharge),
		D(P.ShieldActive), D(P.ShieldCooldown), Game.GetScore(), Game.GetMultiplier(), Game.GetWave(), D(Game.GetBlackout()), D(Game.GetEdge()),
		P.Phased ? 2 : P.Cloaked ? 1 : P.Sieging ? 3 : 0, D(P.RollLeft), D(P.RollSide), D(P.RollCooldown));
	PutList("fx", P.EffectSeconds, [](float Seconds) { Put("%.1f", D(Seconds)); });
	if (B.Data && (B.Active || B.Dying || Game.InBossIntro() || Game.GetStage() == EStage::BossDefeat))
	{
		const Vec2 There = Mix(B.Prev, B.Pos);
		Put(",\"b\":{\"in\":%d,\"wreck\":%d,\"n\":", Game.InBossIntro(), B.Dying || Game.GetStage() == EStage::BossDefeat);
		PutText(B.Data->Name);
		Out += ",\"d\":";
		PutText(B.Data->DisplayName);
		Put(",\"x\":%.1f,\"y\":%.1f,\"hp\":%.3f,\"ph\":%d,\"dv\":%d,\"dx\":%.0f,\"dw\":%.0f,\"pl\":%d,", D(There.X), D(There.Y), D(B.Health / B.MaxHealth), B.Phase, static_cast<int>(B.Dive), D(B.DiveX),
			D(B.Data->HalfLength + B.Data->Radius), B.PullSeconds > 0.f);
		PutList("pt", B.Parts, [](const BossPart& Part) { Put("%.0f", D(Part.X)); });
		Out += ',';
		PutList("dc", B.Decoys, [](float Decoy) { Put("%.0f", D(Decoy)); });
		Out += '}';
	}
	const DialogueLine* Line = bTalk ? Game.CurrentLine() : Game.CombatLine();
	if (Line)
	{
		Put(",\"l\":[%d,", bTalk);
		PutText(Line->Speaker);
		Out += ',';
		PutText(Line->Text);
		Out += ']';
	}
	Out += ',';
	PutList("e", Game.GetEnemies(), [&](const Enemy& E)
	{
		const bool bInterceptor = Data.Enemies[static_cast<size_t>(E.Type)].Name == "Interceptor";
		const Vec2 There = Mix(E.Prev, E.Pos);
		const int What = bInterceptor && E.Step == 1 ? 1 : bInterceptor && E.Step == 2 ? 2 : E.Meal ? 3 : 0;
		const Vec2 More = What == 1 ? E.Spot : E.Velocity;
		Put("[%d,%.1f,%.1f,%.0f,%d,%d,%.0f,%.0f]", E.Type, D(There.X), D(There.Y), D(E.BaseX), E.Shielded, What, D(More.X), D(More.Y));
	});
	Out += ',';
	PutList("s", Game.GetBullets(), [&](const Bullet& Shot)
	{
		const Vec2 There = Mix(Shot.Prev, Shot.Pos);
		Put("[%d,%.1f,%.1f,%.0f,%.0f,%d]", static_cast<int>(Shot.Kind), D(There.X), D(There.Y), D(Shot.Velocity.X), D(Shot.Velocity.Y), Shot.Homing > 0.f);
	});
	Out += ',';
	PutList("t", Game.GetThings(), [&](const Thing& T)
	{
		const Vec2 There = Mix(T.Prev, T.Pos);
		Put("[%d,%.1f,%.1f,%.1f,%d,%.2f,%d]", static_cast<int>(T.Kind), D(There.X), D(There.Y), D(T.Radius), T.Active(), T.Warn > 0.f ? D(std::min(1.f, T.Age / T.Warn)) : 1., T.Id);
	});
	Out += ',';
	PutList("k", Game.GetPickups(), [&](const Pickup& K)
	{
		const Vec2 There = Mix(K.Prev, K.Pos);
		Put("[%d,%.1f,%.1f]", K.Type, D(There.X), D(There.Y));
	});
	Out += ',';
	PutList("v", Game.GetEvents(), [](const Event& E) { Put("[%d,%.1f,%.1f,%.0f]", static_cast<int>(E.Type), D(E.Pos.X), D(E.Pos.Y), D(E.Size)); });
	Out += '}';
	Game.ClearEvents();
	return Out.c_str();
}

// One moment of the opening film.
EMSCRIPTEN_KEEPALIVE const char* vb_film(float Time)
{
	const Opening::Scene S = Opening::Shot(Time);
	Out = "{";
	Put("\"b\":%.3f,\"fx\":%.3f,\"ln\":%d,\"sun\":[%g,%g,%g],\"sc\":[%g,%g,%g],\"sl\":%g,\"fl\":%g,\"st\":%g,\"wv\":%g,", D(Opening::Black(Time)), D(Opening::Flash(Time)), Opening::Line(Time),
		D(S.Sun.X), D(S.Sun.Y), D(S.Sun.Z), D(S.SunColour.R), D(S.SunColour.G), D(S.SunColour.B), D(S.SunLevel), D(S.Fill), D(S.Stars), D(S.Wave));
	PutList("m", S.Models, [](const Opening::Placed& M) { Put("[%d,%g,%g,%g,%g,%g,%g,%g]", static_cast<int>(M.Model), D(M.At.X), D(M.At.Y), D(M.At.Z), D(M.Yaw), D(M.Pitch), D(M.Roll), D(M.Size)); });
	Out += ',';
	PutList("l", S.Lamps, [](const Opening::Lamp& L) { Put("[%g,%g,%g,%g]", D(L.At.X), D(L.At.Y), D(L.At.Z), D(L.Size)); });
	Out += ",\"w\":[";
	bool bFirst = true;
	int Index = 0;
	for (const Opening::Words& Card : Opening::Cards)
	{
		if (Time >= Card.From && Time <= Card.To)
		{
			const int Letters = static_cast<int>(std::strlen(Card.Text));
			Put("%s{\"i\":%d,\"x\":\"%s\",\"s\":%g,\"y\":%g,\"g\":%.4f,\"e\":%.3f,\"c\":[", bFirst ? "" : ",", Index, Card.Text, D(Card.Size), D(Card.Across), D(Opening::Spread(Card, Time)), D(Opening::LetterEdge(Card, Time)));
			bFirst = false;
			for (int i = 0; i < Letters; ++i)
			{
				const Colour C = Opening::LetterLight(Card, Time, static_cast<float>(i) / static_cast<float>(Letters - 1));
				Put("%s[%d,%d,%d]", i ? "," : "", static_cast<int>(C.R * 255.f), static_cast<int>(C.G * 255.f), static_cast<int>(C.B * 255.f));
			}
			Out += "]}";
		}
		++Index;
	}
	Out += "]}";
	return Out.c_str();
}

// The film's cuts, so that sound and picture share them.
EMSCRIPTEN_KEEPALIVE const char* vb_film_times()
{
	using namespace Opening;
	Out = "{";
	Put("\"skip\":%g,\"orbit\":%g,\"signal\":%g,\"gap\":%g,\"signals\":%d,\"bridge\":%g,\"bridgeEnd\":%g,\"title\":%g,\"titleEnd\":%g,\"logo\":%g,\"end\":%g,\"fov\":%g}", D(SkipAllowed), D(OrbitTo),
		D(FirstSignal), D(SignalGap), Signals, D(BridgeFrom), D(BridgeTo), D(TitleFrom), D(TitleTo), D(LogoFrom), D(End), D(FieldOfView));
	return Out.c_str();
}

// Builds a model. Returns its parts as text. The points are at vb_points(): place, normal and texture place, eight numbers each.
EMSCRIPTEN_KEEPALIVE const char* vb_model(int Index)
{
	const Mesh Model = BuildModel(static_cast<EModel>(Index));
	Points.clear();
	Out = "[";
	size_t From = 0;
	for (size_t s = 0; s < Model.size(); ++s)
	{
		const MeshSection& Part = Model[s];
		const size_t Count = Part.Positions.size();
		Put("%s{\"s\":%d,\"c\":[%g,%g,%g],\"o\":%zu,\"n\":%zu}", s ? "," : "", static_cast<int>(Part.Surface), D(Part.Tint.R), D(Part.Tint.G), D(Part.Tint.B), From, Count);
		for (size_t i = 0; i < Count; ++i)
		{
			// The app's axes: right, up and back.
			const Vec3 &At = Part.Positions[i], &N = Part.Normals[i];
			Points.insert(Points.end(), { At.Y, At.Z, -At.X, N.Y, N.Z, -N.X, Part.U[i], Part.V[i] });
		}
		From += Count;
	}
	Out += ']';
	return Out.c_str();
}

EMSCRIPTEN_KEEPALIVE const float* vb_points() { return Points.data(); }

#ifdef VB_TEST
// Only in the test build: a computer player, and a save with everything open.
EMSCRIPTEN_KEEPALIVE void vb_bot(float Seconds, int Boss)
{
	static Bot Player;
	for (float Time = 0; Time < Seconds && !Game.Finished(); Time += StepSeconds)
	{
		if (Game.InDialogue())
		{
			// Stop where the boss talks, or where its fight has gone on for a while.
			if (Boss == 1 && Game.GetStage() == EStage::BossIntro) { return; }
			Game.SkipDialogue();
			continue;
		}
		if (Boss == 2 && Game.GetStage() == EStage::MiniFight && Game.GetBoss().Health < Game.GetBoss().MaxHealth * 0.7f) { return; }
		if (Boss == 3 && Game.GetStage() == EStage::BossFight && Game.GetBoss().Health < Game.GetBoss().MaxHealth * 0.6f) { return; }
		Game.Advance(StepSeconds, Player.Think(Game));
	}
	Game.ClearEvents();
}

EMSCRIPTEN_KEEPALIVE int vb_open_all()
{
	const size_t Ship[] = { 0, 0, 0, 1, 2, 2 }; // The usual ship for each mission.
	for (int Number = 1; Number <= 6; ++Number)
	{
		for (uint32_t Try = 1; Save->GetCleared() < Number && Try < 12; ++Try)
		{
			std::string Error;
			Bot Player;
			Loadout Gear{ Data.Ships[Ship[Number - 1]], Data.Weapons[0] };
			Gear.Ship.Damage *= 1.5f;
			Game.Start(Data, Number, Gear, true, Try, Error);
			for (int i = 0; i < 60 * 900 && !Game.Finished(); ++i)
			{
				if (Game.InDialogue()) { Game.SkipDialogue(); } else { Game.Advance(StepSeconds, Player.Think(Game)); }
				Game.ClearEvents();
			}
			Save->Finish(Game);
		}
		for (const ShipData& S : Data.Ships) { if (Save->BuyShip(S.Name)) { Save->SelectShip(S.Name); } }
	}
	return Save->GetCleared();
}
#endif
}
