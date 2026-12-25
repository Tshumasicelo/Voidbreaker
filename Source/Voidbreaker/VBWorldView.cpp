#include "VBWorldView.h"

#include "Core/VBCamera.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float CameraDistance = 1600.f;
constexpr int32 MaxSparks = 64;

FVector ToWorld(const vb::Vec2& Pos, float Height = 0.f)
{
	return FVector(Pos.Y, Pos.X, Height);
}

/** Blends the last two mission steps, so movement is smooth above 60 frames per second. */
template <typename T>
FVector Smooth(const T& Item, float Alpha, float Height = 0.f)
{
	return FMath::Lerp(ToWorld(Item.Prev, Height), ToWorld(Item.Pos, Height), Alpha);
}
}

AVBWorldView::AVBWorldView()
{
	PrimaryActorTick.bCanEverTick = false; // The game mode calls Sync.

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	// Space is mostly black, which would make automatic exposure far too bright.
	Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	Camera->PostProcessSettings.AutoExposureMinBrightness = 1.f;
	Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	Camera->PostProcessSettings.AutoExposureMaxBrightness = 1.f;

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-65.f, 30.f, 0.f));
	Sun->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	BaseMaterial = Material.Object;
	CubeMesh = Cube.Object;
	SphereMesh = Sphere.Object;

	ModelPools.SetNum(static_cast<int32>(vb::EModel::Count));
	ShapePools.SetNum(static_cast<int32>(EShape::Count));
}

void AVBWorldView::BeginPlay()
{
	Super::BeginPlay();
	Sun->SetIntensity(LightIntensity);
}

UMaterialInterface* AVBWorldView::GetMaterial(const FLinearColor& Colour)
{
	const int32 Found = MaterialColours.IndexOfByKey(Colour);
	if (Found != INDEX_NONE)
	{
		return Materials[Found];
	}
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Material->SetVectorParameterValue(TEXT("Color"), Colour);
	MaterialColours.Add(Colour);
	Materials.Add(Material);
	return Material;
}

