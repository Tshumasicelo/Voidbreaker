// The canyon under mission 2: noise for the first shape, then simulated rain that carves it.
#include "VBMeshBuilder.h"

#include <random>

namespace vb
{
namespace
{
constexpr int Fine = 2; // The rain falls on a grid twice as fine as the mesh.
constexpr int Along = 72 * Fine, Across = 88 * Fine;
constexpr float HalfWidth = 3000.f, Tall = 640.f;

// Heights from 0 to 1. The far end joins the near end, so the canyon can repeat for ever.
struct Land
{
	std::vector<float> Height = std::vector<float>(static_cast<size_t>(Along * (Across + 1)));

	float& At(int X, int Y) { return Height[static_cast<size_t>(((X % Along + Along) % Along) * (Across + 1) + std::min(Across, std::max(0, Y)))]; }
	float At(int X, int Y) const { return const_cast<Land*>(this)->At(X, Y); }

	struct Slope
	{
		float Height, X, Y;
	};

	Slope Look(float X, float Y) const
	{
		const int I = static_cast<int>(std::floor(X)), J = static_cast<int>(std::floor(Y));
		const float U = X - static_cast<float>(I), V = Y - static_cast<float>(J);
		const float A = At(I, J), B = At(I + 1, J), C = At(I, J + 1), D = At(I + 1, J + 1);
		return { A * (1 - U) * (1 - V) + B * U * (1 - V) + C * (1 - U) * V + D * U * V, (B - A) * (1 - V) + (D - C) * V, (C - A) * (1 - U) + (D - B) * U };
	}

