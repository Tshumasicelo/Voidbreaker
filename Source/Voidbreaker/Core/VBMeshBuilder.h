// Tools for building the 3D models in VBShips.cpp and VBHangar.cpp.
#pragma once

#include "VBMeshes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include <vector>

namespace vb
{
constexpr float Tau = 6.2831853f;

inline Vec3 operator+(Vec3 A, Vec3 B) { return { A.X + B.X, A.Y + B.Y, A.Z + B.Z }; }
inline Vec3 operator-(Vec3 A, Vec3 B) { return { A.X - B.X, A.Y - B.Y, A.Z - B.Z }; }
inline Vec3 operator*(Vec3 A, float S) { return { A.X * S, A.Y * S, A.Z * S }; }
inline Vec3 Cross(Vec3 A, Vec3 B) { return { A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X }; }
inline float Dot(Vec3 A, Vec3 B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }

inline Vec3 Unit(Vec3 A)
{
	const float Length = std::sqrt(Dot(A, A));
	return Length > 1e-6f ? A * (1.f / Length) : Vec3{ 0, 0, 1 };
}

inline Colour Hex(uint32_t Value)
{
	const auto Channel = [&](int Shift)
	{
		const float S = static_cast<float>((Value >> Shift) & 0xFFu) / 255.f;
		return S <= 0.04045f ? S / 12.92f : std::pow((S + 0.055f) / 1.055f, 2.4f);
	};
	return { Channel(16), Channel(8), Channel(0) };
}

struct Point
{
	Vec3 P, N;
	float U = 0, V = 0;
};

// A cross-section of a smooth hull. Square 2 is an ellipse, and higher values are boxier.
struct Ring
{
	float X, HalfWidth, HalfHeight, Z, Square;
};

// Where a part sits on the ship. Angles are in degrees. Mirror flips it to the left side.
struct Place
{
	Vec3 At;
	float Yaw = 0;   // Turns the nose to the right.
	float Pitch = 0; // Raises the nose.
	float Roll = 0;  // Raises the right side.
	bool Mirror = false;
};

class Builder
{
public:
	Mesh Out;
	Place Where;
	float PanelSize = 60.f; // How many units one repeat of the panel texture covers.

	void Use(ESurface Surface, uint32_t Tint)
	{
		const Colour C = Hex(Tint);
		for (size_t i = 0; i < Out.size(); ++i)
		{
			// Reuse a matching section, because each one costs a draw call.
			if (Out[i].Surface == Surface && Out[i].Tint.R == C.R && Out[i].Tint.G == C.G && Out[i].Tint.B == C.B)
			{
				Current = i;
				return;
			}
		}
		Current = Out.size();
		Out.emplace_back();
		Out.back().Surface = Surface;
		Out.back().Tint = C;
	}

	// Calls Part for the right side, then for the left.
	template <typename F>
	void Both(F Part)
	{
		for (const bool bMirror : { false, true })
		{
			Mirrored = bMirror;
			Part();
		}
		Mirrored = false;
	}

	void Triangle(Point A, Point B, Point C, Vec3 Outward)
	{
		const Vec3 Face = Cross(B.P - A.P, C.P - A.P);
		if (Dot(Face, Face) < 1e-8f)
		{
			return;
		}
		// Unreal's visible side is the one the cross product points away from.
		// Mirroring turns triangles inside out, so it flips the order again.
		if ((Dot(Face, Outward) > 0.f) != (Mirrored != Where.Mirror))
		{
			std::swap(B, C);
		}
		// At a sharp tip, a corner's smooth normal can point away from its own face, which would draw it black.
		const Vec3 Front = Unit(Dot(Face, Outward) > 0.f ? Face : Face * -1.f);
		for (Point* Item : { &A, &B, &C })
		{
			if (Dot(Item->N, Front) < 0.05f)
			{
				Item->N = Front;
			}
		}
		MeshSection& Section = Out[Current];
		for (const Point& Item : { A, B, C })
		{
			Section.Positions.push_back(Move(Item.P) + Offset());
			Section.Normals.push_back(Unit(Move(Item.N)));
			Section.U.push_back(Item.U);
			Section.V.push_back(Item.V);
		}
	}

