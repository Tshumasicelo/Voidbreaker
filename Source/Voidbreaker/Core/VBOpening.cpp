#include "VBOpening.h"

namespace vb
{
namespace Opening
{
namespace
{
constexpr float Tall = 0.26795f; // Half the height of the view, at a distance of one.

float Ease(float Value)
{
	const float T = std::max(0.f, std::min(1.f, Value));
	return T * T * (3 - 2 * T);
}

float Mix(float A, float B, float T) { return A + (B - A) * T; }

// A place on the screen, at a distance. Right and Up are measured in half screen heights, so every screen shape shows the same picture.
Vec3 On(float Right, float Up, float Distance) { return { Distance, Right * Tall * Distance, Up * Tall * Distance }; }

// The scale that makes a ball of radius 10 look Radius half screen heights wide.
float Ball(float Radius, float Distance) { return Radius * Tall * Distance / 10.f; }

float Glow(float Value, float Middle, float Width)
{
	const float X = (Value - Middle) / Width;
	return std::exp(-X * X);
}
}

Scene Shot(float Time)
{
	Scene S;
	if (Time < OrbitTo)
	{
		// A white edge of a world falls away. A ship climbs from it, and a red giant sinks into view, far larger than it should be.
		const float T = Time / OrbitTo, Leave = Ease(T * 1.15f);
		const float Climb = 1.f - std::pow(1.f - T, 3.f);
		const float Far = 230.f * std::pow(28.f, Climb);
		S.Models.push_back({ EModel::Vanguard, On(Mix(-0.12f, 0.02f, Climb), Mix(-0.78f, -0.16f, Ease(T * 1.5f)), Far), 4.f - 10.f * T, Mix(58.f, 16.f, Ease(T * 1.3f)), Mix(-14.f, 24.f, Ease(T)), 1.f });
		S.Models.push_back({ EModel::Planet, On(Mix(1.35f, 3.6f, Leave), Mix(-2.45f, -5.9f, Leave), 9000.f), 40.f + Time * 0.8f, 0.f, 24.f, Ball(3.1f, 9000.f) });
		S.Models.push_back({ EModel::PlanetRed, On(Mix(0.42f, 0.30f, T), Mix(3.1f, 0.50f, 1.f - std::pow(1.f - T, 2.4f)), 16000.f), 200.f + Time * 1.2f, 0.f, -18.f, Ball(1.02f, 16000.f) });
		S.Models.push_back({ EModel::Boulder, On(-1.05f, Mix(1.9f, 0.62f, 1.f - std::pow(1.f - T, 2.f)), 15000.f), Time * 3.f, 20.f, 0.f, Ball(0.035f, 15000.f) });
		S.Sun = { 0.45f, 0.62f, -0.62f };
		S.SunLevel = 1.25f;
		S.Fill = 0.10f;
		S.Stars = 0.10f;
		S.Wave = 0.55f * Show(Time, 1.0f, 2.3f, 0.5f);
	}
	else if (Time < PassTo)
	{
		// The flagship, so close that it never fits the frame. A cold world sets behind its back.
		const float T = (Time - OrbitTo) / (PassTo - OrbitTo);
		S.Models.push_back({ EModel::Dreadnought, On(Mix(1.55f, -4.6f, T), -0.42f, 420.f), 90.f, 0.f, -9.f, 1.25f });
		S.Models.push_back({ EModel::PlanetTeal, On(Mix(-0.62f, -0.95f, T), Mix(0.36f, 0.12f, T), 15000.f), 120.f + Time, 0.f, 14.f, Ball(0.72f, 15000.f) });
		S.Sun = { 0.35f, -0.45f, -0.82f };
		S.SunColour = { 0.80f, 0.92f, 1.f };
		S.SunLevel = 1.0f;
		S.Fill = 0.10f;
		S.Stars = 0.07f;
	}
	else if (Time < SignalsTo)
	{
		// A mountain of rock turns in the dark, home rises below, and one by one the commanders are seen.
		const float T = (Time - PassTo) / (SignalsTo - PassTo);
		S.Models.push_back({ EModel::Boulder, On(Mix(1.75f, -0.95f, T), Mix(-0.02f, 0.10f, T), 900.f), 30.f + Time * 7.f, Time * 4.f, 12.f, Ball(0.60f, 900.f) });
		S.Models.push_back({ EModel::Planet, On(Mix(3.2f, 2.25f, T), Mix(-3.4f, -2.25f, T), 9000.f), 90.f + Time, 0.f, 24.f, Ball(2.1f, 9000.f) });
		S.Sun = { -0.18f, -0.82f, -0.42f };
		S.SunColour = { 0.86f, 0.93f, 1.f };
		S.SunLevel = 1.5f;
		S.Fill = 0.07f;
		S.Stars = 0.08f;
		for (int i = 0; i < Signals; ++i)
		{
			const float Since = Time - FirstSignal - static_cast<float>(i) * SignalGap;
			if (Since > 0.f)
			{
				// Each one lands with a flash and then beats slowly.
				const float Size = 0.075f + 0.34f * std::exp(-Since * 5.f) + 0.018f * std::sin(Since * 4.f), I = static_cast<float>(i);
				S.Lamps.push_back({ On(-1.25f + 0.5f * I, 0.62f + 0.16f * std::sin(I * 2.1f), 4000.f), Size * Tall * 4000.f });
			}
		}
	}
	else if (Time >= LogoFrom)
	{
		S.Stars = 0.09f; // The logo is a picture that covers the screen.
		S.Fill = 0.f;
	}
	else if (Time >= TitleTo)
	{
		// The first of the gates. It turns edge-on and vanishes, catches the light again, and stops face to face with us.
		const float T = (Time - TitleTo) / (LogoFrom - TitleTo), Turn = Mix(118.f, 0.f, Ease(T * 0.95f + 0.05f));
		S.Models.push_back({ EModel::Gate, On(0.f, 0.f, 2600.f), Turn, 90.f, 0.f, LogoRing * Tall * 2600.f / 285.f });
		// Copper first, then cold, as on the title.
		const float Cold = Ease((T - 0.40f) / 0.25f);
		S.Sun = { 0.72f, 0.62f, -0.30f };
		S.SunColour = { Mix(1.f, 0.78f, Cold), Mix(0.44f, 0.93f, Cold), Mix(0.18f, 1.f, Cold) };
		S.SunLevel = Mix(2.6f, 1.7f, Cold);
		S.Fill = 0.06f;
		S.Stars = 0.09f;
	}
	else
	{
		S.Stars = 0.09f; // Only stars behind the title. The bridge has its own picture.
		S.Fill = 0.f;
	}
	return S;
}

Colour LetterLight(const Words& Card, float Time, float Part)
{
	const float Since = Time - Card.From, Left = Card.To - Time;
	if (Since < 0.f || Left < 0.f)
	{
		return { 0, 0, 0 };
	}
	const float Out = std::min(1.f, Left / 0.8f);
	if (!Card.Crossing)
	{
		const float Middle = Mix(2.0f, 0.5f, Ease(Since / 2.4f)), Light = Glow(Part, Middle, 1.1f) * Out;
		return { 0.86f * Light, 0.90f * Light, 0.94f * Light };
	}
	// Copper comes in from the right, crosses and leaves. Cold light follows it and stays.
	const float Warm = Glow(Part, Mix(1.7f, -0.9f, Since / 2.9f), 0.55f) * (Since < 2.9f ? 1.f : 0.f);
	const float Front = Mix(1.55f, -0.45f, Ease((Since - 2.7f) / 3.1f)), Cold = std::max(0.f, std::min(1.f, (Part - Front) / 0.6f)) * Out;
	return { std::min(1.f, 1.00f * Warm + 0.90f * Cold), std::min(1.f, 0.66f * Warm + 0.98f * Cold), std::min(1.f, 0.44f * Warm + 0.97f * Cold) };
}

float LetterEdge(const Words& Card, float Time)
{
	return Card.Crossing ? 0.62f * Show(Time, Card.From + 0.4f, Card.To, 0.8f) : 0.f;
}
}
}
