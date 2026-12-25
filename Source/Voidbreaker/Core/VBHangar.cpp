#include "VBMeshBuilder.h"

namespace vb
{
// The bay from the menu reference. The ship stands at the origin on a lit pad, the camera looks along +X,
// and a wide window at the far end opens onto space.
void BuildHangar(Builder& B)
{
	constexpr uint32_t Wall = 0x4E5866, Frame = 0x39424F, Floor = 0x343C48, Lamp = 0xF2FAFF, Cyan = 0x36E5F2, Amber = 0xFFA24A;
	constexpr float Ground = -46.f, Far = 330.f;
	B.PanelSize = 230.f;

	// Floor, with seams of light running toward the window.
	B.Use(ESurface::Hull, Floor);
	B.Box({ 20, 0, Ground - 6 }, { 460, 420, 5 });
	for (const float Y : { -262.f, -176.f, 176.f, 262.f })
	{
		B.Use(ESurface::Hull, Steel);
		B.Box({ 20, Y, Ground - 0.6f }, { 440, 7, 0.8f });
		for (int i = 0; i < 9; ++i)
		{
			B.Use(ESurface::Glow, i % 2 ? Cyan : Lamp);
			B.Box({ -300.f + static_cast<float>(i) * 78.f, Y, Ground + 0.4f }, { 15, 2.2f, 0.6f }, 0.4f);
		}
	}

	// Eight-sided pad with a lit rim and hover rings under the ship.
	const auto Octagon = [&](float Radius, float Z)
	{
		std::vector<Vec3> Out;
		for (int i = 0; i < 8; ++i)
		{
			const float Turn = (static_cast<float>(i) + 0.5f) / 8.f * Tau;
			Out.push_back({ std::cos(Turn) * Radius, std::sin(Turn) * Radius, Z });
		}
		return Out;
	};
	B.PanelSize = 120.f;
	B.Use(ESurface::Hull, Frame);
	B.Plate(Octagon(136, Ground + 1), 12, 14);
	B.Use(ESurface::Hull, Wall);
	B.Plate(Octagon(112, Ground + 7), 6, 7);
	B.Use(ESurface::Hull, Floor);
	B.Hoop({ 0, 0, Ground + 10.6f }, 64, 72, 1.4f, 48);
	B.Use(ESurface::Glow, Cyan);
	B.Hoop({ 0, 0, Ground + 11 }, 74, 75.6f, 1, 64);
	for (int i = 0; i < 8; ++i)
	{
		const float Turn = static_cast<float>(i) / 8.f * Tau;
		B.Where = { { std::cos(Turn) * 122.f, std::sin(Turn) * 122.f, Ground + 5.4f }, static_cast<float>(i) * 45.f };
		B.Use(ESurface::Glow, i % 2 ? Lamp : Cyan);
		B.Box({}, { 3, 20, 1.6f }, 1);
	}
	B.Where = {};
	B.Use(ESurface::Flame, Cyan);
	for (const float X : { -22.f, 20.f })
	{
		for (int i = 0; i < 4; ++i)
		{
			B.Hoop({ X, 0, Ground + 15.f + static_cast<float>(i) * 5.f }, 13.f - static_cast<float>(i) * 1.6f, 14.4f - static_cast<float>(i) * 1.6f, 0.7f, 36);
		}
	}

	// Window: a thick cut-corner frame with an inner line of light. The opening shows the sky.
	const auto Outline = [&](float W, float Low, float High, float Cut)
	{
		return std::vector<Vec3>{ { -W + Cut, Low, 0 }, { W - Cut, Low, 0 }, { W, Low + Cut, 0 }, { W, High - Cut, 0 },
			{ W - Cut, High, 0 }, { -W + Cut, High, 0 }, { -W, High - Cut, 0 }, { -W, Low + Cut, 0 } };
	};
	const auto Rim = [&](const std::vector<Vec3>& In, const std::vector<Vec3>& Out, float X, float Depth)
	{
		for (size_t i = 0; i < In.size(); ++i)
		{
			const size_t Next = (i + 1) % In.size();
			const auto At = [&](const Vec3& P, float D) { return Vec3{ X + D, P.X, P.Y }; };
			const Vec3 Middle = (At(In[i], 0) + At(In[Next], 0) + At(Out[i], 0) + At(Out[Next], 0)) * 0.25f + Vec3{ Depth * 0.5f, 0, 0 };
			B.Quad(At(In[i], 0), At(In[Next], 0), At(Out[Next], 0), At(Out[i], 0), Middle);
			B.Quad(At(In[i], 0), At(In[Next], 0), At(In[Next], Depth), At(In[i], Depth), Middle);
			B.Quad(At(Out[i], 0), At(Out[Next], 0), At(Out[Next], Depth), At(Out[i], Depth), Middle);
		}
	};
	B.PanelSize = 170.f;
	B.Use(ESurface::Hull, Wall);
	Rim(Outline(272, Ground + 26, 158, 44), Outline(470, Ground - 10, 330, 60), Far, 30);
	B.Use(ESurface::Hull, Frame);
	Rim(Outline(262, Ground + 32, 152, 42), Outline(284, Ground + 14, 170, 48), Far - 12, 24);
	B.Use(ESurface::Glow, 0x3FD4F5);
	Rim(Outline(258, Ground + 35, 149, 41), Outline(262, Ground + 31, 153, 43), Far - 14, 6);

	// Leaning side walls with ribs, pipes and lamps.
	B.Both([&]()
	{
		B.Where = { { 0, 372, 60 }, 0, 0, 74 };
		B.PanelSize = 190.f;
		B.Use(ESurface::Hull, Wall);
		B.Box({ 0, 0, 14 }, { 360, 190, 8 });
		for (int i = 0; i < 6; ++i)
		{
			const float X = -290.f + static_cast<float>(i) * 116.f;
			B.Use(ESurface::Hull, Frame);
			B.Box({ X, 0, 1 }, { 15, 190, 14 }, 7);
			B.Use(ESurface::Glow, i % 2 ? Amber : Cyan);
			B.Box({ X, 12, -13.4f }, { 2, i % 2 ? 22.f : 44.f, 1.2f }, 0.6f);
			B.Use(ESurface::Alien, 0x4A5260);
			B.Box({ X + 58, -30, 3 }, { 30, 26, 7 }, 5);
			B.Box({ X + 58, 56, 4 }, { 34, 34, 6 }, 5);
		}
		B.Use(ESurface::Hull, Steel);
		for (const float Y : { -66.f, -76.f, 104.f })
		{
			B.Tube(-350, 340, 4, 4, { 0, Y, -3 }, 10);
		}

		// Walkway with a rail.
		B.Where = {};
		B.Use(ESurface::Hull, Frame);
		B.Box({ 30, 316, 26 }, { 330, 28, 3 }, 1);
		B.Use(ESurface::Hull, 0xB8862B);
		B.Box({ 30, 289, 46 }, { 330, 1.2f, 1.2f });
		B.Box({ 30, 289, 37 }, { 330, 0.8f, 0.8f });
		for (int i = 0; i < 12; ++i)
		{
			B.Box({ -290.f + static_cast<float>(i) * 58.f, 289, 37 }, { 1, 1, 9 });
		}

		// Ceiling beams and lamps.
		B.Use(ESurface::Hull, Frame);
		B.Box({ 0, 150, 214 }, { 350, 16, 12 }, 5);
		B.Box({ 0, 262, 206 }, { 350, 12, 12 }, 5);
		B.Use(ESurface::Glow, Lamp);
		for (int i = 0; i < 5; ++i)
		{
			B.Box({ -230.f + static_cast<float>(i) * 118.f, 96, 205 }, { 36, 6, 2 }, 1);
		}

		// Maintenance arm: base, two sections and a gripper reaching toward the ship.
		B.PanelSize = 90.f;
		const Vec3 Foot{ 66, 192, Ground }, Elbow{ 86, 168, 78 }, Wrist{ 52, 108, 62 };
		B.Use(ESurface::Hull, 0x6C7685);
		B.Loft({ { Foot.X - 24, 20, 12, Ground + 8, 5 }, { Foot.X + 24, 20, 12, Ground + 8, 5 } }, 20, 1);
		B.Where = { Foot };
		B.Box({ 0, 0, 10 }, { 26, 26, 10 }, 6);
		B.Box({ 0, 0, 28 }, { 17, 17, 9 }, 5);
		B.Where = {};
		const auto Limb = [&](Vec3 From, Vec3 To, float Thick)
		{
			B.Use(ESurface::Hull, 0x7C8795);
			B.Horn({ { From, Thick, Thick * 0.8f }, { (From + To) * 0.5f, Thick * 1.2f, Thick }, { To, Thick * 0.8f, Thick * 0.7f } }, 8, 4);
			B.Use(ESurface::Hull, Steel);
			B.Horn({ { From + Vec3{ 0, 0, Thick * 1.3f }, 2, 2 }, { (From + To) * 0.5f + Vec3{ 0, 0, Thick * 1.7f }, 2, 2 }, { To + Vec3{ 0, 0, Thick }, 2, 2 } }, 8, 3);
		};
		const auto Joint = [&](Vec3 At, float R)
		{
			B.Use(ESurface::Hull, Steel);
			B.Ball(At, R, 18, 12);
			B.Use(ESurface::Hull, 0x9AA4B0);
			B.Tube(At.X - R * 1.15f, At.X + R * 1.15f, R * 0.62f, R * 0.62f, { 0, At.Y, At.Z }, 16);
			B.Use(ESurface::Glow, Amber);
			B.Tube(At.X - R * 1.22f, At.X - R * 1.15f, R * 0.3f, R * 0.3f, { 0, At.Y, At.Z }, 12);
		};
		Joint(Foot + Vec3{ 0, 0, 44 }, 14);
		Limb(Foot + Vec3{ 0, 0, 44 }, Elbow, 9);
		Joint(Elbow, 12);
		Limb(Elbow, Wrist, 7);
		Joint(Wrist, 8);
		B.Use(ESurface::Hull, 0x8D97A3);
		for (const float Side : { -1.f, 1.f })
		{
			B.Horn({ { Wrist + Vec3{ Side * 4.f, -4, -4 }, 2.8f, 2.2f }, { Wrist + Vec3{ Side * 12.f, -16, -10 }, 2.4f, 2 }, { Wrist + Vec3{ Side * 7.f, -28, -20 }, 0.6f, 0.6f } }, 8, 4);
		}

		// Crates and a work cart.
		B.Use(ESurface::Hull, 0x59626E);
		B.Box({ 214, 196, Ground + 13 }, { 19, 24, 13 }, 3);
		B.Box({ 214, 190, Ground + 35 }, { 14, 17, 9 }, 3);
		B.Use(ESurface::Hull, 0x8A6A2C);
		B.Box({ 240, 148, Ground + 10 }, { 14, 16, 10 }, 2);
		B.Use(ESurface::Glow, Cyan);
		B.Box({ 194.6f, 196, Ground + 15 }, { 0.6f, 10, 1.4f });
	});

	// Ceiling.
	B.Where = {};
	B.PanelSize = 210.f;
	B.Use(ESurface::Hull, Frame);
	B.Box({ 0, 0, 238 }, { 360, 420, 8 });
	for (int i = 0; i < 5; ++i)
	{
		B.Box({ -260.f + static_cast<float>(i) * 130.f, 0, 222 }, { 10, 330, 10 }, 4);
	}
}
}