	// A flat face. The texture is laid across it at a constant scale.
	void Flat(Vec3 A, Vec3 B, Vec3 C, Vec3 Inside)
	{
		Vec3 N = Unit(Cross(B - A, C - A));
		N = Dot(N, A - Inside) < 0.f ? N * -1.f : N;
		const auto Make = [&](Vec3 P) { return Point{ P, N, FlatU(P, N), FlatV(P, N) }; };
		Triangle(Make(A), Make(B), Make(C), N);
	}

	void Quad(Vec3 A, Vec3 B, Vec3 C, Vec3 D, Vec3 Inside)
	{
		Flat(A, B, C, Inside);
		Flat(A, C, D, Inside);
	}

	// A wall of windows. Right points along a row and Down to the row below, each one room long.
	void Windows(Vec3 Corner, Vec3 Right, Vec3 Down, int Columns, int Rows)
	{
		const float U = static_cast<float>(Columns), V = static_cast<float>(Rows);
		const Vec3 N = Unit(Cross(Right, Down)); // Toward the viewer.
		const Point A{ Corner, N, 0, 0 }, B{ Corner + Right * U, N, U, 0 }, C{ Corner + Right * U + Down * V, N, U, V }, D{ Corner + Down * V, N, 0, V };
		Triangle(A, B, C, N);
		Triangle(A, C, D, N);
	}

	// A smooth hull through the rings, from tail to nose.
	void Loft(const std::vector<Ring>& Rings, int Sides = 20, int Steps = 4, bool Caps = true)
	{
		const int Last = (static_cast<int>(Rings.size()) - 1) * Steps;
		const auto Blend = [&](float At)
		{
			const int Max = static_cast<int>(Rings.size()) - 1;
			const int i = std::min(Max - 1, std::max(0, static_cast<int>(At)));
			const float T = At - static_cast<float>(i);
			const Ring &A = Rings[static_cast<size_t>(std::max(0, i - 1))], &B = Rings[static_cast<size_t>(i)];
			const Ring &C = Rings[static_cast<size_t>(i + 1)], &D = Rings[static_cast<size_t>(std::min(Max, i + 2))];
			const auto Curve = [&](float Ring::*M)
			{
				// Slopes follow the ring spacing, which avoids bulges between uneven rings.
				const float S1 = (C.*M - A.*M) / std::max(0.01f, C.X - A.X) * (C.X - B.X);
				const float S2 = (D.*M - B.*M) / std::max(0.01f, D.X - B.X) * (C.X - B.X);
				const float T2 = T * T, T3 = T2 * T;
				return (2 * T3 - 3 * T2 + 1) * B.*M + (T3 - 2 * T2 + T) * S1 + (3 * T2 - 2 * T3) * C.*M + (T3 - T2) * S2;
			};
			return Ring{ B.X + (C.X - B.X) * T, std::max(0.05f, Curve(&Ring::HalfWidth)), std::max(0.05f, Curve(&Ring::HalfHeight)),
				Curve(&Ring::Z), B.Square + (C.Square - B.Square) * T };
		};
		const auto Surface = [&](const Ring& R, float Turn)
		{
			const float C = std::cos(Turn), S = std::sin(Turn), Power = 2.f / R.Square;
			return Vec3{ R.X, std::copysign(std::pow(std::fabs(C), Power), C) * R.HalfWidth,
				R.Z + std::copysign(std::pow(std::fabs(S), Power), S) * R.HalfHeight };
		};
		std::vector<std::vector<Point>> Grid;
		for (int i = 0; i <= Last; ++i)
		{
			const float At = static_cast<float>(i) / static_cast<float>(Steps);
			const float Reach = 0.05f, Low = std::max(0.f, At - Reach), High = std::min(static_cast<float>(Rings.size() - 1), At + Reach);
			const Ring R = Blend(At), Before = Blend(Low), After = Blend(High);
			const float Around = std::max(1.f, std::round((R.HalfWidth + R.HalfHeight) * 4.f / PanelSize * 2.f) / 2.f);
			std::vector<Point> Row;
			for (int Side = 0; Side <= Sides; ++Side)
			{
				const float Part = static_cast<float>(Side) / static_cast<float>(Sides), Turn = (Part + 0.5f / static_cast<float>(Sides)) * Tau;
				Point P;
				P.P = Surface(R, Turn);
				const Vec3 Along = Surface(After, Turn) - Surface(Before, Turn), Across = Surface(R, Turn + 0.06f) - Surface(R, Turn - 0.06f);
				P.N = Unit(Cross(Along, Across));
				if (Dot(P.N, { 0, P.P.Y, P.P.Z - R.Z }) < 0.f)
				{
					P.N = P.N * -1.f;
				}
				P.U = P.P.X / PanelSize;
				P.V = Part * Around;
				Row.push_back(P);
			}
			Grid.push_back(std::move(Row));
		}
		for (size_t i = 0; i + 1 < Grid.size(); ++i)
		{
			for (size_t s = 0; s + 1 < Grid[i].size(); ++s)
			{
				const Point &A = Grid[i][s], &B = Grid[i][s + 1], &C = Grid[i + 1][s + 1], &D = Grid[i + 1][s];
				const Vec3 Outward = A.N + B.N + C.N + D.N;
				Triangle(A, B, C, Outward);
				Triangle(A, C, D, Outward);
			}
		}
		if (Caps)
		{
			Cap(Grid.front(), Rings.front().Z, 1.f);
			Cap(Grid.back(), Rings.back().Z, -1.f);
		}
	}