	// Shares an amount between the four points around a place.
	void Add(float X, float Y, float Amount)
	{
		const int I = static_cast<int>(std::floor(X)), J = static_cast<int>(std::floor(Y));
		const float U = X - static_cast<float>(I), V = Y - static_cast<float>(J);
		At(I, J) += Amount * (1 - U) * (1 - V);
		At(I + 1, J) += Amount * U * (1 - V);
		At(I, J + 1) += Amount * (1 - U) * V;
		At(I + 1, J + 1) += Amount * U * V;
	}
};

// Smooth noise that repeats after Cells steps along X.
float Noise(float X, float Y, int Cells, uint32_t Seed)
{
	const auto Corner = [&](int I, int J)
	{
		uint32_t H = static_cast<uint32_t>((I % Cells + Cells) % Cells) * 374761393u + static_cast<uint32_t>(J + 64) * 668265263u + Seed * 2246822519u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return static_cast<float>((H ^ (H >> 16)) & 0xFFFFu) / 65535.f;
	};
	const int I = static_cast<int>(std::floor(X)), J = static_cast<int>(std::floor(Y));
	float U = X - static_cast<float>(I), V = Y - static_cast<float>(J);
	U = U * U * (3 - 2 * U);
	V = V * V * (3 - 2 * V);
	return (Corner(I, J) * (1 - U) + Corner(I + 1, J) * U) * (1 - V) + (Corner(I, J + 1) * (1 - U) + Corner(I + 1, J + 1) * U) * V;
}

Land FirstShape()
{
	Land L;
	for (int X = 0; X < Along; ++X)
	{
		const float Part = static_cast<float>(X) / static_cast<float>(Along);
		for (int Y = 0; Y <= Across; ++Y)
		{
			const float Side = static_cast<float>(Y) / static_cast<float>(Across) * 2 - 1;
			float Ridges = 0, Total = 0, Size = 1;
			for (int Octave = 0; Octave < 5; ++Octave, Size *= 0.5f)
			{
				const int Cells = 3 << Octave;
				const float N = Noise(Part * static_cast<float>(Cells), Side * 1.9f * static_cast<float>(Cells), Cells, static_cast<uint32_t>(Octave) + 7u);
				Ridges += (1 - std::fabs(2 * N - 1)) * Size;
				Total += Size;
			}
			Ridges = std::pow(Ridges / Total, 1.7f);
			// A winding valley in the middle keeps the field clear.
			const float Off = std::fabs(Side - 0.07f * std::sin(Part * Tau));
			const float Wall = std::min(1.f, std::max(0.f, (Off - 0.1f) / 0.42f)), Rise = Wall * Wall * (3 - 2 * Wall);
			L.At(X, Y) = 0.13f * Ridges + Rise * (0.16f + 0.95f * Ridges);
		}
	}
	return L;
}

// Hydraulic erosion. Each drop runs downhill, picks up soil where it is fast and drops it where it slows down.
void Rain(Land& L, int Drops)
{
	std::mt19937 Random(20261226);
	const auto Pick = [&](float Most) { return static_cast<float>(Random() & 0xFFFFFFu) / 16777216.f * Most; };
	for (int Drop = 0; Drop < Drops; ++Drop)
	{
		float X = Pick(static_cast<float>(Along)), Y = 1 + Pick(static_cast<float>(Across - 2));
		float DX = 0, DY = 0, Speed = 1, Water = 1, Soil = 0;
		for (int Step = 0; Step < 40; ++Step)
		{
			const Land::Slope Here = L.Look(X, Y);
			DX = DX * 0.1f - Here.X * 0.9f;
			DY = DY * 0.1f - Here.Y * 0.9f;
			const float Length = std::sqrt(DX * DX + DY * DY);
			if (Length < 1e-7f)
			{
				break;
			}
			DX /= Length;
			DY /= Length;
			const float NewX = X + DX, NewY = Y + DY;
			if (NewY < 1 || NewY > static_cast<float>(Across - 1))
			{
				break;
			}
			const float Fall = L.Look(NewX, NewY).Height - Here.Height; // Negative when running downhill.
			const float Room = std::max(-Fall, 0.002f) * Speed * Water * 5.f;
			if (Soil > Room || Fall > 0)
			{
				const float Left = Fall > 0 ? std::min(Fall, Soil) : (Soil - Room) * 0.3f;
				L.Add(X, Y, Left);
				Soil -= Left;
			}
			else
			{
				const float Taken = std::min((Room - Soil) * 0.3f, -Fall);
				// Spread the bite, so the water cuts gullies and not needles.
				L.Add(X, Y, -Taken * 0.5f);
				for (const float Side : { -1.f, 1.f })
				{
					L.Add(X - DY * Side, Y + DX * Side, -Taken * 0.25f);
				}
				Soil += Taken;
			}
			Speed = std::sqrt(std::max(0.f, Speed * Speed - Fall * 4.f));
			Water *= 0.985f;
			X = NewX;
			Y = NewY;
		}
	}
}
}

void BuildRidge(Builder& B)
{
	Land L = FirstShape();
	Rain(L, 26000);

	B.Use(ESurface::Land, 0x7E4636);
	const auto Make = [&](int I, int J)
	{
		const auto Place = [&](int X, int Y)
		{
			// Rows are close together near the ship and wide apart far to the sides.
			const float Side = static_cast<float>(Y) / static_cast<float>(Across) * 2 - 1;
			return Vec3{ (static_cast<float>(X) / static_cast<float>(Along) - 0.5f) * RidgeLength, Side * (0.45f + 0.55f * Side * Side) * HalfWidth, L.At(X, Y) * Tall };
		};
		const int X = I * Fine, Y = J * Fine;
		const Vec3 P = Place(X, Y), Slope = Cross(Place(X + 1, Y) - Place(X - 1, Y), Place(X, std::min(Across, Y + 1)) - Place(X, std::max(0, Y - 1)));
		return Point{ P, Unit(Slope), P.X / 640.f, P.Y / 640.f };
	};
	for (int I = 0; I < Along / Fine; ++I)
	{
		for (int J = 0; J < Across / Fine; ++J)
		{
			const Point P = Make(I, J), Q = Make(I + 1, J), R = Make(I + 1, J + 1), S = Make(I, J + 1);
			B.Triangle(P, Q, R, { 0, 0, 1 });
			B.Triangle(P, R, S, { 0, 0, 1 });
		}
	}
}
}

