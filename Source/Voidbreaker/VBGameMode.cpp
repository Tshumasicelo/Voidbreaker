#include "VBGameMode.h"

#include "VBPlayerController.h"
#include "VBWorldView.h"

#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogVoidBreaker, Log, All);

AVBGameMode::AVBGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PlayerControllerClass = AVBPlayerController::StaticClass();
	DefaultPawnClass = nullptr; // The mission owns the ship, so there is no pawn to control.
}

void AVBGameMode::BeginPlay()
{
	Super::BeginPlay();

	View = GetWorld()->SpawnActor<AVBWorldView>();

	const auto ReadDataFile = [](const std::string& Name, std::string& OutText)
	{
		TArray<uint8> Bytes;
		const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), UTF8_TO_TCHAR(Name.c_str()));
		if (!FFileHelper::LoadFileToArray(Bytes, *Path))
		{
			return false;
		}
		OutText.assign(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<size_t>(Bytes.Num()));
		return true;
	};
	std::string Error;
	if (!Data.Load(ReadDataFile, Error))
	{
		LoadError = UTF8_TO_TCHAR(Error.c_str());
		UE_LOG(LogVoidBreaker, Error, TEXT("Cannot load game data: %s"), *LoadError);
		return;
	}
	RestartMission();
}

bool AVBGameMode::HasMaterials() const
{
	return !View || View->HasMaterials();
}

void AVBGameMode::RestartMission()
{
	std::string Error;
	bMissionPaused = false;
	bRunning = Mission.Start(Data, 1, "Vanguard", true, static_cast<uint32>(FMath::Rand()), Error);
	if (!bRunning)
	{
		LoadError = UTF8_TO_TCHAR(Error.c_str());
		UE_LOG(LogVoidBreaker, Error, TEXT("Cannot start mission: %s"), *LoadError);
	}
	if (View)
	{
		View->ResetEffects();
	}
}

void AVBGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AVBPlayerController* Controller = Cast<AVBPlayerController>(GetWorld()->GetFirstPlayerController());
	if (!bRunning || !View || !Controller)
	{
		return;
	}
	if (Controller->GetViewTarget() != View)
	{
		Controller->SetViewTarget(View);
	}
	if (!bMissionPaused)
	{
		Mission.Advance(DeltaSeconds, Controller->ReadInput());
	}
	View->Sync(Mission, bMissionPaused ? 0.f : DeltaSeconds);
	Mission.ClearEvents();
}
