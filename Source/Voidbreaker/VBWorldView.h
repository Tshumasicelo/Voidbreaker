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

	/** The opening film. See Core/VBOpening.h for its timing. */
	void SyncOpening(float Time, float DeltaSeconds);
	void ResetEffects();
	void SetSmooth(bool bInSmooth) { bSmooth = bInSmooth; }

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
	enum class EEffect : uint8 { LaserOuter, LaserCore, OrbTrail, OrbCore, OrbFlare, PickupFlare, PickupBubble, MuzzleFlare, HitFlare, Fire, Bubble,
		HomingFlare, HealFlare, BeamOuter, BeamCore, SiegeOuter, SiegeCore, LaneRed, LaneAmber, LaneViolet, LaneGreen, WellCore, SignalFlare,
		SunRays, SunFlare, Shockwave, RedShockwave, Count };

	/** Other ways to draw a ship: made of light, or as the Hollow Captain's dark copy. */
	enum class ELook : uint8 { Normal, Cloaked, Phased, EchoReal, EchoFalse, Hollow, Count };

	struct FBurst
	{
		EEffect Kind = EEffect::Fire;
		FVector Pos = FVector::ZeroVector;
		float Life = 0.f;
		float Duration = 1.f;
		float Size = 0.f;
	};

	UMeshComponent* TakeModel(vb::EModel Model, ELook Look = ELook::Normal);
	UMeshComponent* TakeEffect(EEffect Effect);
	UProceduralMeshComponent* MakeModel(vb::EModel Model, ELook Look = ELook::Normal);
	UMeshComponent* MakeEffect(EEffect Effect);
	UMaterialInstanceDynamic* MakeMaterial(const TCHAR* Name, const FLinearColor& Colour);
	UMaterialInterface* GetModelMaterial(const vb::MeshSection& Section);

	void AddBeam(EEffect Effect, const FVector& Front, const FRotator& Rotation, float Width, float Length);
	void AddFlare(EEffect Effect, const FVector& Pos, float Size);
	void AddBurst(EEffect Kind, const FVector& Pos, float Duration, float Size);
	void ReadEvents(const vb::Mission& Mission);
	void DrawShips(const vb::Mission& Mission, float Alpha);
	void DrawBoss(const vb::Mission& Mission, float Alpha);
	void DrawThings(const vb::Mission& Mission, float Alpha);
	void DrawScenery(int32 Region);
	/** Shafts of light from a sun beyond the scenery. Ahead, Across and Up are measured from the camera. */
	void DrawSun(const FLinearColor& Colour, float Strength, const FVector& Toward, float Size);
	void DrawShockwave(EEffect Kind, const FVector& Pos, const FRotator& Rotation, float Size, float Strength);
	void DrawLane(EEffect Colour, float X, float HalfWidth, float Strength, float Height);
	void SetRegion(int32 Region);
	void SetDarkness(float Amount);
	void SetStars(float Strength);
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
	bool bHasRays = false;
	bool bSmooth = false;
	/** The sky and light colours in use. 0 is the hangar. */
	int32 CurrentRegion = -1;
	float DyingSeconds = 0.f;
	/** 1 when a boss first appears, falling to 0 as it glides into place. */
	float Approach = 0.f;
	bool bWasIntro = false;
	/** How closely the camera follows. It eases off while a boss is introduced. */
	float FollowRate = 9.f;
	bool bHangarLit = false;
	bool bFilmLight = false;
	float Shake = 0.f;
	/** 1 in full light, less during a radar blackout. */
	float SceneLight = 1.f;
	float Clock = 0.f;
};
