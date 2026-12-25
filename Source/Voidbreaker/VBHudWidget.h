#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "Core/VBMission.h"

#include "VBHudWidget.generated.h"

class SVBHud;
class UTexture2D;

/** Every screen: the hangar menu, the combat HUD and touch controls, dialogue, pause and results. */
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

	/** Keeps the interface pictures in memory. */
	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> Textures;
};
