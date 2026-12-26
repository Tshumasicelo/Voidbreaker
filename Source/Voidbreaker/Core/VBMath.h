// Small helpers shared by the mission rules.
#pragma once

#include "VBMission.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace vb
{
constexpr float DegreesToRadians = 3.14159265f / 180.f;
constexpr float SpawnMargin = 40.f;  // Enemies start this far above the field.
constexpr float RemoveMargin = 60.f; // Objects are removed this far outside it.

inline float Clamp(float Value, float Low, float High) { return std::min(High, std::max(Low, Value)); }
inline float CountDown(float Timer) { return std::max(0.f, Timer - StepSeconds); }

inline bool Touching(Vec2 A, float RadiusA, Vec2 B, float RadiusB)
{
	const float X = A.X - B.X, Y = A.Y - B.Y, R = RadiusA + RadiusB;
	return X * X + Y * Y < R * R;
}

// 0 degrees points up the field and positive angles turn to the right.
inline Vec2 Aim(float Degrees, float Speed)
{
	return { std::sin(Degrees * DegreesToRadians) * Speed, std::cos(Degrees * DegreesToRadians) * Speed };
}

// Angle for a shot that travels down the field, turned toward Target by at most Limit degrees.
inline float AimDown(Vec2 From, Vec2 Target, float Limit)
{
	const float Down = std::max(1.f, From.Y - Target.Y);
	const float Offset = std::atan2(Target.X - From.X, Down) / DegreesToRadians;
	return 180.f - Clamp(Offset, -Limit, Limit);
}

// Turns a velocity toward a target by at most Limit degrees, keeping its speed.
inline Vec2 Steer(Vec2 From, Vec2 Velocity, Vec2 Target, float Limit)
{
	constexpr float Pi = 180.f * DegreesToRadians;
	const float Speed = std::sqrt(Velocity.X * Velocity.X + Velocity.Y * Velocity.Y);
	const float Now = std::atan2(Velocity.X, Velocity.Y);
	float Turn = std::atan2(Target.X - From.X, Target.Y - From.Y) - Now;
	Turn = Turn > Pi ? Turn - 2.f * Pi : (Turn < -Pi ? Turn + 2.f * Pi : Turn);
	Turn = Clamp(Turn, -Limit * DegreesToRadians, Limit * DegreesToRadians);
	return Aim((Now + Turn) / DegreesToRadians, Speed);
}

template <typename T>
void EraseDead(std::vector<T>& Items)
{
	Items.erase(std::remove_if(Items.begin(), Items.end(), [](const T& Item) { return !Item.Alive; }), Items.end());
}
}