	// A plate with sloped edges. The outline is drawn on the XY plane at height P.Z.
	void Plate(const std::vector<Vec3>& Outline, float Thickness, float Bevel)
	{
		Vec3 Middle;
		for (const Vec3& P : Outline)
		{
			Middle = Middle + P * (1.f / static_cast<float>(Outline.size()));
		}
		const auto Shift = [&](const Vec3& P, float Side)
		{
			const Vec3 In = Middle - P;
			const float Length = std::sqrt(In.X * In.X + In.Y * In.Y);
			const float Amount = std::min(0.45f, Bevel / std::max(0.01f, Length));
			return Vec3{ P.X + In.X * Amount, P.Y + In.Y * Amount, P.Z + Side * Thickness * 0.5f };
		};
		for (size_t i = 0; i < Outline.size(); ++i)
		{
			const Vec3 &A = Outline[i], &B = Outline[(i + 1) % Outline.size()];
			for (const float Side : { 1.f, -1.f })
			{
				Quad(A, B, Shift(B, Side), Shift(A, Side), Middle);
				Flat(Shift(A, Side), Shift(B, Side), Middle + Vec3{ 0, 0, Side * Thickness * 0.5f }, Middle);
			}
		}
	}

	void Box(Vec3 Centre, Vec3 Half, float Bevel = 0.f)
	{
		Plate({ { Centre.X - Half.X, Centre.Y - Half.Y, Centre.Z }, { Centre.X + Half.X, Centre.Y - Half.Y, Centre.Z },
			{ Centre.X + Half.X, Centre.Y + Half.Y, Centre.Z }, { Centre.X - Half.X, Centre.Y + Half.Y, Centre.Z } }, Half.Z * 2.f, Bevel);
	}

	void Tube(float Back, float Front, float RadiusBack, float RadiusFront, Vec3 Centre, int Sides = 16)
	{
		const Place Before = Where;
		Where.At = Where.At + Rotate(Centre, Where);
		Loft({ { Back, RadiusBack, RadiusBack, 0, 2 }, { Front, RadiusFront, RadiusFront, 0, 2 } }, Sides, 1);
		Where = Before;
	}

