// A simple automatic player, used to check that missions can be finished and how hard they are.
#pragma once

#include "../Source/Voidbreaker/Core/VBMission.h"

#include <cmath>

struct Bot
{
	bool Dodges = true;
	bool UsesAbilities = true;
	int ReactionFrames = 12; // Decides 5 times a second, about as fast as a person.
	int Frame = 0;
	vb::Input Held;

	vb::Input Think(const vb::Mission& M)
	{
		if (Frame++ % ReactionFrames == 0)
		{
			Held = Decide(M);
			return Held;
		}
		// Let go of the buttons between decisions, because they act on a fresh press.
		vb::Input In = Held;
		In.Missile = In.Special = In.Shield = false;
		return In;
	}

	vb::Input Decide(const vb::Mission& M) const
	{
		const vb::Player& P = M.GetPlayer();
		const vb::CombatData& C = M.GetData().Combat;
		vb::Input In;
		In.Fire = true;

		// Line up with the lowest enemy that is still ahead, or with the boss.
		float TargetX = 0, Lowest = 1e9f;
		for (const vb::Enemy& E : M.GetEnemies())
		{
			if (E.Pos.Y > P.Pos.Y + 40 && E.Pos.Y < Lowest)
			{
				Lowest = E.Pos.Y;
				TargetX = E.Pos.X;
			}
		}
		if (Lowest > 1e8f && M.GetBoss().Active)
		{
			// Any part of the hull will do, so only move if the ship is not under it.
			const vb::Boss& Boss = M.GetBoss();
			const float Reach = Boss.Data->HalfLength * 0.8f;
			TargetX = std::fmax(Boss.Pos.X - Reach, std::fmin(Boss.Pos.X + Reach, P.Pos.X));
		}
		const float ToTarget = TargetX - P.Pos.X;
		float X = ToTarget / 60.f;
		float Y = (-C.FieldHalfHeight * 0.62f - P.Pos.Y) / 60.f;

		bool Danger = false;
		if (Dodges)
		{
			const auto Avoid = [&](vb::Vec2 Pos, vb::Vec2 Velocity, float Radius)
			{
				// Closest approach during the next 0.7 s.
				const float RX = Pos.X - P.Pos.X, RY = Pos.Y - P.Pos.Y;
				const float V2 = Velocity.X * Velocity.X + Velocity.Y * Velocity.Y;
				const float T = V2 > 0 ? -(RX * Velocity.X + RY * Velocity.Y) / V2 : 0;
				if (T < 0 || T > 0.7f)
				{
					return;
				}
				const float CX = RX + Velocity.X * T, CY = RY + Velocity.Y * T;
				const float Distance = std::sqrt(CX * CX + CY * CY), Safe = Radius + C.PlayerRadius + 12.f;
				if (Distance < Safe)
				{
					// Step around it, on the side that keeps the target in reach if it is head-on.
					const float Side = std::fabs(CX) < 6.f ? (ToTarget > 0 ? 1.f : -1.f) : (CX > 0 ? -1.f : 1.f);
					X += Side * 2.f * (1.f - T);
					Danger = Danger || T < 0.25f;
				}
			};
			for (const vb::Bullet& B : M.GetBullets())
			{
				if (B.Kind == vb::EShot::Enemy)
				{
					Avoid(B.Pos, B.Velocity, B.Radius);
				}
			}
			for (const vb::Enemy& E : M.GetEnemies())
			{
				const vb::EnemyData& Kind = M.GetData().Enemies[static_cast<size_t>(E.Type)];
				Avoid(E.Pos, { 0, -Kind.Speed }, Kind.Radius);
			}
		}
		In.Move = { std::fmax(-1.f, std::fmin(1.f, X)), std::fmax(-1.f, std::fmin(1.f, Y)) };

		if (UsesAbilities)
		{
			In.Missile = M.GetBoss().Active || M.GetEnemies().size() > 6;
			In.Special = true;
			In.Shield = Danger;
		}
		return In;
	}
};
