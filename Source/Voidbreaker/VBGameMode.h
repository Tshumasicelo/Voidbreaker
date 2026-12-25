#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "Core/VBMission.h"

#include "VBGameMode.generated.h"

class AVBWorldView;

/** Loads the game data, runs the current mission and passes the result to the view. */
UCLASS()
class VOIDBREAKER_API AVBGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AVBGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void RestartMission();
	void SetMissionPaused(bool bInPaused) { bMissionPaused = bInPaused; }
	bool IsMissionPaused() const { return bMissionPaused; }

	/** Null until a mission is running. */
	vb::Mission* GetMission() { return bRunning ? &Mission : nullptr; }

	/** Shown on screen if the data files are missing or broken. */
	const FString& GetLoadError() const { return LoadError; }

	/** False if the editor has not built the generated materials yet. */
	bool HasMaterials() const;

private:
	vb::GameData Data;
	vb::Mission Mission;
	bool bRunning = false;
	bool bMissionPaused = false;
	FString LoadError;

	UPROPERTY()
	TObjectPtr<AVBWorldView> View;
};