	// An engine opening that faces backward: a dark ribbed nozzle, a bright core and a flame.
	void Engine(Vec3 Centre, float Radius, float FlameLength, uint32_t Metal, uint32_t Core, uint32_t Fire)
	{
		Use(ESurface::Hull, Metal);
		Tube(Centre.X - Radius * 0.95f, Centre.X, Radius * 0.86f, Radius, { 0, Centre.Y, Centre.Z });
		Tube(Centre.X - Radius * 0.42f, Centre.X - Radius * 0.24f, Radius * 1.05f, Radius * 1.08f, { 0, Centre.Y, Centre.Z });
		Tube(Centre.X, Centre.X + Radius * 0.3f, Radius * 1.12f, Radius * 1.1f, { 0, Centre.Y, Centre.Z });
		Use(ESurface::Glow, Core);
		Tube(Centre.X - Radius * 1.0f, Centre.X - Radius * 0.9f, Radius * 0.66f, Radius * 0.7f, { 0, Centre.Y, Centre.Z });
		if (FlameLength > 0.f)
		{
			Use(ESurface::Flame, Fire);
			Flame({ Centre.X - Radius * 0.95f, Centre.Y, Centre.Z }, Radius * 0.8f, FlameLength);
			Flame({ Centre.X - Radius * 0.95f, Centre.Y, Centre.Z }, Radius * 0.45f, FlameLength * 0.6f);
		}
	}

	// Light that starts at Start and fades out behind it.
	void Flame(Vec3 Start, float Radius, float Length, int Sides = 14)
	{
		constexpr int Steps = 7;
		const auto Make = [&](int Step, int Side)
		{
			const float T = static_cast<float>(Step) / Steps, Turn = static_cast<float>(Side) / static_cast<float>(Sides) * Tau;
			const float R = Radius * (0.85f + 0.9f * T - 1.7f * T * T) + 0.02f;
			const Vec3 N{ 0, std::cos(Turn), std::sin(Turn) };
			return Point{ { Start.X - Length * T, Start.Y + N.Y * R, Start.Z + N.Z * R }, N, static_cast<float>(Side) / static_cast<float>(Sides), T };
		};
		for (int Step = 0; Step < Steps; ++Step)
		{
			for (int Side = 0; Side < Sides; ++Side)
			{
				const Point A = Make(Step, Side), B = Make(Step, Side + 1), C = Make(Step + 1, Side + 1), D = Make(Step + 1, Side);
				Triangle(A, B, C, A.N + B.N);
				Triangle(A, C, D, A.N + B.N);
			}
		}
	}

	// A curved horn or claw along a path. Each path point has a half width across and a half thickness.
	struct Bend
	{
		Vec3 At;
		float Width, Thick;
	};

