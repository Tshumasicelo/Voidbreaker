#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "Core/VBMission.h"
#include "Core/VBProfile.h"

#include "VBGameMode.generated.h"

class AVBWorldView;
class UVBSounds;

/** Loads the game data and the saved profile, and moves between the hangar and missions. */
UCLASS()
class VOIDBREAKER_API AVBGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AVBGameMode();

	/** Loads the data. This runs before any player or screen exists. */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Null if the data could not be loaded. */
	vb::Profile* GetProfile() { return Profile.Get(); }
	const vb::GameData& GetData() const { return Data; }

	/** Null while in the hangar. */
	vb::Mission* GetMission() { return bInMission ? &Mission : nullptr; }

	bool IsInOpening() const { return OpeningTime >= 0.f; }
	float GetOpeningTime() const { return OpeningTime; }
	bool CanSkipOpening() const;
	void SkipOpening();

	bool IsInMenu() const { return Profile.IsValid() && !bInMission && !IsInOpening(); }
	void StartMission(int32 Number);
	void RestartMission();
	void OpenHangar();

	void SetMissionPaused(bool bInPaused) { bMissionPaused = bInPaused; }
	bool IsMissionPaused() const { return bMissionPaused; }

	/** The ship shown in the hangar. It can be one that the player does not own yet. */
	int32 GetShownShip() const { return ShownShip; }
	void ShowShip(int32 Index);

	/** Call after every change to the profile. */
	void SaveProfile() const;

	UVBSounds* GetSounds() const { return Sounds; }
	void ApplySoundSettings();
	void ApplyGraphicsSettings();

	/** Shown on screen if the data files are missing or broken. */
	const FString& GetLoadError() const { return LoadError; }

	/** False if the editor has not built the generated materials yet. */
	bool HasMaterials() const;

private:
	void LoadProfile();
	void TickOpening(float DeltaSeconds);

	vb::GameData Data;
	vb::Mission Mission;
	TUniquePtr<vb::Profile> Profile;
	bool bInMission = false;
	bool bMissionPaused = false;
	bool bResultSaved = false;
	float FullPicture = -1.f; // The picture size setting before Smooth Mode changed it.
	float OpeningTime = -1.f; // Below zero when it is not playing.
	int32 ShownShip = 0;
	FString LoadError;

	UPROPERTY()
	TObjectPtr<AVBWorldView> View;

	UPROPERTY()
	TObjectPtr<UVBSounds> Sounds;
};
