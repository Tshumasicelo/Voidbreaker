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
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** Reusable copies of one model or one simple shape. */
USTRUCT()
struct FVBPool
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Items;

	int32 Used = 0;
};

/**
 * Draws the mission. It only reads the mission and never changes it.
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
	void ResetEffects();

	/** Raise or lower this if the ships look too dark or too bright. */
	UPROPERTY(EditAnywhere, Category = "Void Breaker")
	float LightIntensity = 6.f;

	/** 0 looks straight down. */
	UPROPERTY(EditAnywhere, Category = "Void Breaker")
	float CameraTilt = 20.f;

private:
	enum class EShape : uint8 { Laser, Missile, EnemyShot, Pickup, Spark, Shield, Count };

	struct FSpark
	{
		FVector Pos, Velocity;
		float Life = 0.f;
		float Size = 0.f;
	};

	UProceduralMeshComponent* TakeModel(vb::EModel Model);
	UStaticMeshComponent* TakeShape(EShape Shape);
	UMaterialInterface* GetMaterial(const FLinearColor& Colour);
	void UpdateCamera(const vb::Mission& Mission, float DeltaSeconds);
	void UpdateBackground(float DeltaSeconds);
	void UpdateSparks(const vb::Mission& Mission, float DeltaSeconds);
	void Burst(const vb::Vec2& Pos, int32 Count, float Speed, float Size);

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TArray<FVBPool> ModelPools;

	UPROPERTY()
	TArray<FVBPool> ShapePools;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;

	TArray<FLinearColor> MaterialColours;
	TArray<FSpark> Sparks;
	float Shake = 0.f;
	float Travel = 0.f;
	float Clock = 0.f;
};
