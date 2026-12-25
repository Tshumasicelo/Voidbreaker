#include "VBMeshes.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace vb
{
namespace
{
constexpr float Tau = 6.2831853f;

Vec3 operator+(Vec3 A, Vec3 B) { return { A.X + B.X, A.Y + B.Y, A.Z + B.Z }; }
Vec3 operator-(Vec3 A, Vec3 B) { return { A.X - B.X, A.Y - B.Y, A.Z - B.Z }; }
Vec3 operator*(Vec3 A, float S) { return { A.X * S, A.Y * S, A.Z * S }; }
Vec3 Cross(Vec3 A, Vec3 B) { return { A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X }; }
float Dot(Vec3 A, Vec3 B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }

Vec3 Unit(Vec3 A)
{
	const float Length = std::sqrt(Dot(A, A));
	return Length > 1e-6f ? A * (1.f / Length) : Vec3{ 0, 0, 1 };
}

Colour Hex(uint32_t Value)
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

constexpr uint32_t Steel = 0x2C313A;   // Dark engine and gun metal.
constexpr uint32_t CoreBlue = 0xBFF4FF;
constexpr uint32_t FlameBlue = 0x2FA8FF;

// The white fighter from the combat reference.
void Vanguard(Builder& B)
{
	constexpr uint32_t White = 0xD9DCE2, Grey = 0x7C828E, Red = 0xD2272E;
	B.PanelSize = 72.f;

	// Body, nose and spine.
	B.Use(ESurface::Hull, White);
	B.Loft({ { -30, 7, 6.5f, 0, 4 }, { -12, 9, 8, 0.5f, 3.5f }, { 8, 9, 8, 0.5f, 3 }, { 26, 6.8f, 6.2f, -0.4f, 2.6f }, { 42, 3.8f, 3.6f, -1.6f, 2.4f }, { 54, 1, 1, -2.6f, 2 } }, 28, 5);
	B.Use(ESurface::Hull, Grey);
	B.Plate({ { -31, -3.6f, 7.2f }, { 4, -2.6f, 9.6f }, { 4, 2.6f, 9.6f }, { -31, 3.6f, 7.2f } }, 3.4f, 1.f);
	B.Use(ESurface::Hull, Steel);
	B.Box({ -8, 0, 11.2f }, { 6, 1.7f, 0.9f }, 0.5f);
	B.Box({ -21, 0, 9.8f }, { 5, 2.1f, 0.9f }, 0.5f);
	B.Box({ -31.5f, 0, 0 }, { 2.4f, 4.6f, 4.4f }, 0.8f);
	for (int i = 0; i < 4; ++i)
	{
		B.Box({ -34.4f, 0, -3.f + 2.f * static_cast<float>(i) }, { 0.7f, 3.8f, 0.5f });
	}

	// Canopy with two frames.
	B.Use(ESurface::Glass, 0x0A1A28);
	B.Loft({ { 5, 2.2f, 1, 8, 2 }, { 11, 4.4f, 4.8f, 7.4f, 2 }, { 20, 4.4f, 5, 6, 2 }, { 29, 3, 3.4f, 4, 2 }, { 35, 0.8f, 0.8f, 2.4f, 2 } }, 20, 5);
	B.Use(ESurface::Hull, White);
	B.Loft({ { 9.4f, 4.4f, 4.5f, 7.7f, 2 }, { 10.8f, 4.8f, 5.1f, 7.5f, 2 } }, 20, 1);
	B.Loft({ { 20.4f, 4.75f, 5.3f, 5.95f, 2 }, { 21.6f, 4.65f, 5.2f, 5.75f, 2 } }, 20, 1);

	B.Both([&]()
	{
		// Engine housing.
		B.Use(ESurface::Hull, White);
		B.Where = { { 0, 14, 1.5f } };
		B.Loft({ { -26, 7.6f, 7.4f, 0, 2.6f }, { -12, 8, 8, 0, 3 }, { 4, 7, 6.6f, 0, 3.6f }, { 15, 5.2f, 5, -0.5f, 5 } }, 24, 4);
		B.Use(ESurface::Hull, Steel);
		B.Box({ 15.4f, 0, -0.5f }, { 0.8f, 4.2f, 4 }, 0.6f);
		B.Box({ -3, 0, 7.2f }, { 6, 3, 0.8f }, 0.6f);
		B.Use(ESurface::Hull, Grey);
		B.Box({ -15, 1.4f, 7.4f }, { 5, 4, 0.8f }, 0.6f);
		B.Engine({ -27, 0, 0 }, 7.4f, 62, Steel, CoreBlue, FlameBlue);

		// Main wing, flaps and stripe.
		B.Where = { { 0, 0, -0.5f }, 0, 0, -5 };
		B.Use(ESurface::Hull, White);
		B.Plate({ { 13, 14, 0 }, { -9, 58, 0 }, { -21, 58, 0 }, { -23, 14, 0 } }, 3, 3.2f);
		B.Use(ESurface::Hull, Grey);
		B.Plate({ { -14.5f, 22, 1.2f }, { -15.5f, 38, 1.2f }, { -21.5f, 38, 1.2f }, { -21.8f, 22, 1.2f } }, 1.4f, 0.4f);
		B.Plate({ { -15.5f, 40, 1.2f }, { -16.5f, 53, 1.2f }, { -21, 53, 1.2f }, { -21.4f, 40, 1.2f } }, 1.4f, 0.4f);
		B.Plate({ { 8.6f, 20, 0.9f }, { -8.2f, 54, 0.9f }, { -10, 54, 0.9f }, { 5.6f, 20, 0.9f } }, 1.6f, 0.3f);
		B.Use(ESurface::Hull, Red);
		B.Plate({ { -9, 46, 1.3f }, { -10.5f, 49, 1.3f }, { -15, 49, 1.3f }, { -14, 46, 1.3f } }, 0.8f, 0.2f);

		// Wing gun.
		B.Use(ESurface::Hull, Grey);
		B.Where = { { 0, 34, -1.5f } };
		B.Loft({ { -15, 1.6f, 1.6f, 0, 3 }, { -8, 2.8f, 2.6f, 0, 3 }, { 6, 2.6f, 2.4f, 0, 3 }, { 11, 1.4f, 1.4f, 0, 2 } }, 14, 3);
		B.Use(ESurface::Hull, Steel);
		B.Tube(10, 20, 0.9f, 0.9f, {});
		B.Tube(18, 21, 1.4f, 1.4f, {});

		// Wing tip rail with a red band and a blue light.
		B.Use(ESurface::Hull, White);
		B.Where = { { -14, 58, -5.8f } };
		B.Tube(-13, 16, 1.5f, 1.2f, {});
		B.Use(ESurface::Hull, Red);
		B.Tube(-10, -5, 1.75f, 1.75f, {});
		B.Use(ESurface::Glow, 0x49B8FF);
		B.Ball({ -13.5f, 0, 0 }, 1.5f, 10, 6);

		// Upper fin with a red tip, leaning outward, and a small lower fin.
		B.Use(ESurface::Hull, White);
		B.Where = { { 0, 17, 7 }, 0, 0, 68 };
		B.Plate({ { -4, 0, 0 }, { -21, 23, 0 }, { -29, 23, 0 }, { -25, 0, 0 } }, 2, 1.6f);
		B.Use(ESurface::Hull, Red);
		B.Plate({ { -19.2f, 20.6f, 0 }, { -21.6f, 24, 0 }, { -30, 24, 0 }, { -29.4f, 20.6f, 0 } }, 2.4f, 0.5f);
		B.Use(ESurface::Hull, Grey);
		B.Where = { { 0, 19, -4 }, 0, 0, -48 };
		B.Plate({ { -10, 0, 0 }, { -24, 15, 0 }, { -31, 15, 0 }, { -26, 0, 0 } }, 1.6f, 1.2f);
	});
	B.Where = {};
}

// Alien scout: a crescent wing around a glowing eye. Amber, like the original.
void Scout(Builder& B)
{
	B.PanelSize = 40.f;
	B.Use(ESurface::Alien, 0x5A5160);
	B.Loft({ { -13, 3, 2.4f, 0, 2.5f }, { -4, 6, 4.6f, 0.6f, 2.3f }, { 7, 5, 3.6f, 0, 2.2f }, { 17, 1, 1, -1, 2 } }, 20, 4);
	B.Both([&]()
	{
		B.Use(ESurface::Hull, 0xE08A14);
		B.Plate({ { 5, 4, 0.5f }, { 7, 15, 1.5f }, { 21, 24, 1 }, { 4, 25, 1.5f }, { -9, 16, 1 }, { -8, 4, 0.5f } }, 3, 2.4f);
		B.Use(ESurface::Alien, 0x3A3440);
		B.Plate({ { -3, 9, 2.4f }, { 2, 17, 2.6f }, { -4, 18, 2.6f }, { -9, 10, 2.4f } }, 1.6f, 0.8f);
		B.Where = { { 0, 4, 2 }, 0, 0, 62 };
		B.Use(ESurface::Hull, 0xE08A14);
		B.Plate({ { -3, 0, 0 }, { -14, 10, 0 }, { -18, 10, 0 }, { -13, 0, 0 } }, 1.2f, 1);
		B.Where = {};
		B.Use(ESurface::Glow, 0xB04BFF);
		B.Ball({ 21, 24, 1 }, 1.2f, 10, 6);
	});
	B.Use(ESurface::Glow, 0xFF8A3A);
	B.Ball({ 6, 0, 3 }, 2.6f, 14, 8);
	B.Engine({ -13, 0, 0 }, 3.2f, 20, Steel, 0xFFC08A, 0xFF5A1E);
}

// Alien fighter: forward claws and twin guns. Orange, like the original.
void Fighter(Builder& B)
{
	B.PanelSize = 44.f;
	B.Use(ESurface::Alien, 0x5B5564);
	B.Loft({ { -20, 5, 4, 0, 3 }, { -8, 8, 6.4f, 0.6f, 2.8f }, { 8, 6.4f, 5, 0, 2.6f }, { 20, 3, 2.4f, -1, 2.4f }, { 28, 0.8f, 0.8f, -1.6f, 2 } }, 22, 4);
	B.Use(ESurface::Hull, 0xD9520F);
	B.Plate({ { -14, -4, 6 }, { 6, -3, 6 }, { 14, 0, 4.6f }, { 6, 3, 6 }, { -14, 4, 6 } }, 2.4f, 1);
	B.Both([&]()
	{
		B.Use(ESurface::Hull, 0xD9520F);
		B.Where = { {}, 0, 0, 10 };
		B.Plate({ { 0, 6, 0 }, { 14, 28, 0 }, { 28, 34, 0 }, { 6, 36, 0 }, { -9, 28, 0 }, { -17, 7, 0 } }, 3.2f, 3);
		B.Use(ESurface::Alien, 0x393440);
		B.Plate({ { -3, 12, 2 }, { 8, 27, 2 }, { 0, 29, 2 }, { -11, 14, 2 } }, 1.6f, 0.8f);
		B.Where = { { 0, 14, -3 } };
		B.Use(ESurface::Hull, Steel);
		B.Tube(-8, 14, 2, 1.6f, {});
		B.Tube(12, 24, 1, 1, {});
		B.Where = { { 0, 6, 4 }, 0, 0, 58 };
		B.Use(ESurface::Hull, 0xD9520F);
		B.Plate({ { -4, 0, 0 }, { -18, 14, 0 }, { -23, 14, 0 }, { -18, 0, 0 } }, 1.6f, 1.2f);
		B.Where = {};
		B.Engine({ -20, 4.6f, 0 }, 3.2f, 24, Steel, 0xFFC08A, 0xFF5A1E);
		B.Use(ESurface::Glow, 0xB04BFF);
		B.Box({ 14, 3.4f, 1.6f }, { 3.4f, 0.8f, 0.5f }, 0.3f);
	});
}

// Alien heavy: layered armour with a cannon under each shoulder. Red, like the original.
void Bulwark(Builder& B)
{
	B.PanelSize = 56.f;
	B.Use(ESurface::Alien, 0x57505E);
	B.Loft({ { -28, 11, 8, 0, 4 }, { -10, 17, 11, 0, 4 }, { 12, 15, 9, 0, 3.5f }, { 26, 7, 5, -1, 3 } }, 26, 4);
	B.Use(ESurface::Hull, 0xA3142C);
	B.Plate({ { -22, -9, 11 }, { 8, -10, 10.5f }, { 22, -4, 7 }, { 22, 4, 7 }, { 8, 10, 10.5f }, { -22, 9, 11 } }, 4, 2);
	B.Use(ESurface::Hull, Steel);
	B.Box({ -8, 0, 15 }, { 9, 5, 2.6f }, 1.4f);
	B.Tube(0, 18, 1.8f, 1.6f, { 0, 0, 15 });
	B.Both([&]()
	{
		B.Where = { {}, 0, 0, -8 };
		B.Use(ESurface::Hull, 0xA3142C);
		B.Plate({ { 18, 13, 4 }, { 26, 26, 4 }, { 14, 39, 4 }, { -14, 40, 4 }, { -26, 30, 4 }, { -20, 13, 4 } }, 7, 4);
		B.Use(ESurface::Alien, 0x3E3844);
		B.Plate({ { 10, 20, 8.4f }, { 8, 32, 8.4f }, { -14, 33, 8.4f }, { -16, 20, 8.4f } }, 3, 1.6f);
		B.Where = { { 0, 27, -3 } };
		B.Use(ESurface::Hull, Steel);
		B.Tube(-16, 16, 5, 4.4f, {});
		B.Tube(14, 32, 2.6f, 2.6f, {});
		B.Tube(28, 33, 3.4f, 3.4f, {});
		B.Use(ESurface::Glow, 0xB04BFF);
		B.Tube(33, 33.6f, 1.9f, 1.9f, {});
		B.Where = {};
		B.Engine({ -28, 7, 0 }, 5, 26, Steel, 0xFFC08A, 0xFF5A1E);
	});
}

// The battleship from the combat reference: a split jaw around a violet cannon, glowing ribs,
// a command tower and long blade wings at the stern. It is about 560 units long.
void Dreadnought(Builder& B)
{
	constexpr uint32_t Dark = 0x5D5866, Plate = 0x7A7482, Violet = 0xC77BFF;
	B.PanelSize = 120.f;

	// Main body.
	B.Use(ESurface::Alien, Dark);
	B.Loft({ { -262, 26, 24, 4, 3 }, { -215, 48, 48, 6, 3 }, { -140, 60, 60, 6, 3 }, { -60, 48, 44, 2, 3 }, { 20, 38, 30, 0, 3 }, { 100, 34, 27, 0, 3 } }, 30, 5);

	// Ribbed neck with light between the ribs.
	for (int i = 0; i < 9; ++i)
	{
		const float X = -34.f + static_cast<float>(i) * 15.f;
		B.Use(ESurface::Alien, Plate);
		B.Loft({ { X, 45, 35, 1, 3 }, { X + 6, 46, 36, 1, 3 } }, 26, 1);
		B.Use(ESurface::Glow, i % 3 == 1 ? Violet : 0xFF7A33);
		B.Loft({ { X + 8.6f, 42, 32.5f, 1, 3 }, { X + 11, 42, 32.5f, 1, 3 } }, 26, 1);
	}

	// Cannon inside the jaw.
	B.Use(ESurface::Hull, Steel);
	B.Tube(96, 142, 25, 23, {}, 26);
	B.Tube(118, 124, 27, 27, {}, 26);
	B.Tube(138, 146, 26, 25, {}, 26);
	B.Use(ESurface::Glow, 0xE6BFFF);
	B.Tube(146, 147.5f, 18, 18, {}, 26);
	B.Use(ESurface::Flame, 0x9A3BFF);
	B.Where = { { 146, 0, 0 }, 180 };
	B.Flame({}, 17, 120, 20);
	B.Flame({}, 9, 70, 14);
	B.Where = {};

	B.Both([&]()
	{
		// Jaw: two blades above the cannon and two below, with teeth.
		for (const float Side : { 1.f, -1.f })
		{
			B.Where = { { 60, 24, Side * 34.f }, -2.5f, Side * -3.f, Side * 24.f };
			B.Use(ESurface::Alien, Plate);
			B.Plate({ { -40, -20, 0 }, { 70, -20, 0 }, { 168, -7, 0 }, { 226, 1, 0 }, { 150, 15, 0 }, { 40, 24, 0 }, { -46, 20, 0 } }, 24, 10);
			B.Use(ESurface::Alien, Dark);
			B.Plate({ { -30, -10, Side * 13.f }, { 60, -10, Side * 13.f }, { 132, 0, Side * 11.f }, { 56, 12, Side * 13.f }, { -34, 12, Side * 13.f } }, 8, 4);
			B.Use(ESurface::Glow, Violet);
			B.Plate({ { 70, 13, Side * 6.f }, { 116, 10, Side * 6.f }, { 114, 12.6f, Side * 6.f }, { 70, 16.6f, Side * 6.f } }, 2, 0.4f);
			B.Use(ESurface::Hull, 0x8E8894);
			for (int i = 0; i < 7; ++i)
			{
				const float X = 92.f + static_cast<float>(i) * 13.f;
				B.Plate({ { X - 4, -12, Side * -11.f }, { X + 4, -12, Side * -11.f }, { X + 1, -13, Side * -23.f } }, 3, 0.8f);
			}
		}

		// Overlapping armour along the flank.
		for (int i = 0; i < 5; ++i)
		{
			const float X = -196.f + static_cast<float>(i) * 44.f, Wide = 50.f - std::fabs(static_cast<float>(i) - 1.4f) * 3.5f;
			for (const float Side : { 1.f, -1.f })
			{
				B.Where = { { X, Wide - 16.f, 6.f + Side * 34.f }, 0, 4, Side * -42.f };
				B.Use(ESurface::Alien, i % 2 ? Plate : 0x6A6472);
				B.Plate({ { -30, -18, 0 }, { 24, -16, 0 }, { 38, 0, 0 }, { 24, 17, 0 }, { -30, 15, 0 } }, 9, 5);
			}
			B.Where = {};
			B.Use(ESurface::Glow, i % 2 ? 0xFF7A33 : Violet);
			B.Box({ X, Wide + 4.f, 5 }, { 13, 2, 1.6f }, 0.6f);
		}

		// Blade wings: long ones sweep back and out, with short ones between them.
		const struct { float X, Y, Z, Yaw, Roll, Length, Width; } Blades[] = {
			{ -150, 40, 26, 0, 24, 190, 44 },
			{ -170, 40, -14, 0, -26, 170, 40 },
			{ -118, 24, 44, 0, 62, 92, 30 },
			{ -206, 32, 22, 0, 44, 96, 26 },
			{ -110, 40, -22, 0, -58, 88, 28 },
			{ 8, 36, 10, 0, 6, 74, 40 },
		};
		for (const auto& Blade : Blades)
		{
			B.Where = { { Blade.X, Blade.Y, Blade.Z }, 0, 0, Blade.Roll };
			const float L = Blade.Length, W = Blade.Width;
			B.Use(ESurface::Alien, Plate);
			B.Plate({ { W, -8, 0 }, { W * 0.45f, L * 0.4f, 0 }, { -L * 0.62f, L, 0 }, { -L * 0.52f, L * 0.72f, 0 }, { -W, L * 0.22f, 0 }, { -W, -8, 0 } }, 10, 7);
			B.Use(ESurface::Alien, Dark);
			B.Plate({ { W * 0.62f, 0, 6 }, { W * 0.2f, L * 0.36f, 6 }, { -L * 0.3f, L * 0.62f, 5 }, { -W * 0.5f, L * 0.24f, 6 }, { -W * 0.5f, 0, 6 } }, 5, 3);
			if (L > 90)
			{
				B.Use(ESurface::Glow, Violet);
				B.Plate({ { W * 0.1f, L * 0.18f, 9 }, { -L * 0.16f, L * 0.46f, 8.4f }, { -L * 0.18f, L * 0.45f, 8.4f }, { W * 0.0f, L * 0.18f, 9 } }, 2, 0.4f);
				B.Ball({ -L * 0.62f, L, 0 }, 3.4f, 10, 6);
			}
		}

		// Engines.
		B.Where = {};
		B.Engine({ -262, 17, 6 }, 15, 120, Steel, CoreBlue, FlameBlue);
	});

	// Command tower.
	B.Where = {};
	B.Use(ESurface::Alien, Plate);
	B.Loft({ { -200, 28, 14, 62, 4 }, { -150, 38, 20, 68, 4 }, { -100, 30, 16, 60, 4 }, { -50, 10, 6, 44, 3 } }, 26, 4);
	B.Use(ESurface::Alien, Dark);
	B.Loft({ { -184, 17, 11, 90, 4 }, { -146, 24, 15, 94, 4 }, { -110, 14, 9, 86, 4 } }, 24, 4);
	B.Use(ESurface::Glow, 0xE07BFF);
	B.Loft({ { -160, 25, 2, 95, 5 }, { -140, 25.4f, 2, 95, 5 }, { -118, 19, 2, 91, 5 } }, 24, 3);
	B.Use(ESurface::Alien, Plate);
	for (const float X : { -176.f, -150.f, -96.f, 40.f, 84.f })
	{
		// Spines along the back, standing on edge.
		const float Height = X > 0 ? 26.f : 58.f;
		B.Where = { { X, 0, X > 0 ? 28.f : 74.f }, 0, 0, 90 };
		B.Plate({ { 16, 0, 0 }, { -Height * 0.7f, Height, 0 }, { -Height * 0.8f, Height * 0.8f, 0 }, { -16, 0, 0 } }, 6, 4);
	}

	// Small machinery that breaks up the outline.
	B.Where = {};
	uint32_t State = 77;
	const auto Random = [&]()
	{
		State = State * 1664525u + 1013904223u;
		return static_cast<float>(State >> 8) / 16777216.f;
	};
	B.Use(ESurface::Hull, 0x4A4652);
	for (int i = 0; i < 90; ++i)
	{
		const float X = -230.f + Random() * 300.f, Y = (Random() - 0.5f) * 60.f;
		const float Top = X < -60 ? 60.f : 36.f;
		B.Box({ X, Y, Top * (1.f - std::pow(std::fabs(Y) / 52.f, 3.f)) + 2.f }, { 2.f + Random() * 8.f, 1.5f + Random() * 4.f, 1.f + Random() * 3.5f }, 0.6f);
	}
}

void MissileModel(Builder& B)
{
	B.Use(ESurface::Hull, 0xE4E6EA);
	B.Loft({ { -10, 1.6f, 1.6f, 0, 2 }, { 7, 1.6f, 1.6f, 0, 2 }, { 13, 0.2f, 0.2f, 0, 2 } }, 12, 3);
	B.Use(ESurface::Hull, 0xD2272E);
	for (const float Roll : { 0.f, 90.f, 180.f, 270.f })
	{
		B.Where = { {}, 0, 0, Roll };
		B.Plate({ { -4, 1, 0 }, { -9, 4.4f, 0 }, { -11, 4.4f, 0 }, { -10, 1, 0 } }, 0.6f, 0.2f);
	}
	B.Where = {};
	B.Use(ESurface::Glow, CoreBlue);
	B.Ball({ -10.5f, 0, 0 }, 1.4f, 10, 6);
	B.Use(ESurface::Flame, FlameBlue);
	B.Flame({ -10, 0, 0 }, 1.8f, 38);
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
	case EModel::Dreadnought: Dreadnought(B); break;
	case EModel::Missile: MissileModel(B); break;
	case EModel::Beam:
		// One unit long and wide, stretched and coloured for each kind of shot.
		B.Use(ESurface::Flame, 0xFFFFFF);
		B.Flame({ 0.5f, 0, 0 }, 0.5f, 1.f, 12);
		break;
	case EModel::Asteroid: B.PanelSize = 14.f; B.Use(ESurface::Hull, 0x6A6272); B.Ball({}, 10, 13, 9, 0.11f); break;
	case EModel::Planet: B.Use(ESurface::Hull, 0x1D4F8E); B.Ball({}, 10, 64, 32); break;
	case EModel::Sky: B.Use(ESurface::Sky, 0xFFFFFF); B.Ball({}, 10, 48, 24, 0.f, true); break;
	case EModel::Count: break;
	}
	return B.Out;
}
}
