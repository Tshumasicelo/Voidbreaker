#include "VBMeshBuilder.h"

namespace vb
{
namespace
{
// The white fighter from the combat reference.
void Vanguard(Builder& B)
{
	constexpr uint32_t White = 0xD9DCE2, Grey = 0x7C828E, Red = 0xD2272E;
	B.PanelSize = 88.f;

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

// Ship 2, from the hangar reference: a dark stealth fighter with flat facets and lit blue edges.
void Phantom(Builder& B)
{
	constexpr uint32_t Navy = 0x66718A, Deep = 0x3A4458, Edge = 0x2D8CFF;
	B.PanelSize = 90.f;
	B.Use(ESurface::Hull, Navy);
	B.Plate({ { 60, 0, 0 }, { 30, 9, 1 }, { -4, 15, 2 }, { -30, 13, 2 }, { -36, 0, 2 }, { -30, -13, 2 }, { -4, -15, 2 }, { 30, -9, 1 } }, 13, 9);
	B.Use(ESurface::Hull, Deep);
	B.Plate({ { 22, 0, 8 }, { 8, 6, 8 }, { -26, 6.5f, 8 }, { -34, 0, 8 }, { -26, -6.5f, 8 }, { 8, -6, 8 } }, 6, 4);
	B.Use(ESurface::Glass, 0x0B2440);
	B.Loft({ { 4, 2, 1, 8.4f, 2 }, { 11, 4, 4, 7.6f, 2 }, { 20, 3.8f, 3.8f, 5.8f, 2 }, { 31, 1, 1, 3.6f, 2 } }, 6, 4);
	B.Both([&]()
	{
		// Wing, blade tip and lit leading edge.
		B.Use(ESurface::Hull, Navy);
		B.Plate({ { 26, 9, 0.5f }, { -8, 44, -1 }, { -26, 62, -2 }, { -30, 60, -2 }, { -24, 38, -1 }, { -33, 22, 0 }, { -26, 12, 0.5f } }, 4, 5);
		B.Use(ESurface::Hull, Deep);
		B.Plate({ { 8, 17, 2.4f }, { -8, 34, 1.6f }, { -20, 36, 1.4f }, { -24, 20, 2 } }, 2, 2);
		B.Use(ESurface::Glow, Edge);
		B.Plate({ { 27.4f, 9.4f, 1.4f }, { -7, 45, -0.2f }, { -24, 62.4f, -1.4f }, { -26, 61.4f, -1.4f }, { -8.6f, 43.4f, -0.2f }, { 25, 9.4f, 1.4f } }, 1.1f, 0.2f);
		B.Plate({ { 20, 5.4f, 6.6f }, { -22, 9.6f, 7.6f }, { -22, 8.6f, 7.8f }, { 20, 4.6f, 6.8f } }, 0.8f, 0.1f);

		// Tall canted fins.
		B.Where = { { 0, 13, 5 }, 0, 0, 62 };
		B.Use(ESurface::Hull, Navy);
		B.Plate({ { -4, 0, 0 }, { -28, 30, 0 }, { -37, 31, 0 }, { -31, 0, 0 } }, 2.2f, 3);
		B.Use(ESurface::Glow, Edge);
		B.Plate({ { -3, 0, 0 }, { -27.4f, 30.6f, 0 }, { -29, 30.6f, 0 }, { -5, 0, 0 } }, 1.4f, 0.1f);

		// Gun pack under the wing.
		B.Use(ESurface::Hull, Steel);
		for (const float Y : { 24.f, 31.f })
		{
			B.Where = { { -2, Y, -4 } };
			B.Tube(-14, 8, 2, 1.8f, {}, 10);
			B.Tube(6, 20, 0.8f, 0.8f, {}, 8);
		}
		B.Where = {};
		B.Engine({ -33, 7, 2.6f }, 4.8f, 56, Steel, CoreBlue, 0x2F7BFF);
	});
}

// Ship 3, from the hangar reference: a broad gunship with orange trim, twin nose cannons and missile pods.
void Nova(Builder& B)
{
	constexpr uint32_t Grey = 0x8B8D92, Mid = 0x595C64, Trim = 0xE8761C;
	B.PanelSize = 84.f;
	B.Use(ESurface::Hull, Grey);
	B.Loft({ { -34, 12, 10, 1, 5 }, { -8, 14, 12, 1, 5 }, { 14, 11, 10, 0, 4 }, { 32, 7, 7, -2, 4 }, { 42, 4.4f, 4.4f, -3, 4 } }, 28, 4);
	B.Use(ESurface::Hull, Mid);
	B.Box({ -14, 0, 14 }, { 14, 8, 3.4f }, 2.4f);
	B.Box({ -20, 0, 18.4f }, { 6, 4.4f, 2 }, 1.2f);
	B.Use(ESurface::Hull, Steel);
	B.Box({ 41, 0, -5 }, { 4, 3.6f, 2.4f }, 1);
	B.Use(ESurface::Glass, 0x14304A);
	B.Loft({ { 8, 4, 1.6f, 8.6f, 4 }, { 14, 5, 5, 7.8f, 4 }, { 24, 4.6f, 5, 4.6f, 4 }, { 33, 2.4f, 2, 1.6f, 4 } }, 20, 4);
	B.Use(ESurface::Hull, Grey);
	B.Box({ 20, 0, 10.4f }, { 9, 0.7f, 0.6f }, 0.2f);
	B.Both([&]()
	{
		// Heavy engine blocks with orange intakes.
		B.Use(ESurface::Hull, Grey);
		B.Where = { { 0, 21, 3 } };
		B.Loft({ { -34, 9.4f, 9.4f, 0, 5 }, { -10, 10.4f, 10.4f, 0, 6 }, { 10, 9.4f, 9.4f, 0, 7 } }, 26, 4);
		B.Use(ESurface::Hull, Trim);
		B.Box({ 9.6f, 0, 0 }, { 1.6f, 10, 10 }, 1.4f);
		B.Use(ESurface::Hull, Steel);
		B.Box({ 11.4f, 0, 0 }, { 0.8f, 7.6f, 7.6f }, 1);
		for (int i = 0; i < 4; ++i)
		{
			B.Box({ 12.4f, 0, -5.f + 3.4f * static_cast<float>(i) }, { 0.5f, 7, 0.6f });
		}
		B.Use(ESurface::Hull, Mid);
		B.Box({ -12, 0, 10.6f }, { 12, 6, 1 }, 0.8f);
		B.Engine({ -35, 0, 0 }, 8.4f, 60, Steel, 0xFFE2B8, 0xFF7A2A);

		// Stepped wing with an orange edge.
		B.Where = { {}, 0, 0, -4 };
		B.Use(ESurface::Hull, Grey);
		B.Plate({ { 8, 28, 2 }, { -4, 62, 2 }, { -10, 68, 2 }, { -28, 68, 2 }, { -30, 28, 2 } }, 5, 4);
		B.Use(ESurface::Hull, Trim);
		B.Plate({ { 9.4f, 30, 2.6f }, { -2.6f, 63, 2.6f }, { -6, 63, 2.6f }, { 5.4f, 30, 2.6f } }, 4.6f, 0.4f);
		B.Plate({ { -8, 65, 2.6f }, { -11, 69, 2.6f }, { -28, 69, 2.6f }, { -28, 65, 2.6f } }, 4.8f, 0.4f);
		B.Use(ESurface::Hull, Mid);
		B.Plate({ { -8, 34, 5 }, { -12, 56, 5 }, { -26, 56, 5 }, { -26, 34, 5 } }, 1.8f, 0.8f);

		// Two four-tube missile pods under each wing.
		for (const float Y : { 40.f, 56.f })
		{
			B.Where = { { -8, Y, -9 } };
			B.Use(ESurface::Hull, Mid);
			B.Box({ 0, 0, 0 }, { 12, 5.4f, 5 }, 1);
			B.Use(ESurface::Hull, Steel);
			B.Box({ -2, 0, 6 }, { 5, 1.4f, 2 }, 0.4f);
			B.Use(ESurface::Glow, 0xFF6A2A);
			for (const float Side : { -2.4f, 2.4f })
			{
				B.Tube(11.6f, 12.4f, 1.7f, 1.7f, { 0, Side, 2.2f }, 10);
				B.Tube(11.6f, 12.4f, 1.7f, 1.7f, { 0, Side, -2.2f }, 10);
			}
		}

		// Nose cannon.
		B.Where = { { 0, 11, -6 } };
		B.Use(ESurface::Hull, Steel);
		B.Tube(-6, 24, 3.4f, 3, {}, 14);
		B.Tube(22, 48, 1.7f, 1.7f, {}, 12);
		B.Tube(42, 49, 2.6f, 2.6f, {}, 12);

		// Upright fin with an orange cap.
		B.Where = { { 0, 21, 12 }, 0, 0, 78 };
		B.Use(ESurface::Hull, Grey);
		B.Plate({ { -8, 0, 0 }, { -24, 26, 0 }, { -36, 28, 0 }, { -32, 0, 0 } }, 3, 2);
		B.Use(ESurface::Hull, Trim);
		B.Plate({ { -21.6f, 22, 0 }, { -24.6f, 27, 0 }, { -36.6f, 29, 0 }, { -35.6f, 24, 0 } }, 3.6f, 0.4f);
		B.Where = {};
	});
}

// Ship 4, from the hangar reference: a grown alien body gripped by curved claws, lit violet from inside.
void Eclipse(Builder& B)
{
	constexpr uint32_t Shell = 0x958CAA, Dark = 0x4A4358, Violet = 0xB04BFF;
	B.PanelSize = 130.f;
	B.Use(ESurface::Alien, Shell);
	B.Loft({ { -36, 3, 3, 4, 2 }, { -22, 10, 8, 4, 2.2f }, { -2, 13, 10, 2, 2.2f }, { 18, 9, 7.4f, -1, 2.1f }, { 36, 4, 3.6f, -5, 2 }, { 48, 0.8f, 0.8f, -8, 2 } }, 26, 5);
	B.Use(ESurface::Glass, 0x1A0F2E);
	B.Loft({ { -8, 3, 2, 10.6f, 2 }, { 2, 6.4f, 6, 9, 2 }, { 14, 5.8f, 5.6f, 6, 2 }, { 27, 2, 2, 1.4f, 2 } }, 22, 5);
	B.Use(ESurface::Glow, Violet);
	B.Ball({ 38, 0, -2.6f }, 1.7f, 12, 8);
	B.Both([&]()
	{
		B.Use(ESurface::Glow, 0xFF4BD8);
		B.Ball({ 30, 4.6f, 0.4f }, 1.5f, 12, 8);

		// Front claw, side claw and rear horn.
		B.Use(ESurface::Alien, Shell);
		B.Horn({ { { -4, 9, 5 }, 8, 6 }, { { 4, 30, 14 }, 9, 5 }, { { 26, 45, 8 }, 7, 4 }, { { 46, 38, -4 }, 4, 2.6f }, { { 58, 26, -12 }, 0.4f, 0.4f } });
		B.Horn({ { { -14, 9, 4 }, 8, 5 }, { { -20, 34, 9 }, 9, 4.4f }, { { -8, 56, 2 }, 6, 3.4f }, { { 12, 62, -9 }, 0.4f, 0.4f } });
		B.Horn({ { { -20, 7, 8 }, 6, 4 }, { { -34, 17, 21 }, 6, 3.4f }, { { -52, 24, 32 }, 3.4f, 2 }, { { -68, 24, 38 }, 0.4f, 0.4f } });
		B.Use(ESurface::Alien, Dark);
		B.Horn({ { { -10, 8, 9 }, 5, 3 }, { { -8, 26, 19.5f }, 5.4f, 2 }, { { 14, 43, 13.6f }, 4, 1.8f }, { { 34, 42, 4 }, 0.6f, 0.6f } });

		// Light along the inside of the claws.
		B.Use(ESurface::Glow, Violet);
		B.Horn({ { { 2, 20, 8 }, 1, 1 }, { { 18, 33.4f, 8 }, 1.2f, 1.2f }, { { 38, 34, -1 }, 0.9f, 0.9f }, { { 50, 28, -8 }, 0.2f, 0.2f } }, 8, 4);
		B.Horn({ { { -14, 22, 4.6f }, 1, 1 }, { { -10, 42, 4.6f }, 1.2f, 1.2f }, { { 2, 53, -2 }, 0.3f, 0.3f } }, 8, 4);
		B.Use(ESurface::Flame, 0x8A2BFF);
		B.Flame({ -30, 9, 5 }, 4.4f, 58);
		B.Use(ESurface::Glow, 0xE3B8FF);
		B.Ball({ -29, 9, 5 }, 3, 12, 8);
	});
}

// Ship 5, from the hangar reference: black shards held in the air around a burning core.
void Aetherion(Builder& B)
{
	constexpr uint32_t Shard = 0x77718E, Dark = 0x47425A;
	B.PanelSize = 130.f;

	// The core and its rings.
	B.Use(ESurface::Glow, 0xDDF4FF);
	B.Ball({}, 6.4f, 22, 14);
	B.Use(ESurface::Alien, Dark);
	B.Loft({ { -9, 12, 12, 0, 2 }, { -6, 14.6f, 14.6f, 0, 2 }, { -2, 12.6f, 12.6f, 0, 2 } }, 26, 2, false);
	B.Loft({ { 2, 12.6f, 12.6f, 0, 2 }, { 6, 14.6f, 14.6f, 0, 2 }, { 9, 12, 12, 0, 2 } }, 26, 2, false);
	B.Use(ESurface::Glow, 0x4F9BFF);
	B.Hoop({ 0, 0, 0 }, 9.6f, 10.8f, 1, 30);
	B.Where = { {}, 0, 0, 90 };
	B.Hoop({ 0, 0, 0 }, 9.6f, 10.8f, 1, 30);
	B.Where = {};

	// Prow.
	B.Use(ESurface::Alien, Shard);
	B.Plate({ { 14, -7, 3 }, { 64, 0, 0 }, { 14, 7, 3 }, { 8, 0, 4 } }, 8, 4);
	B.Use(ESurface::Glow, 0xA45BFF);
	B.Plate({ { 18, -1, 7.4f }, { 46, 0, 3.6f }, { 18, 1, 7.4f }, { 15, 0, 7.6f } }, 1, 0.1f);

	// Shards, long and short, fanned around the core.
	const struct { float Turn, Out, Lift, Length, Width, Roll; } Shards[] = {
		{ 38, 16, 2, 52, 11, 8 }, { 72, 17, 5, 60, 12, 16 }, { 104, 17, 9, 66, 12, 24 }, { 134, 16, 13, 62, 11, 34 }, { 160, 14, 18, 50, 9, 48 },
		{ 58, 20, -7, 34, 7, -20 }, { 92, 20, -9, 40, 8, -26 }, { 124, 20, -7, 42, 8, -20 }, { 152, 18, -3, 38, 7, -10 },
	};
	B.Both([&]()
	{
		for (const auto& S : Shards)
		{
			const float Turn = S.Turn * Tau / 360.f;
			B.Where = { { std::cos(Turn) * S.Out, std::sin(Turn) * S.Out, S.Lift }, S.Turn, S.Lift * 0.9f, S.Roll };
			const float L = S.Length, W = S.Width;
			B.Use(ESurface::Alien, S.Lift > 0 ? Shard : Dark);
			B.Plate({ { 0, -W * 0.3f, 0 }, { L * 0.35f, -W * 0.62f, 0 }, { L, 0, 0 }, { L * 0.62f, W * 0.34f, 0 }, { L * 0.5f, W * 0.2f, 0 }, { L * 0.3f, W * 0.55f, 0 }, { 2, W * 0.36f, 0 } }, 6, 3.6f);
			B.Use(ESurface::Glow, S.Lift > 0 ? 0xA45BFF : 0x4F9BFF);
			B.Plate({ { 1, -0.5f, 3 }, { L * 0.3f, -1.2f, 3.1f }, { L * 0.46f, 0.6f, 3 }, { L * 0.72f, -0.2f, 2.2f }, { L * 0.45f, 1.6f, 3 }, { L * 0.3f, -0.2f, 3.1f }, { 1, 0.5f, 3 } }, 1, 0.05f);
		}

		// Arcs jumping from the core to the shards.
		B.Where = {};
		B.Use(ESurface::Glow, 0xB98CFF);
		B.Horn({ { { 2, 10, 4 }, 0.5f, 0.5f }, { { 9, 20, 9 }, 0.5f, 0.5f }, { { 2, 28, 5 }, 0.5f, 0.5f }, { { 10, 38, 10 }, 0.4f, 0.4f }, { { 4, 48, 6 }, 0.1f, 0.1f } }, 6, 3);
		B.Horn({ { { -8, 9, 6 }, 0.5f, 0.5f }, { { -14, 18, 14 }, 0.5f, 0.5f }, { { -24, 20, 12 }, 0.5f, 0.5f }, { { -30, 32, 20 }, 0.4f, 0.4f }, { { -42, 34, 18 }, 0.1f, 0.1f } }, 6, 3);
		B.Use(ESurface::Flame, 0x6A4BFF);
		B.Flame({ -14, 6, 3 }, 5, 74);
	});
	B.Use(ESurface::Flame, 0x4F9BFF);
	B.Flame({ -10, 0, 0 }, 8, 60);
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
	constexpr uint32_t Dark = 0x77727F, Plate = 0x9A95A3, Violet = 0xC77BFF;
	B.PanelSize = 250.f;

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
				B.Use(ESurface::Alien, i % 2 ? Plate : 0x847E8C);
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
	if (BuildFleet(B, Model))
	{
		return B.Out;
	}
	switch (Model)
	{
	case EModel::Vanguard: Vanguard(B); break;
	case EModel::Phantom: Phantom(B); break;
	case EModel::Nova: Nova(B); break;
	case EModel::Eclipse: Eclipse(B); break;
	case EModel::Aetherion: Aetherion(B); break;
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
	case EModel::Asteroid: B.PanelSize = 24.f; B.Use(ESurface::Rock, 0x8A8296); B.Ball({}, 10, 13, 9, 0.11f); break;
	// Round enough that no corners show when a world fills the screen. The tint tells the three apart.
	case EModel::Planet: B.Use(ESurface::Planet, 0xFFFFFF); B.Ball({}, 10, 128, 64); break;
	case EModel::PlanetRed: B.Use(ESurface::Planet, 0xFF4000); B.Ball({}, 10, 128, 64); break;
	case EModel::PlanetTeal: B.Use(ESurface::Planet, 0x00FFC0); B.Ball({}, 10, 128, 64); break;
	case EModel::Hangar: BuildHangar(B); break;
	case EModel::Sky: B.Use(ESurface::Sky, 0xFFFFFF); B.Ball({}, 10, 48, 24, 0.f, true); break;
	default: break;
	}
	return B.Out;
}
}
