// Low-poly ships built in code, so the game has models before any art is imported.
//
// Uses Unreal's axes: X forward, Y right, Z up, with Unreal's triangle winding.
#pragma once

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

// One colour of a model. Every three positions make a flat-shaded triangle.
struct MeshSection
{
	Colour Tint;
	std::vector<Vec3> Positions, Normals;
};

using Mesh = std::vector<MeshSection>;

enum class EModel { Vanguard, Scout, Fighter, Bulwark, Varkon, Asteroid, Planet, Stars, Backdrop, Count };

// The star field repeats after this distance along X, so two copies can scroll forever.
constexpr float StarFieldLength = 2400.f;

Mesh BuildModel(EModel Model);
}
