#include "VBSounds.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
constexpr float MusicVolume = 0.45f;
}

USoundBase* UVBSounds::Find(const FString& Name)
{
	if (const TObjectPtr<USoundBase>* Known = Loaded.Find(Name))
	{
		return *Known;
	}
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Generated/Audio/%s.%s"), *Name, *Name));
	Loaded.Add(Name, Sound);
	return Sound;
}

void UVBSounds::SetEnabled(bool bInSounds, bool bInMusic)
{
	bSounds = bInSounds;
	if (bMusic == bInMusic)
	{
		return;
	}
	bMusic = bInMusic;
	const FName Track = CurrentTrack;
	CurrentTrack = NAME_None;
	PlayMusic(Track);
}

void UVBSounds::Play(FName Name, float Volume, float Gap)
{
	if (!bSounds)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	double& Last = LastPlayed.FindOrAdd(Name);
	if (Now - Last < static_cast<double>(Gap))
	{
		return;
	}
	Last = Now;
	if (USoundBase* Sound = Find(Name.ToString()))
	{
		// A slightly different pitch each time keeps repeated sounds from becoming tiring.
		UGameplayStatics::PlaySound2D(GetWorld(), Sound, Volume, FMath::FRandRange(0.96f, 1.04f));
	}
}

void UVBSounds::PlayMusic(FName Track)
{
	if (Track == CurrentTrack)
	{
		return;
	}
	CurrentTrack = Track;
	if (Music)
	{
		Music->FadeOut(0.8f, 0.f);
		Music = nullptr;
	}
	USoundBase* Sound = bMusic && !Track.IsNone() ? Find(TEXT("Music_") + Track.ToString()) : nullptr;
	if (Sound)
	{
		Music = UGameplayStatics::CreateSound2D(GetWorld(), Sound, MusicVolume);
		if (Music)
		{
			Music->FadeIn(1.f);
		}
	}
}

void UVBSounds::Follow(const vb::Mission& Mission)
{
	const vb::EStage Stage = Mission.GetStage();
	const int32 Number = Mission.GetMission().Number;
	if (Stage != LastStage)
	{
		LastStage = Stage;
		switch (Stage)
		{
		case vb::EStage::MiniIntro:
		case vb::EStage::BossIntro: Play(TEXT("BossSting")); break;
		case vb::EStage::Victory: Play(TEXT("Won")); break;
		case vb::EStage::Defeat: Play(TEXT("Lost")); break;
		default: break;
		}
	}
	const bool bBoss = Stage == vb::EStage::BossIntro || Stage == vb::EStage::BossFight || Stage == vb::EStage::MiniFight;
	PlayMusic(Stage == vb::EStage::Complete || Mission.Finished() ? FName(TEXT("Hangar"))
		: bBoss ? FName(Number == 6 && Stage != vb::EStage::MiniFight ? TEXT("FinalBoss") : TEXT("Boss")) : FName(*FString::Printf(TEXT("Region%d"), Number)));

	for (const vb::Event& Event : Mission.GetEvents())
	{
		switch (Event.Type)
		{
		case vb::EEvent::PlayerShot: Play(TEXT("Laser"), 0.5f, 0.08f); break;
		case vb::EEvent::MissileShot: Play(TEXT("Missile"), 0.8f); break;
		case vb::EEvent::EnemyShot: Play(TEXT("EnemyShot"), 0.55f, 0.09f); break;
		case vb::EEvent::Hit: Play(TEXT("Hit"), 0.5f, 0.07f); break;
		case vb::EEvent::Explosion: Play(TEXT("Explosion"), 0.7f, 0.08f); break;
		case vb::EEvent::PartDestroyed: Play(TEXT("Explosion"), 1.f, 0.f); break;
		case vb::EEvent::PlayerHit: Play(TEXT("PlayerHit")); break;
		case vb::EEvent::ShieldHit: Play(TEXT("ShieldHit"), 0.6f, 0.08f); break;
		case vb::EEvent::PlayerDestroyed:
		case vb::EEvent::BossDestroyed: Play(TEXT("BigExplosion")); break;
		case vb::EEvent::Pickup:
		case vb::EEvent::Heal: Play(TEXT("Pickup"), 0.8f); break;
		case vb::EEvent::BeamWarning: Play(TEXT("Warning"), 0.8f, 0.4f); break;
		case vb::EEvent::BossPhase: Play(TEXT("BossSting"), 0.7f); break;
		case vb::EEvent::BeamFire: Play(TEXT("Beam"), 0.9f, 0.2f); break;
		case vb::EEvent::Slam: Play(TEXT("Slam"), 0.9f, 0.2f); break;
		case vb::EEvent::Blink: Play(TEXT("Blink"), 0.8f, 0.2f); break;
		case vb::EEvent::Roll: Play(TEXT("Dash"), 0.9f); break;
		case vb::EEvent::Dash: Play(TEXT("Dash"), 0.6f, 0.1f); break;
		case vb::EEvent::SpecialUsed: Play(TEXT("Special")); break;
		case vb::EEvent::ShieldUp: Play(TEXT("ShieldUp")); break;
		case vb::EEvent::BossWarning: break; // Seen, not heard. It comes before every volley.
		}
	}
}
