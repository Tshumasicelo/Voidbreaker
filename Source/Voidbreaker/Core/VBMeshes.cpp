#include "VBMeshes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace vb
{
namespace
{
constexpr float Tau = 6.2831853f;

Vec3 Sub(Vec3 A, Vec3 B) { return { A.X - B.X, A.Y - B.Y, A.Z - B.Z }; }
Vec3 Cross(Vec3 A, Vec3 B) { return { A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X }; }
float Dot(Vec3 A, Vec3 B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }

Colour Hex(uint32_t Value)
{
	const auto Channel = [&](int Shift)
	{
		const float S = static_cast<float>((Value >> Shift) & 0xFFu) / 255.f;
		return S <= 0.04045f ? S / 12.92f : std::pow((S + 0.055f) / 1.055f, 2.4f);
	};
	return { Channel(16), Channel(8), Channel(0) };
}

// A ring of a hull, listed from tail to nose: where it is along the ship, and its half width, half height and centre height.
struct Ring
{
	float X, HalfWidth, HalfHeight, Z;
};

struct Corner2
{
	float A, B;
};

class Builder
{
public:
	Mesh Out;

	void Use(uint32_t Tint) { Out.push_back({ Hex(Tint), {}, {} }); }

	// Adds a triangle facing away from Inside.
	void Triangle(Vec3 A, Vec3 B, Vec3 C, Vec3 Inside)
	{
		Vec3 N = Cross(Sub(B, A), Sub(C, A));
		const float Length = std::sqrt(Dot(N, N));
		if (Length < 1e-4f)
		{
			return;
		}
		N = { N.X / Length, N.Y / Length, N.Z / Length };
		if (Dot(N, Sub(A, Inside)) < 0.f)
		{
			N = { -N.X, -N.Y, -N.Z };
		}
		else
		{
			// Unreal's visible side is the one the cross product points away from.
			std::swap(B, C);
		}
		MeshSection& Section = Out.back();
		Section.Positions.insert(Section.Positions.end(), { A, B, C });
		Section.Normals.insert(Section.Normals.end(), { N, N, N });
	}

	void Quad(Vec3 A, Vec3 B, Vec3 C, Vec3 D, Vec3 Inside)
	{
		Triangle(A, B, C, Inside);
		Triangle(A, C, D, Inside);
	}

	// A convex solid with matching top and bottom outlines.
	void Prism(const std::vector<Vec3>& Bottom, const std::vector<Vec3>& Top)
	{
		Vec3 Middle;
		const size_t Count = Bottom.size();
		for (size_t i = 0; i < Count; ++i)
		{
			Middle.X += Bottom[i].X + Top[i].X;
			Middle.Y += Bottom[i].Y + Top[i].Y;
			Middle.Z += Bottom[i].Z + Top[i].Z;
		}
		const float Scale = 0.5f / static_cast<float>(Count);
		Middle = { Middle.X * Scale, Middle.Y * Scale, Middle.Z * Scale };
		for (size_t i = 0; i < Count; ++i)
		{
			const size_t Next = (i + 1) % Count;
			Quad(Bottom[i], Bottom[Next], Top[Next], Top[i], Middle);
			if (i > 0 && Next != 0)
			{
				Triangle(Top[0], Top[i], Top[Next], Middle);
				Triangle(Bottom[0], Bottom[i], Bottom[Next], Middle);
			}
		}
	}

	void Hull(const std::vector<Ring>& Rings, int Sides, float Y = 0.f)
	{
		const auto Point = [&](const Ring& R, int Side)
		{
			const float Angle = (static_cast<float>(Side) + 0.5f) * Tau / static_cast<float>(Sides);
			return Vec3{ R.X, Y + std::cos(Angle) * R.HalfWidth, R.Z + std::sin(Angle) * R.HalfHeight };
		};
		for (size_t i = 0; i + 1 < Rings.size(); ++i)
		{
			const Ring &A = Rings[i], &B = Rings[i + 1];
			const Vec3 Inside{ (A.X + B.X) * 0.5f, Y, (A.Z + B.Z) * 0.5f };
			for (int Side = 0; Side < Sides; ++Side)
			{
				Quad(Point(A, Side), Point(A, Side + 1), Point(B, Side + 1), Point(B, Side), Inside);
			}
		}
		for (const bool Front : { false, true })
		{
			const Ring& R = Front ? Rings.back() : Rings.front();
			const float Toward = Front ? -1.f : 1.f;
			for (int Side = 0; Side < Sides; ++Side)
			{
				Triangle({ R.X, Y, R.Z }, Point(R, Side), Point(R, Side + 1), { R.X + Toward * 10.f, Y, R.Z });
			}
		}
	}

	void Box(Vec3 Centre, Vec3 Half)
	{
		std::vector<Vec3> Bottom, Top;
		for (const Corner2 Corner : { Corner2{ -1, -1 }, Corner2{ 1, -1 }, Corner2{ 1, 1 }, Corner2{ -1, 1 } })
		{
			Bottom.push_back({ Centre.X + Corner.A * Half.X, Centre.Y + Corner.B * Half.Y, Centre.Z - Half.Z });
			Top.push_back({ Centre.X + Corner.A * Half.X, Centre.Y + Corner.B * Half.Y, Centre.Z + Half.Z });
		}
		Prism(Bottom, Top);
	}

	void Boxes(Vec3 Centre, Vec3 Half)
	{
		Box(Centre, Half);
		Box({ Centre.X, -Centre.Y, Centre.Z }, Half);
	}

	// A mirrored pair of flat panels. Points are (X, Y, Z) on the right side, in order around the outline.
	void Wings(const std::vector<Vec3>& Outline, float Thickness)
	{
		for (const float Side : { 1.f, -1.f })
		{
			std::vector<Vec3> Bottom, Top;
			for (const Vec3& P : Outline)
			{
				Bottom.push_back({ P.X, P.Y * Side, P.Z - Thickness * 0.5f });
				Top.push_back({ P.X, P.Y * Side, P.Z + Thickness * 0.5f });
			}
			Prism(Bottom, Top);
		}
	}

	// A mirrored pair of upright fins. The outline is seen from the side as (X, Z), leaning outward by Lean.
	void Fins(float Y, float Lean, const std::vector<Vec3>& Outline, float Thickness)
	{
		for (const float Side : { 1.f, -1.f })
		{
			std::vector<Vec3> Inner, Outer;
			for (const Vec3& P : Outline)
			{
				const float At = Y + P.Z * Lean;
				Inner.push_back({ P.X, (At - Thickness * 0.5f) * Side, P.Z });
				Outer.push_back({ P.X, (At + Thickness * 0.5f) * Side, P.Z });
			}
			Prism(Inner, Outer);
		}
	}

	void Hulls(float Y, const std::vector<Ring>& Rings, int Sides)
	{
		Hull(Rings, Sides, Y);
		Hull(Rings, Sides, -Y);
	}

	void Ball(float Radius, int Slices, int Stacks, float Roughness)
	{
		const auto Point = [&](int Slice, int Stack)
		{
			const int Wrapped = Slice % Slices;
			const float Around = static_cast<float>(Wrapped) * Tau / static_cast<float>(Slices);
			const float Up = static_cast<float>(Stack) * Tau * 0.5f / static_cast<float>(Stacks);
			const bool Pole = Stack == 0 || Stack == Stacks;
			const float Noise = Pole ? 0.f : std::sin(static_cast<float>(Wrapped * 7 + Stack * 13) * 2.4f);
			const float R = Radius * (1.f + Roughness * Noise);
			return Vec3{ std::sin(Up) * std::cos(Around) * R, std::sin(Up) * std::sin(Around) * R, std::cos(Up) * R };
		};
		for (int Slice = 0; Slice < Slices; ++Slice)
		{
			for (int Stack = 0; Stack < Stacks; ++Stack)
			{
				Quad(Point(Slice, Stack), Point(Slice + 1, Stack), Point(Slice + 1, Stack + 1), Point(Slice, Stack + 1), {});
			}
		}
	}
};

// Hangar 01: clean white jet with swept wings, twin fins and cyan lights.
void Vanguard(Builder& B)
{
	B.Use(0xE4EBF0);
	B.Hull({ { -24, 7, 5, 0 }, { -10, 9, 7, 0 }, { 10, 7, 6, 0 }, { 26, 3.5f, 3, -1 }, { 42, 0.6f, 0.6f, -2 } }, 8);
	B.Wings({ { 10, 6, 0 }, { -14, 34, -1 }, { -22, 34, -1 }, { -18, 6, 0 } }, 2.f);
	B.Use(0xA9B8C4);
	B.Hulls(9, { { -27, 4.2f, 4.2f, 1 }, { -8, 5, 5, 1 }, { 4, 3, 3.6f, 1 } }, 8);
	B.Fins(9, 0.45f, { { -26, 0, 20 }, { -20, 0, 20 }, { -8, 0, 4 }, { -24, 0, 4 } }, 1.4f);
	B.Use(0x2B3440);
	B.Boxes({ 0, 22, -2.5f }, { 11, 1.4f, 1.4f });
	B.Boxes({ -12, 34, -1 }, { 9, 1.2f, 1.2f });
	B.Use(0x12384A);
	B.Hull({ { 0, 3.4f, 2, 6 }, { 8, 3.6f, 4, 5.5f }, { 18, 2.2f, 2.6f, 3.2f }, { 24, 0.4f, 0.4f, 1.6f } }, 8);
	B.Use(0x45E0FF);
	B.Hulls(9, { { -28.5f, 3, 3, 1 }, { -27, 3.2f, 3.2f, 1 } }, 8);
	B.Wings({ { 9.5f, 7, 1.2f }, { -13.5f, 33, 0.2f }, { -15, 33, 0.2f }, { 6.5f, 7, 1.2f } }, 0.8f);
}

// The original yellow scout: a small dart.
void Scout(Builder& B)
{
	B.Use(0x4A3B22);
	B.Hull({ { -12, 5, 3.5f, 0 }, { 2, 6, 4.5f, 0 }, { 18, 0.5f, 0.5f, -1 } }, 6);
	B.Use(0xFFAA00);
	B.Wings({ { 4, 4, 0 }, { 10, 17, 1 }, { 2, 18, 1 }, { -10, 5, 0 } }, 1.8f);
	B.Box({ -3, 0, 5 }, { 7, 1.2f, 2 });
	B.Use(0xFFF0B0);
	B.Hull({ { 3, 2, 1.2f, 3.4f }, { 9, 1.2f, 1, 2.2f } }, 6);
	B.Use(0xFF5530);
	B.Hull({ { -14, 2.6f, 2, 0 }, { -12, 3, 2.4f, 0 } }, 6);
}

// The original orange fighter: forward-swept wings and two guns.
void Fighter(Builder& B)
{
	B.Use(0x3D3036);
	B.Hull({ { -18, 6, 5, 0 }, { -4, 8, 6, 0 }, { 12, 5, 4, 0 }, { 24, 1, 1, -1 } }, 8);
	B.Use(0xFF6600);
	B.Wings({ { -2, 6, 0 }, { 12, 24, 2 }, { 4, 26, 2 }, { -16, 7, 0 } }, 2.f);
	B.Fins(6, 0.3f, { { -20, 0, 14 }, { -14, 0, 14 }, { -4, 0, 4 }, { -16, 0, 4 } }, 1.4f);
	B.Use(0x231B20);
	B.Boxes({ 12, 25, 2 }, { 12, 1.5f, 1.5f });
	B.Use(0xFFD9A0);
	B.Hull({ { 0, 3, 2, 5 }, { 7, 3, 2.4f, 4.4f }, { 15, 0.6f, 0.6f, 2 } }, 6);
	B.Use(0xFF4030);
	B.Hulls(4, { { -20, 2.4f, 2.4f, 0 }, { -18, 2.8f, 2.8f, 0 } }, 6);
}

// The original red heavy: a slab of armour plates.
void Bulwark(Builder& B)
{
	B.Use(0x3B2A30);
	B.Hull({ { -24, 12, 8, 0 }, { -8, 18, 11, 0 }, { 14, 16, 9, 0 }, { 22, 9, 5, 0 } }, 8);
	B.Use(0xD01F3C);
	B.Wings({ { 24, 10, 1 }, { 20, 24, 1 }, { -4, 31, 1 }, { -20, 27, 1 }, { -14, 12, 1 } }, 9.f);
	B.Box({ -2, 0, 11 }, { 13, 7, 3 });
	B.Use(0x1C1519);
	B.Boxes({ 24, 17, -2 }, { 9, 2.6f, 2.6f });
	B.Boxes({ -20, 9, 8 }, { 5, 3, 4 });
	B.Use(0xFF8FA6);
	B.Box({ 12, 0, 9 }, { 2, 6, 1.4f });
	B.Boxes({ -4, 21, 6 }, { 7, 1, 0.8f });
	B.Use(0xFF5530);
	B.Hulls(7, { { -26.5f, 4, 4, 0 }, { -24, 4.4f, 4.4f, 0 } }, 8);
}

// Varkon's scarred raider cruiser: dark hull, salvaged orange plates that do not match left to right.
void Varkon(Builder& B)
{
	B.Use(0x343A42);
	B.Hull({ { -96, 26, 20, 0 }, { -50, 36, 26, 0 }, { 20, 32, 24, 0 }, { 66, 18, 14, -2 }, { 104, 4, 5, -4 } }, 10);
	B.Wings({ { 34, 26, 0 }, { 6, 92, -4 }, { -44, 104, -4 }, { -70, 92, -4 }, { -60, 28, 0 } }, 9.f);
	B.Use(0x59626D);
	B.Hulls(62, { { -84, 13, 13, 2 }, { -40, 16, 16, 2 }, { 18, 11, 11, 0 }, { 40, 5, 5, -2 } }, 8);
	B.Fins(40, 0.5f, { { -92, 0, 62 }, { -74, 0, 60 }, { -34, 0, 16 }, { -78, 0, 14 } }, 5.f);
	B.Use(0xD9691E);
	B.Box({ -8, 22, 24 }, { 26, 10, 4 });
	B.Box({ -46, -20, 26 }, { 18, 13, 4 });
	B.Box({ 40, -10, 18 }, { 16, 8, 4 });
	B.Wings({ { 8, 88, 3 }, { -4, 96, 3 }, { -42, 102, 3 }, { -40, 84, 3 } }, 4.f);
	B.Use(0x1B1E23);
	B.Boxes({ 44, 62, -4 }, { 26, 4, 4 });
	B.Box({ 98, 0, -8 }, { 22, 5, 5 });
	B.Boxes({ 20, 84, -4 }, { 20, 3, 3 });
	B.Use(0xF2B84A);
	B.Box({ -30, 0, 32 }, { 14, 8, 9 });
	B.Use(0xFF4326);
	B.Hull({ { -100, 18, 14, 0 }, { -96, 20, 16, 0 }, }, 10);
	B.Hulls(62, { { -88, 9, 9, 2 }, { -84, 10, 10, 2 } }, 8);
	B.Box({ -17, 0, 34 }, { 1.5f, 6, 3 });
}
}

namespace
{
void Stars(Builder& B)
{
	uint32_t State = 9;
	const auto Random = [&]()
	{
		State = State * 1664525u + 1013904223u;
		return static_cast<float>(State >> 8) / 16777216.f;
	};
	for (const uint32_t Tint : { 0xFFFFFFu, 0xAAC8FFu, 0xC9B6FFu })
	{
		B.Use(Tint);
		for (int i = 0; i < 80; ++i)
		{
			const float X = (Random() - 0.5f) * StarFieldLength, Y = (Random() - 0.5f) * 2800.f;
			const float Z = -300.f - Random() * 500.f, Size = 0.8f + Random() * 1.6f;
			B.Box({ X, Y, Z }, { Size, Size, Size });
		}
	}
}
}

Mesh BuildModel(EModel Model)
{
	Builder B;
	switch (Model)
	{
	case EModel::Vanguard: Vanguard(B); break;
	case EModel::Scout: Scout(B); break;
	case EModel::Fighter: Fighter(B); break;
	case EModel::Bulwark: Bulwark(B); break;
	case EModel::Varkon: Varkon(B); break;
	case EModel::Asteroid: B.Use(0x4B4964); B.Ball(10, 9, 6, 0.16f); break;
	case EModel::Planet: B.Use(0x1D5C9E); B.Ball(10, 48, 24, 0.f); break;
	case EModel::Stars: Stars(B); break;
	case EModel::Backdrop: B.Use(0x0C1434); B.Box({ 0, 0, -2600 }, { 4000, 5000, 1 }); break;
	case EModel::Count: break;
	}
	return B.Out;
}
}
