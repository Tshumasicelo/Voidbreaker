// The combat camera: behind and above the ship, as in the combat reference.
//
// It follows the ship, so the ship is large and close while the far side of the field stays in view.
#pragma once

#include "VBMission.h"

#include <algorithm>
#include <cmath>

namespace vb
{
struct CameraView
{
	float X = 0, Y = 0, Height = 0; // Mission X and Y, and height above the field.
	float PitchDown = 0;            // Degrees. 90 looks straight down.
	float FieldOfView = 0;          // Horizontal, in degrees.
};

struct ScreenPoint
{
	float X = 0, Y = 0; // From -1 to 1, with up positive.
	float Depth = 0;
};

inline CameraView FollowCamera(Vec2 Ship, const CombatData& Combat, float Aspect)
{
	CameraView View;
	View.X = Ship.X * 0.92f; // Keeps the ship clear of the thumb controls.
	// Follow less when the ship moves forward, so moving forward is visible on screen.
	const float Home = -Combat.FieldHalfHeight * 0.6f;
	View.Y = Home - 330.f + (Ship.Y - Home) * 0.55f;
	View.Height = 300.f;
	View.PitchDown = 27.f;
	// Keep the same height of view on every screen shape. Wider screens see more at the sides.
	constexpr float ToRadians = 3.14159265f / 180.f;
	View.FieldOfView = 2.f * std::atan(std::tan(24.f * ToRadians) * std::min(2.4f, std::max(1.3f, Aspect))) / ToRadians;
	return View;
}

inline ScreenPoint Project(const CameraView& View, float X, float Y, float Height, float Aspect)
{
	constexpr float ToRadians = 3.14159265f / 180.f;
	const float Pitch = View.PitchDown * ToRadians, Tan = std::tan(View.FieldOfView * 0.5f * ToRadians);
	const float Forward = Y - View.Y, Down = View.Height - Height;
	ScreenPoint Out;
	Out.Depth = Forward * std::cos(Pitch) + Down * std::sin(Pitch);
	const float Up = Forward * std::sin(Pitch) - Down * std::cos(Pitch), Scale = 1.f / std::max(1.f, Out.Depth) / Tan;
	Out.X = (X - View.X) * Scale;
	Out.Y = Up * Scale * Aspect;
	return Out;
}
}
