#include "VBGameMode.h"

#include "VBPlayerController.h"
#include "VBWorldView.h"

#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogVoidBreaker, Log, All);

namespace
{
bool ReadText(const FString& Path, std::string& OutText)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path, FILEREAD_Silent))
	{
		return false;
	}
	OutText.assign(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<size_t>(Bytes.Num()));
	return true;
}

FString SavePath(const TCHAR* Extension)
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), FString(TEXT("Profile.")) + Extension);
}
}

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
}

void AVBGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	const auto ReadDataFile = [](const std::string& Name, std::string& OutText)
	{
		return ReadText(FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), UTF8_TO_TCHAR(Name.c_str())), OutText);
	};
	std::string Error;
	if (!Data.Load(ReadDataFile, Error))
	{
		LoadError = UTF8_TO_TCHAR(Error.c_str());
		UE_LOG(LogVoidBreaker, Error, TEXT("Cannot load game data: %s"), *LoadError);
		return;
	}
	LoadProfile();
	OpenHangar();
}

// ---- Saving ----

void AVBGameMode::LoadProfile()
{
	Profile = MakeUnique<vb::Profile>(Data);
	for (const TCHAR* Extension : { TEXT("sav"), TEXT("bak") })
	{
		std::string Text;
		if (ReadText(SavePath(Extension), Text))
		{
			if (Profile->Load(Text))
			{
				return;
			}
			UE_LOG(LogVoidBreaker, Warning, TEXT("The save file Profile.%s is damaged."), Extension);
		}
	}
}

void AVBGameMode::SaveProfile() const
{
	if (!Profile.IsValid())
	{
		return;
	}
	// Write a new file and check it before it replaces the old one, which becomes the backup.
	// A crash at any point leaves at least one good copy.
	const std::string Text = Profile->Save();
	const TArray<uint8> Bytes(reinterpret_cast<const uint8*>(Text.data()), static_cast<int32>(Text.size()));
	const FString New = SavePath(TEXT("new")), Current = SavePath(TEXT("sav")), Backup = SavePath(TEXT("bak"));
	std::string Written;
	if (!FFileHelper::SaveArrayToFile(Bytes, *New) || !ReadText(New, Written) || Written != Text)
	{
		UE_LOG(LogVoidBreaker, Error, TEXT("Cannot save the profile."));
		return;
	}
	IFileManager& Files = IFileManager::Get();
	if (Files.FileExists(*Current))
	{
		Files.Move(*Backup, *Current);
	}
	Files.Move(*Current, *New);
}

// ---- Moving between screens ----

bool AVBGameMode::HasMaterials() const
{
	return !View || View->HasMaterials();
}

void AVBGameMode::ShowShip(int32 Index)
{
	ShownShip = FMath::Clamp(Index, 0, static_cast<int32>(Data.Ships.size()) - 1);
	if (Profile.IsValid() && Profile->SelectShip(Data.Ships[static_cast<size_t>(ShownShip)].Name))
	{
		SaveProfile();
	}
}

void AVBGameMode::OpenHangar()
{
	bInMission = false;
	bMissionPaused = false;
	for (size_t i = 0; i < Data.Ships.size(); ++i)
	{
		if (Data.Ships[i].Name == Profile->GetShip().Name)
		{
			ShownShip = static_cast<int32>(i);
		}
	}
	if (View)
	{
		View->ResetEffects();
	}
}

void AVBGameMode::StartMission(int32 Number)
{
	if (!Profile.IsValid() || !Profile->CanPlay(Number))
	{
		return;
	}
	std::string Error;
	bMissionPaused = false;
	bResultSaved = false;
	bInMission = Mission.Start(Data, Number, Profile->GetLoadout(), Number > Profile->GetCleared(), static_cast<uint32>(FMath::Rand()), Error);
	if (!bInMission)
	{
		LoadError = UTF8_TO_TCHAR(Error.c_str());
		UE_LOG(LogVoidBreaker, Error, TEXT("Cannot start mission: %s"), *LoadError);
	}
	if (View)
	{
		View->ResetEffects();
	}
}

void AVBGameMode::RestartMission()
{
	if (bInMission)
	{
		StartMission(Mission.GetMission().Number);
	}
}

void AVBGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AVBPlayerController* Controller = Cast<AVBPlayerController>(GetWorld()->GetFirstPlayerController());
	if (!Profile.IsValid() || !View || !Controller)
	{
		return;
	}
	if (Controller->GetViewTarget() != View)
	{
		Controller->SetViewTarget(View);
	}
	if (!bInMission)
	{
		View->SyncHangar(ShownShip, DeltaSeconds);
		return;
	}
	if (!bMissionPaused)
	{
		vb::Input Input = Controller->ReadInput();
		Input.Fire = Input.Fire || Profile->AutoFire;
		Mission.Advance(DeltaSeconds, Input);
	}
	if (Mission.Finished() && !bResultSaved)
	{
		bResultSaved = true;
		Profile->Finish(Mission);
		SaveProfile();
	}
	View->Sync(Mission, bMissionPaused ? 0.f : DeltaSeconds);
	Mission.ClearEvents();
}
