#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "Core/VBMission.h"

#include "VBHudWidget.generated.h"

class SVBHud;

/** The combat HUD, touch controls, dialogue panel, pause menu and results screen. */
UCLASS()
class VOIDBREAKER_API UVBHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	vb::Input GetTouchInput() const;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SVBHud> Hud;
};