namespace vb
{
namespace
{
float Lump(Vec3 P)
{
	const auto Corner = [](int I, int J, int K)
	{
		uint32_t H = static_cast<uint32_t>(I + 512) * 374761393u + static_cast<uint32_t>(J + 512) * 668265263u + static_cast<uint32_t>(K + 512) * 2147483647u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return static_cast<float>((H ^ (H >> 16)) & 0xFFFFu) / 65535.f;
	};
	const int I = static_cast<int>(std::floor(P.X)), J = static_cast<int>(std::floor(P.Y)), K = static_cast<int>(std::floor(P.Z));
	const auto Soft = [](float V) { return V * V * (3 - 2 * V); };
	const float U = Soft(P.X - static_cast<float>(I)), V = Soft(P.Y - static_cast<float>(J)), W = Soft(P.Z - static_cast<float>(K));
	float Out = 0;
	for (int C = 0; C < 8; ++C)
	{
		Out += Corner(I + (C & 1), J + (C >> 1 & 1), K + (C >> 2 & 1)) * (C & 1 ? U : 1 - U) * (C >> 1 & 1 ? V : 1 - V) * (C >> 2 & 1 ? W : 1 - W);
	}
	return Out;
}
}

// A mountain of rock adrift, detailed enough to fill the screen. It fits in a ball of radius 10.
void BuildBoulder(Builder& B)
{
	constexpr int Slices = 96, Stacks = 56;
	B.PanelSize = 9.f;
	B.Use(ESurface::Rock, 0x6E6A70);
	const auto Place = [](float Around, float Up)
	{
		const Vec3 N{ std::sin(Up) * std::cos(Around), std::sin(Up) * std::sin(Around), std::cos(Up) };
		float Height = 0, Size = 1, Scale = 1.3f;
		for (int Octave = 0; Octave < 5; ++Octave, Size *= 0.52f, Scale *= 2.05f)
		{
			const float L = Lump(N * Scale + Vec3{ 3.1f, 7.7f, 1.3f });
			Height += (Octave < 1 ? L : 1 - std::fabs(2 * L - 1)) * Size; // Broad lumps, then sharp ridges.
		}
		return Vec3{ N.X * 1.0f, N.Y * 0.72f, N.Z * 0.60f } * (4.6f + 2.6f * Height);
	};
	const auto Make = [&](int Slice, int Stack)
	{
		const float Around = static_cast<float>(Slice % Slices) * Tau / Slices, Up = static_cast<float>(Stack) * Tau * 0.5f / Stacks;
		const float Near = std::max(0.02f, std::min(Tau * 0.5f - 0.02f, Up));
		const Vec3 P = Place(Around, Up);
		Vec3 N = Unit(Cross(Place(Around + 0.03f, Near) - Place(Around - 0.03f, Near), Place(Around, Near + 0.03f) - Place(Around, Near - 0.03f)));
		N = Dot(N, P) < 0.f ? N * -1.f : N;
		return Point{ P, N, static_cast<float>(Slice) / Slices * 6.f, static_cast<float>(Stack) / Stacks * 3.f };
	};
	for (int Slice = 0; Slice < Slices; ++Slice)
	{
		for (int Stack = 0; Stack < Stacks; ++Stack)
		{
			const Point P = Make(Slice, Stack), Q = Make(Slice + 1, Stack), R = Make(Slice + 1, Stack + 1), S = Make(Slice, Stack + 1);
			const Vec3 Out = P.P + Q.P + R.P + S.P;
			B.Triangle(P, Q, R, Out);
			B.Triangle(P, R, S, Out);
		}
	}
}
}
