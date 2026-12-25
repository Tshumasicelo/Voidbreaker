// The timing of the opening film, shared by the 3D scene and the text over it. Times are in seconds.
#pragma once

#include <algorithm>

namespace vb
{
namespace Opening
{
constexpr float SkipAllowed = 3.f;   // On the first launch. After that it can be skipped at once.
constexpr float FirstSignal = 1.6f;  // Six red signals, one after another.
constexpr float SignalGap = 0.8f;
constexpr int Signals = 6;
constexpr float FleetFrom = 6.2f, FleetTo = 11.5f;   // The commanders pass as dark shapes.
constexpr float BridgeFrom = 11.5f, BridgeTo = 21.5f; // Captain Aspect and Mrs. Michelle, one line every 2.5 s.
constexpr float LineSeconds = 2.5f;
constexpr float FlyByFrom = 21.5f, FlyByTo = 24.f;   // The Void Breaker launches.
constexpr float TitleFrom = 24.f, StudioFrom = 27.f, End = 31.5f;

// Rises from 0 to 1 after From, and falls back to 0 before To.
constexpr float Show(float Time, float From, float To, float Fade = 0.6f)
{
	return std::max(0.f, std::min(1.f, std::min((Time - From) / Fade, (To - Time) / Fade)));
}

constexpr int Line(float Time) { return Time < BridgeFrom || Time >= BridgeTo ? -1 : static_cast<int>((Time - BridgeFrom) / LineSeconds); }
}
}
