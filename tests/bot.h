// An automatic player, used to check that missions can be finished and how hard they are.
//
// It decides five times a second, about as fast as a person, by imagining a few moves and picking the safest useful one.
#pragma once

#include "../Source/Voidbreaker/Core/VBMission.h"

#include <algorithm>
#include <cmath>
#include <vector>

struct Bot
{
	// A distracted player: slower to react, and only watching the space around the ship.
	static Bot Casual()
	{
		Bot B;
		B.Sight = 170.f;
		B.ReactionFrames = 17;
		B.RollsAbove = 110.f;
		return B;
	}

	bool Dodges = true;
	bool UsesAbilities = true;
	float RollsAbove = 45.f; // How much danger makes it roll.
	float Sight = 1000.f; // Ignores danger further away than this.
	int ReactionFrames = 12;
	int Frame = 0;
	vb::Input Held, Next;

	vb::Input Think(const vb::Mission& M)
	{
		if (Frame++ % ReactionFrames == 0)
		{
			// Act on what it saw one decision ago. With this delay it reacts in 0.2 to 0.4 s, like a person.
			Held = Next;
			Next = Decide(M);
			return Held;
		}
		// Let go of the buttons between decisions, because they act on a fresh press.
		vb::Input In = Held;
		In.Missile = In.Special = In.Shield = In.Roll = false;
		return In;
	}

	struct Threat
	{
		vb::Vec2 Pos, Velocity;
		float Radius;
	};