	void Horn(const std::vector<Bend>& Path, int Sides = 14, int Steps = 6)
	{
		const int Last = (static_cast<int>(Path.size()) - 1) * Steps;
		const auto At = [&](float T)
		{
			const int Max = static_cast<int>(Path.size()) - 1, i = std::min(Max - 1, std::max(0, static_cast<int>(T)));
			const float F = T - static_cast<float>(i), F2 = F * F, F3 = F2 * F;
			const Bend &A = Path[static_cast<size_t>(std::max(0, i - 1))], &B = Path[static_cast<size_t>(i)];
			const Bend &C = Path[static_cast<size_t>(i + 1)], &D = Path[static_cast<size_t>(std::min(Max, i + 2))];
			const Vec3 P = (B.At * 2.f + (C.At - A.At) * F + (A.At * 2.f - B.At * 5.f + C.At * 4.f - D.At) * F2 + (B.At * 3.f - A.At - C.At * 3.f + D.At) * F3) * 0.5f;
			return Bend{ P, B.Width + (C.Width - B.Width) * F, B.Thick + (C.Thick - B.Thick) * F };
		};
		const auto Direction = [&](float T) { return Unit(At(std::min(static_cast<float>(Path.size() - 1), T + 0.05f)).At - At(std::max(0.f, T - 0.05f)).At); };
		// "Up" has no meaning for a horn that points straight up. Those carry their sides along from ring to ring instead.
		bool Upright = false;
		for (int i = 0; i <= Last; ++i)
		{
			Upright = Upright || std::fabs(Direction(static_cast<float>(i) / static_cast<float>(Steps)).Z) > 0.95f;
		}
		std::vector<std::vector<Point>> Grid;
		float Travelled = 0.f;
		Vec3 LastSide;
		for (int i = 0; i <= Last; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(Steps);
			const Bend Here = At(T);
			const Vec3 Along = Direction(T);
			// Keep the flat side facing up as far as possible.
			const Vec3 Up = std::fabs(Along.Z) > 0.95f ? Vec3{ 1, 0, 0 } : Vec3{ 0, 0, 1 };
			const Vec3 Side = Upright && i > 0 ? Unit(LastSide - Along * Dot(LastSide, Along)) : Unit(Cross(Up, Along)), Top = Cross(Along, Side);
			LastSide = Side;
			if (i > 0)
			{
				const Vec3 Moved = Here.At - Grid.back().back().P;
				Travelled += std::sqrt(Dot(Moved, Moved));
			}
			std::vector<Point> Row;
			for (int s = 0; s <= Sides; ++s)
			{
				const float Turn = static_cast<float>(s) / static_cast<float>(Sides) * Tau, C = std::cos(Turn), S = std::sin(Turn);
				Row.push_back({ Here.At + Side * (C * Here.Width) + Top * (S * Here.Thick),
					Unit(Side * (C / std::max(0.01f, Here.Width)) + Top * (S / std::max(0.01f, Here.Thick))),
					Travelled / PanelSize, static_cast<float>(s) / static_cast<float>(Sides) });
			}
			Row.push_back({ Here.At, Along, 0, 0 }); // Kept for measuring. Not drawn.
			Grid.push_back(std::move(Row));
		}
		for (size_t i = 0; i + 1 < Grid.size(); ++i)
		{
			for (size_t s = 0; s < static_cast<size_t>(Sides); ++s)
			{
				const Point &A = Grid[i][s], &B = Grid[i][s + 1], &C = Grid[i + 1][s + 1], &D = Grid[i + 1][s];
				const Vec3 Outward = A.N + B.N + C.N + D.N;
				Triangle(A, B, C, Outward);
				Triangle(A, C, D, Outward);
			}
		}
	}

	// A flat hoop of light or metal lying on the XY plane.
	void Hoop(Vec3 Centre, float Inner, float Outer, float Thick, int Sides, float From = 0.f, float To = 1.f)
	{
		for (int i = 0; i < Sides; ++i)
		{
			const float A = (From + (To - From) * static_cast<float>(i) / static_cast<float>(Sides)) * Tau;
			const float C = (From + (To - From) * static_cast<float>(i + 1) / static_cast<float>(Sides)) * Tau;
			const auto On = [&](float Turn, float R) { return Centre + Vec3{ std::cos(Turn) * R, std::sin(Turn) * R, 0 }; };
			Plate({ On(A, Inner), On(A, Outer), On(C, Outer), On(C, Inner) }, Thick, 0.f);
		}
	}