UProceduralMeshComponent* AVBWorldView::TakeModel(vb::EModel Model)
{
	FVBPool& Pool = ModelPools[static_cast<int32>(Model)];
	if (Pool.Used == Pool.Items.Num())
	{
		UProceduralMeshComponent* Component = NewObject<UProceduralMeshComponent>(this);
		Component->SetupAttachment(RootComponent);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		Component->RegisterComponent();

		int32 SectionIndex = 0;
		for (const vb::MeshSection& Section : vb::BuildModel(Model))
		{
			TArray<FVector> Vertices, Normals;
			TArray<int32> Triangles;
			for (size_t i = 0; i < Section.Positions.size(); ++i)
			{
				const vb::Vec3& P = Section.Positions[i];
				const vb::Vec3& N = Section.Normals[i];
				Vertices.Add(FVector(P.X, P.Y, P.Z));
				Normals.Add(FVector(N.X, N.Y, N.Z));
				Triangles.Add(static_cast<int32>(i));
			}
			Component->CreateMeshSection_LinearColor(SectionIndex, Vertices, Triangles, Normals,
				TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
			Component->SetMaterial(SectionIndex, GetMaterial(FLinearColor(Section.Tint.R, Section.Tint.G, Section.Tint.B)));
			++SectionIndex;
		}
		Pool.Items.Add(Component);
	}
	UProceduralMeshComponent* Component = CastChecked<UProceduralMeshComponent>(Pool.Items[Pool.Used++].Get());
	Component->SetVisibility(true);
	return Component;
}

UStaticMeshComponent* AVBWorldView::TakeShape(EShape Shape)
{
	FVBPool& Pool = ShapePools[static_cast<int32>(Shape)];
	if (Pool.Used == Pool.Items.Num())
	{
		FLinearColor Colour = FLinearColor::White;
		bool bRound = false;
		switch (Shape)
		{
		case EShape::Laser: Colour = FLinearColor(0.2f, 0.9f, 1.f); break;
		case EShape::Missile: Colour = FLinearColor(0.9f, 0.9f, 0.9f); break;
		case EShape::EnemyShot: Colour = FLinearColor(1.f, 0.1f, 0.07f); bRound = true; break;
		case EShape::Pickup: Colour = FLinearColor(0.2f, 1.f, 0.25f); break;
		case EShape::Spark: Colour = FLinearColor(1.f, 0.45f, 0.06f); break;
		case EShape::Shield: Colour = FLinearColor(0.1f, 0.6f, 1.f); bRound = true; break;
		case EShape::Count: break;
		}
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
		Component->SetupAttachment(RootComponent);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(bRound ? SphereMesh : CubeMesh);
		Component->SetMaterial(0, GetMaterial(Colour));
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		Component->RegisterComponent();
		Pool.Items.Add(Component);
	}
	UStaticMeshComponent* Component = CastChecked<UStaticMeshComponent>(Pool.Items[Pool.Used++].Get());
	Component->SetVisibility(true);
	return Component;
}

void AVBWorldView::ResetEffects()
{
	Sparks.Reset();
	Shake = 0.f;
}

void AVBWorldView::Sync(const vb::Mission& Mission, float DeltaSeconds)
{
	Clock += DeltaSeconds;
	for (FVBPool& Pool : ModelPools)
	{
		Pool.Used = 0;
	}
	for (FVBPool& Pool : ShapePools)
	{
		Pool.Used = 0;
	}

	const float Alpha = Mission.InterpolationAlpha();
	const vb::GameData& Data = Mission.GetData();

	// Engine shapes are 100 units wide.
	const auto PlaceShape = [&](EShape Shape, const FVector& Pos, const FRotator& Rotation, const FVector& Size)
	{
		TakeShape(Shape)->SetWorldTransform(FTransform(Rotation, Pos, Size / 100.0));
	};

	if (Mission.GetStage() != vb::EStage::Defeat)
	{
		const vb::Player& Player = Mission.GetPlayer();
		const FVector Pos = Smooth(Player, Alpha);
		const float Bank = FMath::Clamp(Player.Velocity.X / 270.f, -1.f, 1.f) * 25.f;
		TakeModel(vb::EModel::Vanguard)->SetWorldTransform(FTransform(FRotator(0.f, 0.f, Bank), Pos, FVector(1.25)));

		if (Player.ShieldActive > 0.f || Player.Has(vb::EPickupEffect::Invulnerable))
		{
			// Four lights circling the ship. A see-through bubble needs a material made in the editor.
			for (int32 i = 0; i < 4; ++i)
			{
				const float Angle = Clock * 5.f + static_cast<float>(i) * UE_HALF_PI;
				PlaceShape(EShape::Shield, Pos + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * 52.f, FRotator::ZeroRotator, FVector(12.0));
			}
		}
	}

	for (const vb::Enemy& Enemy : Mission.GetEnemies())
	{
		const std::string& Name = Data.Enemies[static_cast<size_t>(Enemy.Type)].Name;
		const vb::EModel Model = Name == "Bulwark" ? vb::EModel::Bulwark : (Name == "Fighter" ? vb::EModel::Fighter : vb::EModel::Scout);
		TakeModel(Model)->SetWorldTransform(FTransform(FRotator(0.f, 180.f, 0.f), Smooth(Enemy, Alpha), FVector(1.15)));
	}

	const vb::Boss& Boss = Mission.GetBoss();
	if (Boss.Active || Mission.GetStage() == vb::EStage::BossDefeat)
	{
		// While its last words play, the wreck rolls and sinks out of view.
		const bool bWreck = !Boss.Active;
		TakeModel(vb::EModel::Varkon)->SetWorldTransform(FTransform(
			FRotator(bWreck ? -12.f : 0.f, 180.f, bWreck ? 24.f : 0.f), Smooth(Boss, Alpha, bWreck ? -60.f : 0.f)));
	}

	for (const vb::Bullet& Bullet : Mission.GetBullets())
	{
		const FVector Pos = Smooth(Bullet, Alpha);
		const FRotator Rotation(0.f, FMath::RadiansToDegrees(FMath::Atan2(Bullet.Velocity.X, Bullet.Velocity.Y)), 0.f);
		switch (Bullet.Kind)
		{
		case vb::EShot::Laser: PlaceShape(EShape::Laser, Pos, Rotation, FVector(24.0, 4.0, 4.0)); break;
		case vb::EShot::Missile: PlaceShape(EShape::Missile, Pos, Rotation, FVector(20.0, 6.0, 6.0)); break;
		case vb::EShot::Enemy: PlaceShape(EShape::EnemyShot, Pos, Rotation, FVector(Bullet.Radius * 2.4f)); break;
		}
	}

	for (const vb::Pickup& Pickup : Mission.GetPickups())
	{
		PlaceShape(EShape::Pickup, Smooth(Pickup, Alpha), FRotator(Clock * 90.f, Clock * 140.f, 0.f), FVector(18.0));
	}

	UpdateBackground(DeltaSeconds);
	UpdateSparks(Mission, DeltaSeconds);
	UpdateCamera(Mission, DeltaSeconds);

	const auto HideUnused = [](TArray<FVBPool>& Pools)
	{
		for (FVBPool& Pool : Pools)
		{
			for (int32 i = Pool.Used; i < Pool.Items.Num(); ++i)
			{
				Pool.Items[i]->SetVisibility(false);
			}
		}
	};
	HideUnused(ModelPools);
	HideUnused(ShapePools);
}

void AVBWorldView::UpdateBackground(float DeltaSeconds)
{
	Travel = FMath::Fmod(Travel + DeltaSeconds * 60.f, vb::StarFieldLength);
	TakeModel(vb::EModel::Backdrop)->SetWorldTransform(FTransform::Identity);
	for (int32 i = 0; i < 2; ++i)
	{
		TakeModel(vb::EModel::Stars)->SetWorldLocation(FVector(static_cast<float>(i) * vb::StarFieldLength - Travel, 0.f, 0.f));
	}
	TakeModel(vb::EModel::Planet)->SetWorldTransform(FTransform(FRotator::ZeroRotator, FVector(-560.f, -760.f, -1050.f), FVector(62.0)));

	// Asteroids drift past below the field and start again at the top. They are scenery.
	for (int32 i = 0; i < 8; ++i)
	{
		const float Seed = static_cast<float>(i);
		const float Along = FMath::Fmod(Seed * 397.f + Clock * (45.f + Seed * 6.f), 1800.f);
		const float Across = FMath::Fmod(Seed * 613.f, 1700.f) - 850.f;
		const float Spin = Clock * (8.f + Seed * 3.f) + Seed * 50.f;
		TakeModel(vb::EModel::Asteroid)->SetWorldTransform(FTransform(
			FRotator(Spin, Seed * 40.f, Spin * 0.6f), FVector(900.f - Along, Across, -240.f - Seed * 25.f), FVector(1.2 + 0.35 * Seed)));
	}
}

void AVBWorldView::Burst(const vb::Vec2& Pos, int32 Count, float Speed, float Size)
{
	for (int32 i = 0; i < Count && Sparks.Num() < MaxSparks; ++i)
	{
		FSpark Spark;
		Spark.Pos = ToWorld(Pos);
		Spark.Velocity = FMath::VRand() * FMath::FRandRange(0.3f, 1.f) * Speed;
		Spark.Life = FMath::FRandRange(0.3f, 0.6f);
		Spark.Size = Size * FMath::FRandRange(0.6f, 1.2f);
		Sparks.Add(Spark);
	}
}

void AVBWorldView::UpdateSparks(const vb::Mission& Mission, float DeltaSeconds)
{
	for (const vb::Event& Event : Mission.GetEvents())
	{
		switch (Event.Type)
		{
		case vb::EEvent::Hit: Burst(Event.Pos, 2, 120.f, 6.f); break;
		case vb::EEvent::Explosion: Burst(Event.Pos, 12, 260.f, 12.f); break;
		case vb::EEvent::BossWarning: Burst(Event.Pos, 3, 60.f, 12.f); break;
		case vb::EEvent::BossPhase: Burst(Event.Pos, 24, 420.f, 18.f); Shake = 0.6f; break;
		case vb::EEvent::PlayerHit: Shake = FMath::Max(Shake, 0.35f); break;
		case vb::EEvent::PlayerDestroyed:
		case vb::EEvent::BossDestroyed: Burst(Event.Pos, MaxSparks, 620.f, 26.f); Shake = 1.f; break;
		default: break;
		}
	}
	for (int32 i = Sparks.Num() - 1; i >= 0; --i)
	{
		FSpark& Spark = Sparks[i];
		Spark.Life -= DeltaSeconds;
		if (Spark.Life <= 0.f)
		{
			Sparks.RemoveAtSwap(i);
			continue;
		}
		Spark.Pos += Spark.Velocity * DeltaSeconds;
		const double Scale = Spark.Size * FMath::Min(1.f, Spark.Life * 3.f) / 100.0;
		TakeShape(EShape::Spark)->SetWorldTransform(FTransform(FRotator(Spark.Life * 400.f), Spark.Pos, FVector(Scale)));
	}
}

void AVBWorldView::UpdateCamera(const vb::Mission& Mission, float DeltaSeconds)
{
	FVector2D Size(16.0, 9.0);
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(Size);
	}
	const float Aspect = Size.Y > 0.0 ? static_cast<float>(Size.X / Size.Y) : 16.f / 9.f;
	const vb::CombatData& Combat = Mission.GetData().Combat;
	const vb::CameraView Fit = vb::FitCamera(Combat.FieldHalfWidth, Combat.FieldHalfHeight, Aspect, CameraTilt, CameraDistance);

	Shake = FMath::Max(0.f, Shake - DeltaSeconds * 1.6f);
	const float Strength = Shake * Shake * 14.f;
	const FVector Offset(FMath::Sin(Clock * 71.f) * Strength, FMath::Sin(Clock * 53.f) * Strength, 0.f);
	Camera->SetWorldLocationAndRotation(FVector(-Fit.Back, 0.f, Fit.Height) + Offset, FRotator(-Fit.PitchDown, 0.f, 0.f));
	Camera->SetFieldOfView(Fit.FieldOfView);
}
