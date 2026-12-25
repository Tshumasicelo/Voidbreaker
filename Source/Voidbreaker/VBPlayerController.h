#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

#include "Core/VBMission.h"

#include "VBPlayerController.generated.h"

class UVBHudWidget;

/** Combines touch controls with keyboard controls for testing on a computer. */
UCLASS()
class VOIDBREAKER_API AVBPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AVBPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	vb::Input ReadInput() const;

private:
	UPROPERTY()
	TObjectPtr<UVBHudWidget> Hud;
};
