// Works out a tilted top-down camera that always shows the whole field, on any screen shape.
#pragma once

#include <algorithm>
#include <cmath>

namespace vb
{
struct CameraView
{
	float Height = 0;     // Above the field.
	float Back = 0;       // Behind the centre of the field, toward the player.
	float PitchDown = 0;  // Degrees. 90 looks straight down.
	float FieldOfView = 0; // Horizontal, in degrees.
};

inline CameraView FitCamera(float HalfWidth, float HalfHeight, float Aspect, float TiltDegrees, float Distance)
{
	constexpr float ToRadians = 3.14159265f / 180.f;
	const float Tilt = TiltDegrees * ToRadians;
	CameraView View;
	View.Height = Distance * std::cos(Tilt);
	View.Back = Distance * std::sin(Tilt);
	View.PitchDown = 90.f - TiltDegrees;

	// The near corners are the widest on screen. The near and far edges set the height.
	const auto Project = [&](float X, float Y)
	{
		const float Depth = Distance + Y * std::sin(Tilt);
		return std::max(std::fabs(X) / Depth, Aspect * std::fabs(Y) * std::cos(Tilt) / Depth);
	};
	const float Needed = std::max(Project(HalfWidth, -HalfHeight), Project(HalfWidth, HalfHeight));
	View.FieldOfView = 2.f * std::atan(Needed) / ToRadians;
	return View;
}
}
