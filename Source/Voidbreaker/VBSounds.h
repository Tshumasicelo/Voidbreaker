#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "Core/VBMission.h"

#include "VBSounds.generated.h"

class UAudioComponent;
class USoundBase;

/** Plays effects and music made by tools/make_audio.py. Missing sounds are silent. */
UCLASS()
class VOIDBREAKER_API UVBSounds : public UObject
{
	GENERATED_BODY()

public:
	void SetEnabled(bool bInSounds, bool bInMusic);

	/** Plays an effect, such as "Laser". The same effect cannot repeat faster than Gap seconds. */
	void Play(FName Name, float Volume = 1.f, float Gap = 0.05f);

	/** Fades from the current track to another, such as "Hangar". Does nothing if it is already playing. */
	void PlayMusic(FName Track);

	/** Keeps a repeating sound, such as "Engine", at a loudness. Call every frame. Zero lets it fade away. */
	void Hum(FName Name, float Volume, float Pitch = 1.f);

	/** Everything that can be heard in a mission: effects, warnings and the right music. */
	void Follow(const vb::Mission& Mission, bool bPaused);

private:
	USoundBase* Find(const FString& Name);

	UPROPERTY()
	TMap<FString, TObjectPtr<USoundBase>> Loaded;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Music;

	UPROPERTY()
	TMap<FName, TObjectPtr<UAudioComponent>> Hums;

	TMap<FName, float> HumLevels;
	TMap<FName, double> LastPlayed;
	FName CurrentTrack;
	vb::EStage LastStage = vb::EStage::Victory;
	bool bSounds = true;
	bool bMusic = true;
};
