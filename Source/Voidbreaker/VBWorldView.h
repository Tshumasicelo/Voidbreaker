#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "Core/VBMeshes.h"
#include "Core/VBMission.h"

#include "VBWorldView.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;
class UProceduralMeshComponent;
class USkyLightComponent;
class USpotLightComponent;
class UStaticMesh;
class UTexture;

/** Reusable copies of one model or effect. */
USTRUCT()
struct FVBPool
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<UMeshComponent>> Items;

	int32 Used = 0;
};

/**
 * Draws the mission in 3D. It only reads the mission and never changes it.
 *
 * Mission (X, Y) maps to Unreal (Y, X, 0), so up the screen is +X.
 */
UCLASS()
class VOIDBREAKER_API AVBWorldView : public AActor
{
	GENERATED_BODY()

public:
	AVBWorldView();

	virtual void BeginPlay() override;

	void Sync(const vb::Mission& Mission, float DeltaSeconds);
	void SyncHangar(int32 ShipIndex, float DeltaSeconds);
	void ResetEffects();

	/** False until the editor has built the materials in Content/Generated. */
	bool HasMaterials() const { return bHasMaterials; }

	/** Raise or lower this if the ships look too dark or too bright. */
	UPROPERTY(EditAnywhere, Category = "Void Breaker")
	float LightIntensity = 7.f;

	/** The same for the hangar lamps. */
	UPROPERTY(EditAnywhere, Category = "Void Breaker")
	float HangarLightIntensity = 60.f;

private:
	/** Effects made from a simple shape and one of the generated materials. */
	enum class EEffect : uint8 { LaserOuter, LaserCore, OrbTrail, OrbCore, OrbFlare, PickupFlare, PickupBubble, MuzzleFlare, HitFlare, Fire, Bubble, Count };

	struct FBurst
	{
		EEffect Kind = EEffect::Fire;
		FVector Pos = FVector::ZeroVector;
		float Life = 0.f;
		float Duration = 1.f;
		float Size = 0.f;
	};

	UMeshComponent* TakeModel(vb::EModel Model);
	UMeshComponent* TakeEffect(EEffect Effect);
	UProceduralMeshComponent* MakeModel(vb::EModel Model);
	UMeshComponent* MakeEffect(EEffect Effect);
	UMaterialInstanceDynamic* MakeMaterial(const TCHAR* Name, const FLinearColor& Colour);
	UMaterialInterface* GetModelMaterial(const vb::MeshSection& Section);

	void AddBeam(EEffect Effect, const FVector& Front, const FRotator& Rotation, float Width, float Length);
	void AddFlare(EEffect Effect, const FVector& Pos, float Size);
	void AddBurst(EEffect Kind, const FVector& Pos, float Duration, float Size);
	void ReadEvents(const vb::Mission& Mission);
	void DrawShips(const vb::Mission& Mission, float Alpha);
	void DrawShots(const vb::Mission& Mission, float Alpha);
	void DrawBursts(float DeltaSeconds);
	void BeginDraw(bool bInHangar);
	void EndDraw();
	float GetAspect() const;
	void DrawBackground();
	void UpdateCamera(const vb::Mission& Mission, float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyGlow;

	/** Key, window and work lights. Only on in the hangar. */
	UPROPERTY()
	TArray<TObjectPtr<USpotLightComponent>> HangarLights;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> PlainMaterial;

	UPROPERTY()
	TObjectPtr<UStaticMesh> PlaneMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TArray<FVBPool> ModelPools;

	UPROPERTY()
	TArray<FVBPool> EffectPools;

	/** Materials shared by every ship part with the same surface and colour. */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> ModelMaterials;

	struct FMaterialKey
	{
		vb::ESurface Surface;
		FLinearColor Colour;
	};
	TArray<FMaterialKey> ModelMaterialKeys;

	TArray<FBurst> Bursts;
	FRotator FaceCamera = FRotator::ZeroRotator;
	vb::Vec2 CameraFocus;
	bool bCameraPlaced = false;
	bool bHasMaterials = false;
	bool bHangarLit = false;
	float Shake = 0.f;
	float Clock = 0.f;
};
