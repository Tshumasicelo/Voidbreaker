#include "VBMeshBuilder.h"

namespace vb
{
namespace
{
constexpr uint32_t Violet = 0xB04BFF, Ember = 0xFF6A2A, HotCore = 0xFFC08A, HotFlame = 0xFF5A1E;

// A row of the same part around a circle that faces forward.
template <typename F>
void Around(Builder& B, int Count, F Part, float From = 0.f)
{
	for (int i = 0; i < Count; ++i)
	{
		B.Where = { {}, 0, 0, From + 360.f * static_cast<float>(i) / static_cast<float>(Count) };
		Part(i);
	}
	B.Where = {};
}

// ---- Enemies ----

// AI attack drone: a small eye held by three fins.
void Drone(Builder& B)
{
	B.PanelSize = 40.f;
	B.Use(ESurface::Alien, 0x6D7C86);
	B.Ball({}, 7, 18, 12);
	B.Use(ESurface::Hull, Steel);
	B.Tube(3.5f, 7.6f, 5, 4, {}, 14);
	B.Use(ESurface::Glow, 0xFF3B4E);
	B.Ball({ 6.4f, 0, 0 }, 2.7f, 14, 8);
	Around(B, 3, [&](int)
	{
		B.Use(ESurface::Hull, 0x39A7A0);
		B.Plate({ { 5, 6, 0 }, { 10, 15, 0 }, { -5, 18, 0 }, { -8, 6, 0 } }, 2, 1.6f);
		B.Use(ESurface::Glow, 0x36E5F2);
		B.Plate({ { 9.4f, 15, 0 }, { -4, 18, 0 }, { -4.6f, 16.8f, 0 }, { 8.2f, 14, 0 } }, 2.4f, 0.1f);
	}, 90.f);
	B.Engine({ -7, 0, 0 }, 2.6f, 16, Steel, 0xFF9AA4, 0xFF3B4E);
}

// Robotic interceptor: a spear with swept blades.
void Interceptor(Builder& B)
{
	B.PanelSize = 50.f;
	B.Use(ESurface::Hull, 0xA9B2BE);
	B.Loft({ { -20, 3.4f, 3, 0, 4 }, { -4, 5, 4, 0, 4 }, { 16, 3.4f, 2.8f, 0, 3 }, { 40, 0.4f, 0.4f, 0, 2 } }, 18, 4);
	B.Use(ESurface::Glow, 0xFF3B4E);
	B.Plate({ { -4, -0.8f, 4.2f }, { 22, -0.4f, 2.6f }, { 22, 0.4f, 2.6f }, { -4, 0.8f, 4.2f } }, 0.8f, 0.1f);
	B.Both([&]()
	{
		B.Use(ESurface::Hull, 0xC22638);
		B.Plate({ { 12, 3, 0 }, { -10, 20, 1 }, { -24, 23, 1 }, { -14, 12, 0.5f }, { -16, 3, 0 } }, 2, 1.8f);
		B.Use(ESurface::Hull, Steel);
		B.Plate({ { 2, 5, 1.6f }, { -10, 14, 1.8f }, { -14, 12, 1.8f }, { -12, 5, 1.6f } }, 1.2f, 0.6f);
		B.Engine({ -18, 4, 0 }, 2.8f, 34, Steel, HotCore, HotFlame);
	});
}

// Cybernetic soldier in a jet harness, leaning forward.
void CyberTrooper(Builder& B)
{
	constexpr uint32_t Armour = 0x8D97A6, Under = 0x343B47, Glow = 0xFF8A36;
	B.PanelSize = 34.f;
	B.Where = { {}, 0, -58 };
	B.Use(ESurface::Hull, Armour);
	B.Loft({ { -6, 4.4f, 3.4f, 0, 4 }, { 2, 6.4f, 4.4f, 0, 4 }, { 10, 7.4f, 4.6f, 0.4f, 4 }, { 13, 4, 3, 0.4f, 3 } }, 18, 3); // Chest.
	B.Ball({ 18, 0, 1 }, 3.8f, 16, 10);
	B.Use(ESurface::Glow, Glow);
	B.Box({ 18.4f, 0, 4 }, { 0.9f, 2.7f, 0.8f }, 0.2f); // Visor.
	B.Box({ 6, 0, 5 }, { 1.4f, 1.4f, 0.6f }, 0.4f);
	B.Use(ESurface::Hull, Under);
	B.Box({ 5, 0, -5.4f }, { 6.4f, 5, 2.6f }, 1.4f); // Pack.
	B.Both([&]()
	{
		B.Use(ESurface::Hull, 0xB84A22);
		B.Ball({ 10, 9.4f, 0.4f }, 3.8f, 14, 8);
		B.Use(ESurface::Hull, Under);
		B.Horn({ { { 9, 10, 0 }, 2, 2 }, { { 2, 13, 3 }, 2, 2 }, { { 4, 8, 9 }, 1.7f, 1.7f } }, 10, 4);
		B.Use(ESurface::Hull, Armour);
		B.Horn({ { { -5, 3.4f, 0 }, 2.8f, 2.8f }, { { -14, 4.6f, 1.6f }, 2.7f, 2.7f }, { { -25, 5, -2 }, 2, 2 } }, 12, 4);
		B.Engine({ -1, 3.4f, -7 }, 2.4f, 24, Steel, HotCore, HotFlame);
	});
	B.Use(ESurface::Hull, Steel); // Rifle.
	B.Where = {};
	B.Box({ 13, 0, -6 }, { 9, 2, 2 }, 0.6f);
	B.Tube(20, 32, 1, 1, { 0, 0, -6 }, 10);
	B.Use(ESurface::Glow, Violet);
	B.Tube(32, 32.6f, 1.1f, 1.1f, { 0, 0, -6 }, 10);
}

// Alien security craft. Its shield is a separate effect.
void Sentinel(Builder& B)
{
	B.PanelSize = 80.f;
	B.Use(ESurface::Alien, 0x8792A0);
	B.Loft({ { -24, 7, 6, 0, 3 }, { -8, 12, 10, 0, 3 }, { 8, 11, 9, 0, 3 }, { 18, 6, 5, 0, 3 } }, 22, 4);
	B.Use(ESurface::Glow, 0x36E5F2);
	B.Tube(17, 19, 4, 3.4f, {}, 18);
	B.Both([&]()
	{
		B.Use(ESurface::Hull, 0x2E6E8E);
		B.Horn({ { { -14, 10, 0 }, 7, 4 }, { { -6, 26, 0 }, 7, 4.6f }, { { 14, 31, 0 }, 5, 3.6f }, { { 28, 24, 0 }, 0.6f, 0.6f } });
		B.Use(ESurface::Glow, 0x36E5F2);
		B.Horn({ { { -2, 20, 3.8f }, 0.9f, 0.9f }, { { 12, 26, 3.4f }, 1, 1 }, { { 22, 23, 1.6f }, 0.2f, 0.2f } }, 8, 4);
		B.Use(ESurface::Hull, Steel);
		B.Tube(4, 26, 1.8f, 1.5f, { 0, 8, -6 }, 12);
		B.Engine({ -24, 5, 0 }, 3.6f, 24, Steel, CoreBlue, 0x2FA8FF);
	});
}

// Elite guard: black and gold, four blades and a crown of light.
void Praetorian(Builder& B)
{
	constexpr uint32_t Gold = 0xD9A23C;
	B.PanelSize = 70.f;
	B.Use(ESurface::Alien, 0x5C5570);
	B.Loft({ { -26, 5, 5, 0, 3 }, { -10, 9, 8, 0.6f, 3 }, { 10, 7.4f, 6.4f, 0, 2.6f }, { 30, 2.6f, 2.4f, -1, 2.2f }, { 40, 0.4f, 0.4f, -1.6f, 2 } }, 22, 4);
	B.Use(ESurface::Glow, 0xFF4BD8);
	B.Ball({ 12, 0, 5 }, 3.2f, 16, 10);
	B.Both([&]()
	{
		for (const float Side : { 1.f, -1.f })
		{
			B.Where = { { 0, 7, Side * 3.f }, 0, 0, Side * 24.f };
			B.Use(ESurface::Hull, Gold);
			B.Plate({ { 8, 0, 0 }, { 18, 24, 0 }, { 34, 32, 0 }, { 4, 34, 0 }, { -16, 22, 0 }, { -12, 0, 0 } }, 2.6f, 2.4f);
			B.Use(ESurface::Alien, 0x3A344A);
			B.Plate({ { 3, 6, 1.6f }, { 9, 22, 1.6f }, { -5, 24, 1.6f }, { -9, 8, 1.6f } }, 1.8f, 0.8f);
			B.Use(ESurface::Glow, Violet);
			B.Plate({ { 17, 24.6f, 0 }, { 32, 32, 0 }, { 30, 32.6f, 0 }, { 15, 26, 0 } }, 3, 0.1f);
		}
		B.Where = {};
		B.Engine({ -26, 3.8f, 0 }, 3, 34, Steel, 0xE3B8FF, 0x9A3BFF);
	});
}

// ---- Mini-bosses ----

// A ring that crushes asteroids, burning in the middle.
void CinderWarden(Builder& B)
{
	B.PanelSize = 110.f;
	for (int i = 0; i < 10; ++i)
	{
		B.Where = { {}, 36.f * static_cast<float>(i) };
		B.Use(ESurface::Hull, i % 2 ? 0x6A5A55 : 0x8A4A34);
		B.Plate({ { 52, -17, 0 }, { 88, -25, 0 }, { 96, 0, 0 }, { 88, 25, 0 }, { 52, 17, 0 } }, 34, 9);
		B.Use(ESurface::Hull, Steel);
		B.Plate({ { 34, -5, 0 }, { 54, -12, 0 }, { 54, 12, 0 }, { 34, 5, 0 } }, 18, 4); // Teeth.
		B.Use(ESurface::Glow, Ember);
		B.Box({ 74, 0, 17.4f }, { 9, 2.4f, 0.8f }, 0.4f);
		B.Box({ 70, 21, 0 }, { 14, 1, 5 }, 0.4f);
	}
	B.Where = {};
	B.Use(ESurface::Glow, 0xC0702E);
	B.Ball({}, 17, 26, 16);
	B.Use(ESurface::Hull, Steel);
	B.Hoop({}, 20, 25, 7, 36);
	for (const float Yaw : { 45.f, 135.f, 225.f, 315.f })
	{
		B.Where = { {}, Yaw };
		B.Use(ESurface::Hull, 0x4A4442);
		B.Box({ 100, 0, 0 }, { 14, 10, 10 }, 4);
		B.Use(ESurface::Flame, HotFlame);
		B.Where = { { std::cos(Yaw * Tau / 360.f) * 114.f, std::sin(Yaw * Tau / 360.f) * 114.f, 0 }, Yaw + 180.f };
		B.Flame({}, 7, 34);
	}
	B.Where = {};
}

// An assembly arm on rails, with a press for a fist.
void FoundryColossus(Builder& B)
{
	constexpr uint32_t Yellow = 0xC98A1E, Iron = 0x59606B;
	B.PanelSize = 110.f;
	B.Use(ESurface::Hull, Iron);
	B.Box({ -46, 0, 6 }, { 15, 190, 9 }, 4); // Rail.
	B.Box({ -46, 0, 30 }, { 9, 190, 5 }, 2);
	B.Loft({ { -66, 44, 36, 8, 6 }, { -20, 50, 42, 8, 6 }, { 14, 40, 34, 6, 6 } }, 28, 3);
	B.Use(ESurface::Hull, Yellow);
	B.Box({ -22, 0, 54 }, { 34, 26, 9 }, 6);
	B.Plate({ { 16, -36, 24 }, { 34, -26, 22 }, { 34, 26, 22 }, { 16, 36, 24 } }, 9, 3);
	B.Use(ESurface::Glow, Ember);
	B.Box({ 16, 0, 8 }, { 2, 26, 7 }, 1);
	B.Tube(-24, -20, 13, 13, { 0, 0, 66 }, 20);
	B.Both([&]()
	{
		B.Use(ESurface::Hull, Yellow);
		B.Ball({ -14, 62, 14 }, 18, 20, 12);
		B.Horn({ { { -14, 62, 14 }, 12, 12 }, { { 10, 92, 20 }, 11, 11 }, { { 46, 88, 8 }, 10, 10 } }, 12, 5);
		B.Use(ESurface::Hull, Steel);
		B.Horn({ { { -14, 62, 30 }, 4, 4 }, { { 14, 98, 34 }, 4, 4 }, { { 46, 90, 20 }, 4, 4 } }, 10, 5);
		B.Use(ESurface::Hull, Iron);
		B.Box({ 62, 87, 4 }, { 20, 24, 18 }, 6); // Press.
		B.Use(ESurface::Glow, Ember);
		B.Box({ 83, 87, 4 }, { 1, 17, 3 }, 0.4f);
		B.Use(ESurface::Hull, Steel);
		B.Tube(-86, -60, 9, 9, { 0, 24, 40 }, 16);
		B.Tube(-86, -60, 9, 9, { 0, 24, 14 }, 16);
	});
}

// An eyeless living frigate that is mostly mouth.
void MawHerald(Builder& B)
{
	constexpr uint32_t Flesh = 0x7A5A78, Shell = 0x4B4358;
	B.PanelSize = 120.f;
	B.Use(ESurface::Alien, Flesh);
	B.Loft({ { -130, 5, 5, 26, 2 }, { -86, 26, 22, 14, 2.2f }, { -30, 54, 42, 2, 2.2f }, { 20, 62, 46, -2, 2.2f }, { 46, 54, 40, -2, 2.2f } }, 32, 5);
	B.Use(ESurface::Glow, 0x3E9A70);
	B.Tube(42, 47, 42, 30, { 0, 0, -2 }, 28);
	B.Use(ESurface::Hull, 0x120E1A);
	B.Tube(46, 48, 30, 20, { 0, 0, -2 }, 28);
	Around(B, 14, [&](int i)
	{
		B.Use(ESurface::Hull, 0xC9BFA8);
		const float Long = i % 2 ? 40.f : 28.f;
		B.Horn({ { { 42, 48, -2 }, 5, 5 }, { { 42 + Long * 0.6f, 50, -2 }, 4, 4 }, { { 42 + Long, 32, -2 }, 0.4f, 0.4f } }, 8, 4);
	});
	B.Both([&]()
	{
		B.Use(ESurface::Alien, Shell);
		B.Horn({ { { -40, 44, 14 }, 16, 7 }, { { -30, 92, 30 }, 13, 5 }, { { -70, 132, 26 }, 7, 3 }, { { -116, 140, 8 }, 0.5f, 0.5f } });
		B.Horn({ { { -20, 46, -16 }, 13, 6 }, { { -4, 84, -30 }, 10, 4 }, { { 24, 108, -44 }, 0.5f, 0.5f } });
		B.Horn({ { { -84, 18, 22 }, 9, 5 }, { { -110, 40, 50 }, 7, 3 }, { { -150, 44, 66 }, 0.4f, 0.4f } });
		B.Use(ESurface::Glow, 0x7DFFC0);
		for (int i = 0; i < 5; ++i)
		{
			B.Ball({ -60.f + static_cast<float>(i) * 19.f, 40.f + 5.f * static_cast<float>(i) - 0.9f * static_cast<float>(i * i), 30 }, 4, 12, 8);
		}
	});
}

// ---- Commanders ----

// Drak'thul: a red and black slab behind four armour plates, which are drawn separately.
void Drakthul(Builder& B)
{
	constexpr uint32_t Red = 0x9E1826, Black = 0x3C3A44;
	B.PanelSize = 150.f;
	B.Use(ESurface::Hull, Black);
	B.Loft({ { -74, 60, 26, 2, 5 }, { -30, 96, 36, 2, 5 }, { 16, 88, 32, 0, 5 }, { 46, 50, 22, -4, 4 } }, 34, 4);
	B.Use(ESurface::Glow, 0xB5622A); // The core, behind the armour.
	B.Ball({ 34, 0, 10 }, 20, 24, 16);
	B.Use(ESurface::Hull, Steel);
	B.Tube(40, 96, 13, 11, { 0, 0, -16 }, 20);
	B.Tube(90, 100, 14.5f, 14.5f, { 0, 0, -16 }, 20);
	B.Use(ESurface::Glow, 0xFF3B2A);
	B.Tube(100, 101, 9, 9, { 0, 0, -16 }, 20);
	B.Use(ESurface::Hull, Red);
	B.Plate({ { -70, -18, 40 }, { 4, -26, 38 }, { 26, 0, 32 }, { 4, 26, 38 }, { -70, 18, 40 } }, 16, 9);
	B.Both([&]()
	{
		B.Use(ESurface::Hull, Red);
		B.Plate({ { 34, 74, 6 }, { 62, 112, 2 }, { 20, 162, 2 }, { -52, 170, 6 }, { -78, 120, 8 }, { -50, 70, 8 } }, 26, 14);
		B.Use(ESurface::Hull, Black);
		B.Plate({ { 12, 92, 22 }, { 14, 136, 20 }, { -44, 144, 20 }, { -50, 94, 22 } }, 12, 7);
		B.Plate({ { 60, 112, 4 }, { 112, 128, 0 }, { 34, 152, 2 } }, 13, 6); // Horns.
		B.Use(ESurface::Glow, 0xFF3B2A);
		B.Plate({ { 8, 100, 28.6f }, { 8, 104, 28.4f }, { -42, 110, 28.4f }, { -42, 106, 28.6f } }, 1.4f, 0.2f);
		B.Plate({ { 8, 116, 28 }, { 8, 120, 27.8f }, { -42, 126, 27.8f }, { -42, 122, 28 } }, 1.4f, 0.2f);
		B.Use(ESurface::Hull, Steel);
		B.Tube(20, 78, 5, 4.4f, { 0, 88, -14 }, 14);
		B.Tube(20, 78, 5, 4.4f, { 0, 60, -18 }, 14);
		B.Where = { { -60, 40, 34 }, 0, 0, 64 };
		B.Use(ESurface::Hull, Red);
		B.Plate({ { 20, 0, 0 }, { -26, 52, 0 }, { -52, 56, 0 }, { -34, 0, 0 } }, 9, 5);
		B.Where = {};
		B.Engine({ -76, 36, 0 }, 17, 70, Steel, HotCore, HotFlame);
	});
}

void ArmourPlate(Builder& B)
{
	B.PanelSize = 90.f;
	B.Use(ESurface::Hull, 0xC7343A);
	B.Plate({ { -34, -31, 0 }, { 20, -33, 0 }, { 40, -14, 0 }, { 40, 14, 0 }, { 20, 33, 0 }, { -34, 31, 0 } }, 17, 9);
	B.Use(ESurface::Hull, Steel);
	B.Box({ -2, 0, 9 }, { 22, 14, 3 }, 2);
	B.Use(ESurface::Glow, 0xFFC45C);
	B.Box({ 2, 0, 12.4f }, { 13, 2, 0.7f }, 0.3f);
}

// Nyxara: a slender craft like a robed figure, inside a halo.
void Nyxara(Builder& B)
{
	constexpr uint32_t Robe = 0x8F6FD0, Pale = 0xE6DDF7, Deep = 0x4B3A78;
	B.PanelSize = 110.f;
	B.Use(ESurface::Hull, Pale);
	B.Loft({ { -40, 5, 6, 8, 2 }, { -10, 10, 12, 6, 2.2f }, { 22, 8, 9, 0, 2.2f }, { 54, 3, 3, -6, 2 }, { 84, 0.4f, 0.4f, -10, 2 } }, 26, 5);
	B.Use(ESurface::Glow, 0x5CD6FF);
	B.Ball({ 24, 0, 8 }, 6, 20, 12);
	B.Use(ESurface::Glow, 0x8B62BE);
	B.Where = { { -16, 0, 10 }, 0, -70 };
	B.Hoop({}, 52, 54.6f, 1.6f, 64);
	B.Hoop({}, 62, 63, 1, 64, 0.06f, 0.44f);
	B.Hoop({}, 62, 63, 1, 64, 0.56f, 0.94f);
	B.Where = {};
	B.Both([&]()
	{
		B.Use(ESurface::Alien, Robe);
		B.Horn({ { { 0, 8, 8 }, 11, 4 }, { { -18, 34, 16 }, 13, 3.4f }, { { -66, 56, 10 }, 10, 2.6f }, { { -128, 50, -10 }, 0.5f, 0.5f } });
		B.Horn({ { { 10, 7, 0 }, 8, 3 }, { { 20, 34, -4 }, 8, 2.6f }, { { 58, 48, -12 }, 0.5f, 0.5f } });
		B.Use(ESurface::Alien, Deep);
		B.Horn({ { { -24, 5, 8 }, 9, 4 }, { { -60, 16, 6 }, 10, 3 }, { { -120, 20, -4 }, 0.5f, 0.5f } });
		B.Use(ESurface::Glow, 0x5CD6FF);
		B.Horn({ { { -4, 14, 12.6f }, 0.8f, 0.8f }, { { -26, 38, 20 }, 1, 1 }, { { -80, 56, 11 }, 0.2f, 0.2f } }, 8, 5);
	});
	B.Use(ESurface::Flame, 0x8A5BFF);
	B.Flame({ -40, 0, 8 }, 9, 90);
}

void Crystal(Builder& B)
{
	B.Use(ESurface::Glass, 0x5B7BFF);
	B.Loft({ { -20, 0.3f, 0.3f, 0, 2 }, { -5, 7, 7, 0, 2 }, { 22, 0.3f, 0.3f, 0, 2 } }, 6, 1);
	B.Use(ESurface::Glow, 0xA9C6FF);
	B.Loft({ { -13, 0.2f, 0.2f, 0, 2 }, { -4, 3, 3, 0, 2 }, { 15, 0.2f, 0.2f, 0, 2 } }, 6, 1);
	B.Use(ESurface::Flame, 0x7C5BFF);
	B.Flame({ -4, 0, 0 }, 11, 30);
}

// Kraevon: a fortress wall with furnaces, its turrets drawn separately.
void Kraevon(Builder& B)
{
	constexpr uint32_t Gun = 0x6B737F, Dark = 0x3E454F;
	B.PanelSize = 170.f;
	B.Use(ESurface::Hull, Gun);
	B.Loft({ { -86, 86, 40, 0, 7 }, { -30, 110, 52, 0, 7 }, { 26, 96, 44, 0, 7 }, { 52, 62, 30, -4, 6 } }, 36, 3);
	B.Use(ESurface::Hull, Dark);
	B.Box({ -34, 0, 62 }, { 40, 52, 14 }, 9); // Keep.
	B.Box({ -40, 0, 86 }, { 26, 32, 12 }, 7);
	B.Box({ -46, 0, 106 }, { 13, 17, 10 }, 5);
	B.Use(ESurface::Glow, 0xFF7A2A);
	B.Box({ -13, 0, 88 }, { 1.2f, 24, 3 }, 0.6f);
	B.Box({ 53, 0, -4 }, { 1.6f, 40, 12 }, 1); // Furnace door.
	B.Use(ESurface::Hull, Steel);
	for (int i = 0; i < 7; ++i)
	{
		B.Box({ 56, -36.f + static_cast<float>(i) * 12.f, -4 }, { 2, 1.8f, 14 }, 0.4f);
	}
	B.Both([&]()
	{
		B.Use(ESurface::Hull, Gun);
		B.Box({ -20, 150, 0 }, { 56, 56, 32 }, 14); // Bastion.
		B.Box({ -34, 222, -4 }, { 38, 26, 22 }, 10);
		B.Use(ESurface::Hull, Dark);
		B.Box({ -20, 150, 38 }, { 40, 40, 9 }, 7);
		B.Box({ 30, 104, 6 }, { 34, 9, 34 }, 4);
		B.Use(ESurface::Hull, Steel);
		B.Tube(-104, -60, 14, 14, { 0, 130, 8 }, 20);
		B.Tube(-104, -60, 14, 14, { 0, 172, 8 }, 20);
		B.Tube(20, 74, 8, 7, { 0, 132, -10 }, 16);
		B.Tube(20, 74, 8, 7, { 0, 168, -10 }, 16);
		B.Use(ESurface::Glow, 0xFF7A2A);
		for (int i = 0; i < 4; ++i)
		{
			B.Box({ 37, 122.f + static_cast<float>(i) * 18.f, 12 }, { 1.4f, 5, 8 }, 0.6f);
		}
		B.Engine({ -88, 48, 0 }, 20, 70, Steel, HotCore, HotFlame);
	});
}

void Turret(Builder& B)
{
	B.PanelSize = 60.f;
	B.Use(ESurface::Hull, 0x9A8A6A);
	B.Plate({ { -20, -22, 0 }, { 14, -22, 0 }, { 24, -10, 0 }, { 24, 10, 0 }, { 14, 22, 0 }, { -20, 22, 0 } }, 20, 7);
	B.Use(ESurface::Hull, 0xB6561C);
	B.Box({ -4, 0, 13 }, { 13, 14, 5 }, 4);
	B.Both([&]()
	{
		B.Use(ESurface::Hull, Steel);
		B.Tube(14, 52, 4.4f, 3.8f, { 0, 9, 3 }, 14);
		B.Tube(48, 54, 5.4f, 5.4f, { 0, 9, 3 }, 14);
		B.Use(ESurface::Glow, 0xFF7A2A);
		B.Tube(54, 54.6f, 3, 3, { 0, 9, 3 }, 12);
	});
}

// Zerath: what grew around a dead battleship. Two jaws, ribs and a hungry light.
void Zerath(Builder& B)
{
	constexpr uint32_t Flesh = 0x6E5A80, Shell = 0x90869C, Bone = 0xCFC4AE, Hunger = 0x52FFC2;
	B.PanelSize = 260.f;
	B.Use(ESurface::Alien, Flesh);
	B.Loft({ { -300, 6, 6, 30, 2 }, { -230, 40, 36, 14, 2.2f }, { -140, 74, 66, 4, 2.3f }, { -40, 64, 56, 0, 2.3f }, { 50, 50, 44, 0, 2.3f }, { 120, 42, 38, 0, 2.3f } }, 36, 5);
	B.Use(ESurface::Glow, Hunger);
	B.Tube(116, 124, 34, 24, {}, 28);
	B.Use(ESurface::Flame, 0x2FE0A0);
	B.Where = { { 120, 0, 0 }, 180 };
	B.Flame({}, 26, 130, 22);
	B.Where = {};
	for (int i = 0; i < 8; ++i) // Ribs.
	{
		const float X = -150.f + static_cast<float>(i) * 30.f, Wide = 78.f - std::fabs(static_cast<float>(i) - 1.f) * 4.f;
		B.Both([&]()
		{
			B.Use(ESurface::Hull, Bone);
			B.Horn({ { { X, 8, Wide * 0.92f }, 5, 5 }, { { X + 6, Wide * 0.86f, Wide * 0.5f }, 6, 6 }, { { X + 12, Wide, -10 }, 5, 5 }, { { X + 24, Wide * 0.7f, -Wide * 0.7f }, 0.6f, 0.6f } }, 10, 5);
		});
		B.Use(ESurface::Glow, i % 2 ? Violet : Hunger);
		B.Ball({ X + 14, 0, Wide * 0.84f }, 5, 12, 8);
	}
	B.Both([&]()
	{
		for (const float Side : { 1.f, -1.f })
		{
			// Jaws made of the old ship's armour, overgrown at the root.
			B.Where = { { 70, 22, Side * 40.f }, -3, Side * -5.f, Side * 28.f };
			B.Use(ESurface::Alien, Shell);
			B.Plate({ { -60, -22, 0 }, { 80, -22, 0 }, { 196, -6, 0 }, { 262, 6, 0 }, { 170, 20, 0 }, { 40, 32, 0 }, { -64, 26, 0 } }, 28, 12);
			B.Where = {};
			B.Use(ESurface::Hull, Bone);
			for (int i = 0; i < 6; ++i)
			{
				const float X = 130.f + static_cast<float>(i) * 22.f;
				B.Horn({ { { X, 24, Side * 32.f }, 4.6f, 4.6f }, { { X + 8, 22, Side * 18.f }, 3.4f, 3.4f }, { { X + 4, 18, Side * 5.f }, 0.4f, 0.4f } }, 8, 3);
			}
		}
		B.Use(ESurface::Alien, Flesh);
		B.Horn({ { { -120, 60, 20 }, 26, 11 }, { { -110, 132, 50 }, 22, 8 }, { { -180, 206, 56 }, 13, 5 }, { { -290, 236, 30 }, 0.6f, 0.6f } }, 14, 7);
		B.Horn({ { { -60, 58, -14 }, 20, 9 }, { { -40, 122, -40 }, 16, 7 }, { { -90, 180, -66 }, 9, 4 }, { { -170, 200, -84 }, 0.6f, 0.6f } }, 14, 7);
		B.Horn({ { { -200, 40, 40 }, 18, 8 }, { { -230, 84, 92 }, 13, 5 }, { { -310, 100, 130 }, 0.6f, 0.6f } }, 12, 6);
		B.Use(ESurface::Glow, Violet);
		B.Horn({ { { -114, 90, 44 }, 1.6f, 1.6f }, { { -136, 152, 60 }, 2, 2 }, { { -220, 212, 54 }, 0.3f, 0.3f } }, 8, 6);
	});
}

// Xerathion: a throne of dark blades around one white eye.
void Xerathion(Builder& B)
{
	constexpr uint32_t Blade = 0x5E5870, Edge = 0x9A92B4;
	B.PanelSize = 260.f;
	B.Use(ESurface::Glow, 0x8F88A6); // Large lights use dimmer colours, or they would hide their own shape.
	B.Ball({ 34, 0, 10 }, 30, 32, 20);
	B.Use(ESurface::Hull, 0x0A0812);
	B.Ball({ 58, 0, 12 }, 11, 22, 14); // Pupil.
	B.Use(ESurface::Alien, Blade);
	B.Loft({ { -60, 40, 40, 0, 2.4f }, { -10, 58, 54, 4, 2.4f }, { 22, 52, 46, 8, 2.2f }, { 36, 38, 34, 10, 2 } }, 34, 4);
	B.Use(ESurface::Hull, Edge);
	B.Where = { { 38, 0, 10 }, 0, -90 };
	B.Hoop({}, 32, 40, 8, 48);
	B.Where = {};
	B.Both([&]()
	{
		// Back of the throne: seven blades each side, tallest in the middle.
		for (int i = 0; i < 7; ++i)
		{
			const float Turn = 8.f + static_cast<float>(i) * 19.f, Long = 250.f - static_cast<float>(i) * 14.f + (i % 2 ? -40.f : 0.f);
			B.Where = { { -30, 0, 10 }, 0, 0, 90.f - Turn };
			B.Use(ESurface::Alien, i % 2 ? Edge : Blade);
			B.Plate({ { 16, 44, 0 }, { 12, Long * 0.55f, 0 }, { -40, Long, 0 }, { -30, Long * 0.6f, 0 }, { -26, 40, 0 } }, 14, 9);
			B.Use(ESurface::Glow, 0x9A86D0);
			B.Plate({ { 4, 62, 8.4f }, { 0, Long * 0.6f, 7.4f }, { -3, Long * 0.6f, 7.4f }, { 0, 62, 8.4f } }, 1.6f, 0.2f);
		}
		// Arms of the throne, reaching toward the player.
		B.Where = {};
		B.Use(ESurface::Alien, Blade);
		B.Horn({ { { -20, 50, -10 }, 24, 15 }, { { 0, 128, -16 }, 22, 13 }, { { 80, 168, -20 }, 16, 9 }, { { 176, 146, -24 }, 0.7f, 0.7f } }, 16, 7);
		B.Horn({ { { -10, 40, -30 }, 18, 12 }, { { 26, 84, -46 }, 15, 9 }, { { 116, 92, -52 }, 0.7f, 0.7f } }, 14, 6);
		B.Use(ESurface::Glow, 0xA79CCB);
		B.Horn({ { { -6, 80, 0 }, 2, 2 }, { { 14, 134, -4 }, 2.4f, 2.4f }, { { 100, 162, -12 }, 0.4f, 0.4f } }, 8, 6);
		B.Ball({ -10, 60, 22 }, 7, 16, 10);
	});
}

// ---- Objects and scenery ----

void Wreck(Builder& B)
{
	B.PanelSize = 60.f;
	B.Use(ESurface::Hull, 0x6E7582);
	B.Loft({ { -20, 8, 7, 0, 4 }, { 0, 10, 8, 2, 4 }, { 16, 6, 5, 0, 3 } }, 14, 2);
	B.Use(ESurface::Hull, Steel);
	B.Plate({ { 6, 6, 2 }, { -4, 27, 6 }, { -14, 24, 8 }, { -12, 6, 2 } }, 2.4f, 1);
	B.Plate({ { 2, -7, -2 }, { -10, -16, -4 }, { -16, -8, -2 } }, 2.4f, 1);
	B.Use(ESurface::Glow, Ember);
	B.Box({ -20.6f, 0, 0 }, { 0.6f, 4, 3 }, 0.3f);
}

void Pod(Builder& B)
{
	B.PanelSize = 70.f;
	B.Use(ESurface::Alien, 0x7A6A8A);
	B.Ball({}, 19, 20, 14);
	B.Use(ESurface::Glow, 0x52FFC2);
	B.Ball({ 8, 0, 14 }, 7, 16, 10);
	for (int i = 0; i < 6; ++i)
	{
		const float Turn = static_cast<float>(i) * Tau / 6.f, X = std::cos(Turn), Y = std::sin(Turn);
		B.Use(ESurface::Alien, 0x4F4560);
		B.Horn({ { { X * 14, Y * 14, 4 }, 5, 4 }, { { X * 27, Y * 27, 10 }, 3.6f, 3 }, { { X * 31, Y * 31, 24 }, 0.4f, 0.4f } }, 8, 4);
	}
}

// A press that slams down a lane. It is one unit wide each side, and stretched to fit.
void Crusher(Builder& B)
{
	B.PanelSize = 60.f;
	B.Use(ESurface::Hull, 0x6B737F);
	B.Box({ 0, 0, 0 }, { 380, 52, 24 }, 10);
	B.Use(ESurface::Hull, 0xC98A1E);
	for (int i = 0; i < 9; ++i)
	{
		B.Box({ -330.f + static_cast<float>(i) * 82.f, 0, 25 }, { 17, 50, 2 }, 1);
	}
	B.Use(ESurface::Glow, Ember);
	B.Both([&]() { B.Box({ 0, 53, 6 }, { 374, 1.4f, 3 }, 0.6f); });
}

// Shipyard girders with work lamps.
void Gantry(Builder& B)
{
	B.PanelSize = 160.f;
	B.Use(ESurface::Hull, 0x4A515C);
	for (const float Y : { -70.f, 70.f })
	{
		for (const float Z : { -70.f, 70.f })
		{
			B.Box({ 0, Y, Z }, { 420, 11, 11 }, 3);
		}
	}
	for (int i = 0; i < 9; ++i)
	{
		const float X = -400.f + static_cast<float>(i) * 100.f;
		B.Use(ESurface::Hull, 0x59616E);
		B.Box({ X, 0, 70 }, { 9, 70, 7 }, 2);
		B.Box({ X, 0, -70 }, { 9, 70, 7 }, 2);
		B.Box({ X, 70, 0 }, { 9, 7, 70 }, 2);
		B.Box({ X, -70, 0 }, { 9, 7, 70 }, 2);
		B.Use(ESurface::Glow, i % 3 ? 0xFFA24A : 0xF2FAFF);
		B.Box({ X, 0, 80 }, { 4, 22, 2 }, 1);
	}
}

// A grown alien tower with lit veins.
void Spire(Builder& B)
{
	B.PanelSize = 180.f;
	B.Use(ESurface::Alien, 0x5A5070);
	B.Horn({ { { 0, 0, -300 }, 90, 80 }, { { 20, 10, -60 }, 56, 50 }, { { -10, 0, 160 }, 34, 30 }, { { 30, 20, 420 }, 0.6f, 0.6f } }, 16, 8);
	for (int i = 0; i < 5; ++i)
	{
		const float Turn = static_cast<float>(i) * Tau / 5.f, X = std::cos(Turn), Y = std::sin(Turn);
		B.Use(ESurface::Alien, 0x453C58);
		B.Horn({ { { X * 50, Y * 50, -120 }, 26, 22 }, { { X * 150, Y * 150, -20 }, 18, 14 }, { { X * 170, Y * 170, 170 }, 0.6f, 0.6f } }, 10, 6);
		B.Use(ESurface::Glow, i % 2 ? 0x52FFC2 : Violet);
		B.Horn({ { { X * 56, Y * 56, -40 }, 4, 4 }, { { X * 44, Y * 44, 80 }, 4, 4 }, { { X * 26, Y * 26, 220 }, 0.6f, 0.6f } }, 8, 5);
	}
}

// One of the thousands of rings from the Iron Dominion.
void Gate(Builder& B)
{
	B.PanelSize = 200.f;
	for (int i = 0; i < 16; ++i)
	{
		B.Where = { {}, 22.5f * static_cast<float>(i) };
		B.Use(ESurface::Hull, i % 4 ? 0x4C5360 : 0x6B7482);
		B.Plate({ { 250, -52, 0 }, { 320, -66, 0 }, { 320, 66, 0 }, { 250, 52, 0 } }, i % 4 ? 46.f : 74.f, 12);
		B.Use(ESurface::Glow, 0x8A6BFF);
		B.Box({ 249, 0, 0 }, { 2, 34, 6 }, 1);
	}
	B.Where = {};
}

// Part of the shipyard where people once lived. Every window has a lit room behind it.
void Habitat(Builder& B)
{
	B.PanelSize = 170.f;
	const float W = RoomWidth, H = RoomHeight;
	B.Use(ESurface::Hull, 0x4A515C);
	B.Box({ 0, 0, 0 }, { 200, 232, 150 }, 14);
	B.Use(ESurface::Hull, 0x363C46);
	B.Box({ 20, 0, 172 }, { 130, 150, 30 }, 10);
	B.Box({ 0, 0, -190 }, { 120, 140, 60 }, 14);
	B.Use(ESurface::Hull, 0xB8672C);
	for (const float Z : { -154.f, 154.f })
	{
		B.Box({ 0, 0, Z }, { 208, 240, 7 }, 3);
	}
	B.Box({ 40, 90, 260 }, { 5, 5, 80 }, 2);
	B.Box({ 70, -60, 240 }, { 4, 4, 60 }, 2);

	B.Use(ESurface::Room, 0xFFFFFF);
	// The wall that faces the player, both sides, and the roof garden.
	B.Windows({ -201.5f, -W * 4.5f, H * 4 }, { 0, W, 0 }, { 0, 0, -H }, 9, 8);
	for (const float Side : { -1.f, 1.f })
	{
		B.Windows({ -W * 4 * Side, 233.5f * Side, H * 4 }, { W * Side, 0, 0 }, { 0, 0, -H }, 8, 8);
	}
	B.Windows({ -111.5f, -W * 2.5f, 196 }, { 0, W, 0 }, { 0, 0, -H }, 5, 1);

	B.Use(ESurface::Hull, 0x59616E);
	for (int i = 0; i <= 3; ++i)
	{
		B.Box({ -204, -W * 4.5f + W * 3 * static_cast<float>(i), 0 }, { 7, 5, 146 }, 2);
	}
	B.Use(ESurface::Glow, 0xFFA24A);
	B.Box({ 40, 90, 342 }, { 4, 4, 4 }, 1);
	B.Box({ 70, -60, 302 }, { 3, 3, 3 }, 1);
	B.Box({ -209, 0, 154 }, { 2, 200, 2 }, 0.5f);
}

// A fan of soft shafts around a hidden sun. It lies flat, is one unit in radius and is turned to face the camera.
void Rays(Builder& B)
{
	constexpr int Shafts = 17, Steps = 5;
	B.Use(ESurface::Ray, 0xFFFFFF);
	for (int i = 0; i < Shafts; ++i)
	{
		const float Seed = static_cast<float>(i), Middle = (Seed + 0.35f * std::sin(Seed * 2.7f)) / static_cast<float>(Shafts) * Tau;
		const float Wide = 0.035f + 0.075f * std::fabs(std::sin(Seed * 1.9f)), Long = 0.55f + 0.45f * std::fabs(std::cos(Seed * 3.1f));
		const auto On = [&](float Side, int Step)
		{
			const float Part = static_cast<float>(Step) / static_cast<float>(Steps), Turn = Middle + (Side - 0.5f) * 2 * Wide;
			return Point{ { std::cos(Turn) * Part * Long, std::sin(Turn) * Part * Long, 0 }, { 0, 0, 1 }, Side, Part };
		};
		for (int Step = 0; Step < Steps; ++Step)
		{
			for (const float Side : { 0.f, 0.5f })
			{
				const Point P = On(Side, Step), Q = On(Side + 0.5f, Step), R = On(Side + 0.5f, Step + 1), S = On(Side, Step + 1);
				B.Triangle(P, Q, R, { 0, 0, 1 });
				B.Triangle(P, R, S, { 0, 0, 1 });
			}
		}
	}
}

// A cone that trails back from its bright lip, like the cloud around a jet near the speed of sound.
void Shock(Builder& B)
{
	constexpr int Sides = 36, Steps = 6;
	B.Use(ESurface::Ray, 0xFFFFFF);
	const auto On = [&](int Side, int Step)
	{
		const float Turn = static_cast<float>(Side) / static_cast<float>(Sides) * Tau, Part = static_cast<float>(Step) / static_cast<float>(Steps);
		const float Radius = 0.3f + 0.7f * std::sqrt(Part);
		const Vec3 Out{ 0, std::cos(Turn), std::sin(Turn) };
		return Point{ Vec3{ -Part * 1.1f, 0, 0 } + Out * Radius, Unit(Out + Vec3{ 0.6f, 0, 0 }), 0.5f, Part };
	};
	for (int Side = 0; Side < Sides; ++Side)
	{
		for (int Step = 0; Step < Steps; ++Step)
		{
			const Point P = On(Side, Step), Q = On(Side + 1, Step), R = On(Side + 1, Step + 1), S = On(Side, Step + 1);
			B.Triangle(P, Q, R, P.N + R.N);
			B.Triangle(P, R, S, P.N + R.N);
		}
	}
}
}

bool BuildFleet(Builder& B, EModel Model)
{
	switch (Model)
	{
	case EModel::Drone: Drone(B); break;
	case EModel::Interceptor: Interceptor(B); break;
	case EModel::CyberTrooper: CyberTrooper(B); break;
	case EModel::Sentinel: Sentinel(B); break;
	case EModel::Praetorian: Praetorian(B); break;
	case EModel::CinderWarden: CinderWarden(B); break;
	case EModel::Drakthul: Drakthul(B); break;
	case EModel::Nyxara: Nyxara(B); break;
	case EModel::FoundryColossus: FoundryColossus(B); break;
	case EModel::Kraevon: Kraevon(B); break;
	case EModel::MawHerald: MawHerald(B); break;
	case EModel::Zerath: Zerath(B); break;
	case EModel::Xerathion: Xerathion(B); break;
	case EModel::ArmourPlate: ArmourPlate(B); break;
	case EModel::Turret: Turret(B); break;
	case EModel::Crystal: Crystal(B); break;
	case EModel::Wreck: Wreck(B); break;
	case EModel::Pod: Pod(B); break;
	case EModel::Crusher: Crusher(B); break;
	case EModel::Gantry: Gantry(B); break;
	case EModel::Spire: Spire(B); break;
	case EModel::Gate: Gate(B); break;
	case EModel::Ridge: BuildRidge(B); break;
	case EModel::Boulder: BuildBoulder(B); break;
	case EModel::Habitat: Habitat(B); break;
	case EModel::Rays: Rays(B); break;
	case EModel::Shock: Shock(B); break;
	default: return false;
	}
	return true;
}
}
