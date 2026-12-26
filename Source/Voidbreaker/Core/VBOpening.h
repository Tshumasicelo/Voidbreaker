// The opening film: its timing, every object in every shot, and the light on its lettering.
//
// The camera never moves. It looks along +X from the origin, and the giants drift past it.
// The game and the preview both draw exactly what Shot() describes. Times are in seconds.
// The music in tools/make_audio.py is written against these times: one bar is four seconds.
#pragma once

#include "VBMeshes.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace vb
{
namespace Opening
{
constexpr float SkipAllowed = 3.f;    // On the first launch. After that it can be skipped at once.
constexpr float OrbitTo = 8.f;        // A small ship leaves one world for another.
constexpr float PassTo = 13.f;        // Something the size of a city slides by.
constexpr float SignalsTo = 18.f;     // Six red signals wake in the dark.
constexpr float FirstSignal = 13.9f, SignalGap = 0.55f;
constexpr int Signals = 6;
constexpr float BridgeFrom = 18.f, BridgeTo = 28.f; // Captain Aspect and Mrs. Michelle, one line every 2.5 s.
constexpr float LineSeconds = 2.5f;
constexpr float TitleFrom = 28.f, TitleTo = 36.f;
constexpr float LogoFrom = 40.f;      // A gate turns to face us, and in a flash it becomes the ring of the logo.
constexpr float End = 46.5f;
constexpr float LogoRing = 0.516f;    // The radius of the ring in the logo picture, in half screen heights.
constexpr float FieldOfView = 30.f;   // Up and down, in degrees. A long lens makes the giants look far and huge.

// Rises from 0 to 1 after From, and falls back to 0 before To.
constexpr float Show(float Time, float From, float To, float Fade = 0.6f)
{
	return std::max(0.f, std::min(1.f, std::min((Time - From) / Fade, (To - Time) / Fade)));
}

constexpr int Line(float Time) { return Time < BridgeFrom || Time >= BridgeTo ? -1 : static_cast<int>((Time - BridgeFrom) / LineSeconds); }

// The blue-white flash in which the logo appears.
inline float Flash(float Time) { return Time < LogoFrom - 0.12f ? 0.f : std::min(1.f, (Time - LogoFrom + 0.12f) / 0.12f) * std::exp(-std::max(0.f, Time - LogoFrom) * 2.6f); }

// Black at the start and end, and a moment of it between shots.
inline float Black(float Time)
{
	float Out = std::max(1.f - Time / 1.6f, 1.f - (End - Time) / 1.2f);
	for (const float Cut : { OrbitTo, PassTo, SignalsTo, BridgeTo, TitleTo })
	{
		Out = std::max(Out, 1.f - std::fabs(Time - Cut) / 0.35f);
	}
	return std::max(0.f, std::min(1.f, Out));
}

struct Placed
{
	EModel Model;
	Vec3 At;
	float Yaw = 0, Pitch = 0, Roll = 0; // Degrees, as in Unreal.
	float Size = 1;
};

struct Lamp // A soft red point of light.
{
	Vec3 At;
	float Size = 0;
};

struct Scene
{
	std::vector<Placed> Models;
	std::vector<Lamp> Lamps;
	Vec3 Sun{ 0, 1, -0.3f }; // The way the light travels.
	Colour SunColour;
	float SunLevel = 1, Fill = 0.1f, Stars = 0.1f; // Fill is light in the shadows.
	float Wave = 0; // A shockwave at the first model.
};

Scene Shot(float Time);

// ---- Lettering ----

struct Words
{
	const char* Text;
	float From, To;
	float Size;   // On a screen 720 high.
	float Across; // The middle of the words, down the screen from 0 to 1.
	float Spread; // Space between letters, as a part of the size. It grows slowly while the words are shown.
	bool Crossing; // Copper light crosses first and cold light answers. Otherwise only one soft light.
};

constexpr Words Cards[] = {
	{ "ASPECT STUDIOS PRESENTS", 2.6f, 7.4f, 20.f, 0.885f, 0.62f, false },
	{ "VOID BREAKER", TitleFrom + 0.2f, TitleTo - 0.1f, 62.f, 0.50f, 0.50f, true },
	{ "POWERED BY ASPECT STUDIOS", LogoFrom + 1.1f, End - 0.4f, 22.f, 0.885f, 0.62f, false },
};

// The space between letters at a time.
inline float Spread(const Words& Card, float Time) { return Card.Spread * (1.f + 0.035f * std::max(0.f, Time - Card.From)); }

// The colour of a letter. Part runs from 0 at the first letter to 1 at the last. Black is unlit.
Colour LetterLight(const Words& Card, float Time, float Part);

// How clearly the edge of an unlit letter can be seen, from 0 to 1.
float LetterEdge(const Words& Card, float Time);
}
}