	vb::Input Decide(const vb::Mission& M) const
	{
		const vb::Player& P = M.GetPlayer();
		const vb::Boss& Boss = M.GetBoss();
		const vb::CombatData& C = M.GetData().Combat;
		vb::Input In;
		In.Fire = true;

		// Line up with the lowest enemy that is still ahead, or with the boss.
		float TargetX = P.Pos.X, Lowest = 1e9f;
		for (const vb::Enemy& E : M.GetEnemies())
		{
			if (E.Pos.Y > P.Pos.Y + 40 && E.Pos.Y < Lowest)
			{
				Lowest = E.Pos.Y;
				TargetX = E.Pos.X;
			}
		}
		const bool Meals = !M.GetEnemies().empty() && M.GetEnemies().back().Meal;
		if (Boss.Active && !Meals)
		{
			// Any part of the hull will do, so only move if the ship is not under it.
			const float Reach = Boss.Data->HalfLength * 0.8f;
			TargetX = std::fmax(Boss.Pos.X - Reach, std::fmin(Boss.Pos.X + Reach, P.Pos.X));
			if (Boss.Armoured())
			{
				TargetX = Boss.Pos.X + Boss.Parts[0].X;
			}
			// Aim ahead of a moving boss.
			const float Travel = Dodges ? std::fmax(0.f, Boss.Pos.Y - P.Pos.Y) / C.BulletSpeed : 0.f;
			TargetX += std::fmax(-140.f, std::fmin(140.f, (Boss.Pos.X - Boss.Prev.X) / vb::StepSeconds * Travel));
		}
		const float HomeY = -C.FieldHalfHeight * 0.62f;

		if (!Dodges)
		{
			In.Move = { std::fmax(-1.f, std::fmin(1.f, (TargetX - P.Pos.X) / 60.f)), std::fmax(-1.f, std::fmin(1.f, (HomeY - P.Pos.Y) / 60.f)) };
			return In;
		}

		std::vector<Threat> Threats;
		for (const vb::Bullet& B : M.GetBullets())
		{
			if (B.Kind == vb::EShot::Enemy)
			{
				Threats.push_back({ B.Pos, B.Velocity, B.Radius });
			}
		}
		for (const vb::Enemy& E : M.GetEnemies())
		{
			const vb::EnemyData& Kind = M.GetData().Enemies[static_cast<size_t>(E.Type)];
			const vb::Vec2 V{ (E.Pos.X - E.Prev.X) / vb::StepSeconds, (E.Pos.Y - E.Prev.Y) / vb::StepSeconds };
			Threats.push_back({ E.Pos, V, Kind.Radius });
		}
		for (const vb::Thing& T : M.GetThings())
		{
			if (T.IsSolid())
			{
				Threats.push_back({ T.Pos, T.Velocity, T.Radius });
			}
		}

		Threats.erase(std::remove_if(Threats.begin(), Threats.end(), [&](const Threat& T)
		{
			const float DX = T.Pos.X - P.Pos.X, DY = T.Pos.Y - P.Pos.Y;
			return DX * DX + DY * DY > Sight * Sight;
		}), Threats.end());

		const float Speed = M.GetLoadout().Ship.Speed;
		float Best = 1e18f, BestDanger = 0;
		for (int X = -2; X <= 2; ++X)
		{
			for (int Y = -1; Y <= 1; ++Y)
			{
				vb::Vec2 Move{ static_cast<float>(X) * 0.5f, static_cast<float>(Y) };
				const float Length = std::sqrt(Move.X * Move.X + Move.Y * Move.Y);
				if (Length > 1.f)
				{
					Move = { Move.X / Length, Move.Y / Length };
				}
				float Danger = 0;
				vb::Vec2 At = P.Pos;
				for (float T = 0.1f; T < 0.95f; T += 0.1f)
				{
					const float Limit = M.GetEdge() - 24.f;
					At.X = std::fmax(-Limit, std::fmin(Limit, P.Pos.X + Move.X * Speed * std::fmin(T, 0.45f)));
					At.Y = std::fmax(-C.FieldHalfHeight + 24.f, std::fmin(C.PlayerForwardLimit, P.Pos.Y + Move.Y * Speed * std::fmin(T, 0.45f)));
					const float Weight = 1.2f - T;
					for (const Threat& Item : Threats)
					{
						const float DX = Item.Pos.X + Item.Velocity.X * T - At.X, DY = Item.Pos.Y + Item.Velocity.Y * T - At.Y;
						const float Gap = std::sqrt(DX * DX + DY * DY) - Item.Radius - C.PlayerRadius;
						if (Gap < 16.f)
						{
							Danger += Weight * (Gap < 2.f ? 60.f : 60.f * (16.f - Gap) / 14.f);
						}
					}
					for (const vb::Thing& Lane : M.GetThings())
					{
						if (Lane.IsLane() && Lane.Age + T >= Lane.Warn - 0.15f && Lane.Age + T < Lane.Warn + Lane.Seconds)
						{
							const float Gap = std::fabs(Lane.Pos.X - At.X) - Lane.Radius - C.PlayerRadius;
							Danger += Gap < 8.f ? Weight * (90.f - Gap * 0.5f) : 0.f; // Heads for the nearer side.
						}
					}
					if (Boss.Active && Boss.Dive != vb::Boss::EDive::None && Boss.Dive != vb::Boss::EDive::Up)
					{
						const float Gap = std::fabs(Boss.DiveX - At.X) - Boss.Data->HalfLength - Boss.Data->Radius - C.PlayerRadius;
						Danger += Gap < 10.f ? Weight * (90.f - Gap * 0.5f) : 0.f;
					}
				}
				const float Cost = Danger + std::fabs(At.X - TargetX) * 0.12f + std::fabs(At.Y - HomeY) * 0.10f + std::fabs(At.X) * 0.01f;
				if (Cost < Best)
				{
					Best = Cost;
					BestDanger = Danger;
					In.Move = Move;
				}
			}
		}

		if (UsesAbilities)
		{
			In.Missile = Boss.Active || M.GetEnemies().size() > 6;
			In.Special = Boss.Active || M.GetEnemies().size() > 4;
			In.Shield = BestDanger > 45.f;
			In.Roll = BestDanger > RollsAbove;
		}
		return In;
	}
};