	// A ball. Inside-out balls are for the sky.
	void Ball(Vec3 Centre, float Radius, int Slices, int Stacks, float Roughness = 0.f, bool InsideOut = false)
	{
		const auto Make = [&](int Slice, int Stack)
		{
			const float Around = static_cast<float>(Slice % Slices) * Tau / static_cast<float>(Slices);
			const float Up = static_cast<float>(Stack) * Tau * 0.5f / static_cast<float>(Stacks);
			const bool Pole = Stack == 0 || Stack == Stacks;
			const float Seed = static_cast<float>((Slice % Slices) * 7 + Stack * 13);
			const float Bump = Pole ? 0.f : std::sin(Seed * 2.4f) * 0.6f + std::sin(Around * 3.f + Up * 2.f) * 0.7f;
			const Vec3 N{ std::sin(Up) * std::cos(Around), std::sin(Up) * std::sin(Around), std::cos(Up) };
			return Point{ Centre + N * (Radius * (1.f + Roughness * Bump)), InsideOut ? N * -1.f : N,
				static_cast<float>(Slice) / static_cast<float>(Slices), static_cast<float>(Stack) / static_cast<float>(Stacks) };
		};
		for (int Slice = 0; Slice < Slices; ++Slice)
		{
			for (int Stack = 0; Stack < Stacks; ++Stack)
			{
				const Point A = Make(Slice, Stack), B = Make(Slice + 1, Stack), C = Make(Slice + 1, Stack + 1), D = Make(Slice, Stack + 1);
				if (Roughness > 0.f)
				{
					Quad(A.P, B.P, C.P, D.P, Centre); // Rocks keep their hard edges.
					continue;
				}
				const Vec3 Outward = A.N + B.N + C.N + D.N;
				Triangle(A, B, C, Outward);
				Triangle(A, C, D, Outward);
			}
		}
	}

private:
	size_t Current = 0;
	bool Mirrored = false;

	static Vec3 Rotate(Vec3 P, const Place& W)
	{
		const float R = W.Roll * Tau / 360.f, T = W.Pitch * Tau / 360.f, Y = W.Yaw * Tau / 360.f;
		P = { P.X, P.Y * std::cos(R) - P.Z * std::sin(R), P.Y * std::sin(R) + P.Z * std::cos(R) };
		P = { P.X * std::cos(T) - P.Z * std::sin(T), P.Y, P.X * std::sin(T) + P.Z * std::cos(T) };
		return { P.X * std::cos(Y) - P.Y * std::sin(Y), P.X * std::sin(Y) + P.Y * std::cos(Y), P.Z };
	}

	// Rotation and mirroring, without moving.
	Vec3 Move(Vec3 P) const
	{
		P = Rotate(P, Where);
		return Mirrored != Where.Mirror ? Vec3{ P.X, -P.Y, P.Z } : P;
	}

	Vec3 Offset() const
	{
		return Mirrored != Where.Mirror ? Vec3{ Where.At.X, -Where.At.Y, Where.At.Z } : Where.At;
	}

	float FlatU(Vec3 P, Vec3 N) const
	{
		return (std::fabs(N.X) > 0.8f ? P.Y : P.X) / PanelSize + 0.13f;
	}

	float FlatV(Vec3 P, Vec3 N) const
	{
		return (std::fabs(N.Z) >= std::fabs(N.Y) && std::fabs(N.X) <= 0.8f ? P.Y : P.Z) / PanelSize + 0.21f;
	}

	void Cap(const std::vector<Point>& Edge, float Z, float Toward)
	{
		const Vec3 Middle{ Edge[0].P.X, 0, Z };
		for (size_t i = 0; i + 1 < Edge.size(); ++i)
		{
			Flat(Middle, Edge[i].P, Edge[i + 1].P, Middle + Vec3{ Toward * 10.f, 0, 0 });
		}
	}
};

constexpr uint32_t Steel = 0x2C313A; // Dark engine and gun metal.
constexpr uint32_t CoreBlue = 0xBFF4FF;
constexpr uint32_t FlameBlue = 0x2FA8FF;

void BuildHangar(Builder& B);
void BuildRidge(Builder& B);
void BuildBoulder(Builder& B);

// Builds the enemies, bosses and scenery. Returns false for models that belong to another file.
bool BuildFleet(Builder& B, EModel Model);
}
