#include "VBPlayerController.h"

#include "VBGameMode.h"
#include "VBHudWidget.h"

#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

AVBPlayerController::AVBPlayerController()
{
	bShowMouseCursor = true;
	bAutoManageActiveCameraTarget = false; // The game mode picks the camera.
}

void AVBPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	Hud = CreateWidget<UVBHudWidget>(this, UVBHudWidget::StaticClass());
	if (Hud)
	{
		Hud->AddToViewport();
	}
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
}

void AVBPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	AVBGameMode* Game = GetWorld()->GetAuthGameMode<AVBGameMode>();
	if (Game && Game->IsInOpening() && (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter)))
	{
		Game->SkipOpening();
		return;
	}
	vb::Mission* Mission = Game ? Game->GetMission() : nullptr;
	if (!Mission)
	{
		return;
	}
	const bool bConfirm = WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter);
	if (Mission->Finished())
	{
		if (bConfirm)
		{
			Game->OpenHangar();
		}
	}
	else if (Mission->InDialogue())
	{
		if (bConfirm)
		{
			Mission->NextLine();
		}
	}
	else if (WasInputKeyJustPressed(EKeys::P) || WasInputKeyJustPressed(EKeys::Android_Back))
	{
		Game->SetMissionPaused(!Game->IsMissionPaused());
	}
}

vb::Input AVBPlayerController::ReadInput() const
{
	vb::Input In;
	if (Hud)
	{
		In = Hud->GetTouchInput();
	}
	const auto Axis = [this](const FKey& Plus, const FKey& PlusArrow, const FKey& Minus, const FKey& MinusArrow)
	{
		const bool bPlus = IsInputKeyDown(Plus) || IsInputKeyDown(PlusArrow);
		const bool bMinus = IsInputKeyDown(Minus) || IsInputKeyDown(MinusArrow);
		return (bPlus ? 1.f : 0.f) - (bMinus ? 1.f : 0.f);
	};
	In.Move.X += Axis(EKeys::D, EKeys::Right, EKeys::A, EKeys::Left);
	In.Move.Y += Axis(EKeys::W, EKeys::Up, EKeys::S, EKeys::Down);
	In.Fire = In.Fire || IsInputKeyDown(EKeys::SpaceBar);
	In.Missile = In.Missile || IsInputKeyDown(EKeys::E);
	In.Shield = In.Shield || IsInputKeyDown(EKeys::Q);
	In.Special = In.Special || IsInputKeyDown(EKeys::F);
	In.Roll = In.Roll || IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::R);
	return In;
}
