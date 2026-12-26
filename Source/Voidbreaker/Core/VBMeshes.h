// The 3D models, built in code and textured with the images in Content/Art.
//
// Uses Unreal's axes: X forward, Y right, Z up, with Unreal's triangle winding.
#pragma once

#include <cstdint>
#include <vector>

namespace vb
{
struct Vec3
{
	float X = 0, Y = 0, Z = 0;
};

struct Colour
{
	float R = 1, G = 1, B = 1; // Linear.
};

enum class ESurface : uint8_t
{
	Hull,  // Painted metal panels.
	Alien, // Dark metal panels with small lights.
	Glass,
	Glow,  // Solid light, such as an engine core.
	Flame, // See-through light that fades from V = 0 to V = 1.
	Sky,
	Planet,
	Rock,
	Land,  // Ground that fades into haze with distance.
	Room,  // Windows with a lit room behind each one. One unit of U and V is one room.
	Ray,   // Soft light: strongest at U = 0.5, fading from V = 0 to V = 1.
};

// The part of a model that shares one surface and colour. Every three points make a triangle.
struct MeshSection
{
	ESurface Surface = ESurface::Hull;
	Colour Tint;
	std::vector<Vec3> Positions, Normals;
	std::vector<float> U, V;
};

using Mesh = std::vector<MeshSection>;

enum class EModel
{
	Vanguard, Phantom, Nova, Eclipse, Aetherion, // In the same order as the ship tiers.
	Scout, Fighter, Bulwark, Drone, Interceptor, CyberTrooper, Sentinel, Praetorian, // In the same order as enemies.json.
	Dreadnought, CinderWarden, Drakthul, Nyxara, FoundryColossus, Kraevon, MawHerald, Zerath, Xerathion,
	ArmourPlate, Turret, Crystal, // Boss parts.
	Missile, Beam, Asteroid, Wreck, Pod, Crusher,
	Gantry, Spire, Gate, Ridge, Habitat, Rays, // Scenery.
	Shock, // The wave in front of something very fast.
	Planet, PlanetRed, PlanetTeal, Boulder, Sky, Hangar,
	Count
};

constexpr float RidgeLength = 1920.f; // The canyon repeats after this distance.
constexpr float RoomWidth = 48.f, RoomHeight = 32.f; // Behind the windows. Rooms are as deep as they are wide.

Mesh BuildModel(EModel Model);
}
