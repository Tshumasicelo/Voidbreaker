#include "VBWorldView.h"

#include "Core/VBCamera.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr int32 MaxBursts = 48;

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

/** Loads something made by Content/Python/init_unreal.py. */
template <typename T>
T* LoadGenerated(const TCHAR* Name)
{
	return LoadObject<T>(nullptr, *FString::Printf(TEXT("/Game/Generated/%s.%s"), Name, Name));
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
	// Engines, lasers and explosions glow. Hull paint stays below the threshold.
	Camera->PostProcessSettings.bOverride_BloomIntensity = true;
	Camera->PostProcessSettings.BloomIntensity = 0.9f;
	Camera->PostProcessSettings.bOverride_BloomThreshold = true;
	Camera->PostProcessSettings.BloomThreshold = 1.f;

	// Key light from above the player's left shoulder, as in the combat reference.
	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FVector(0.45, 0.55, -0.9).Rotation());
	Sun->SetLightColor(FLinearColor(1.f, 0.95f, 0.9f));
	Sun->SetCastShadows(false);

	// Violet light from the nebula, which also gives the metal something to reflect.
	SkyGlow = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyGlow"));
	SkyGlow->SetupAttachment(RootComponent);
	SkyGlow->SetMobility(EComponentMobility::Movable);
	SkyGlow->SkyDistanceThreshold = 3000.f;
	SkyGlow->SetIntensity(3.f);

	const struct { const TCHAR* Name; FVector At, Toward; FLinearColor Colour; } Lamps[] = {
		{ TEXT("KeyLamp"), FVector(-120.0, -120.0, 200.0), FVector::ZeroVector, FLinearColor(0.93f, 0.96f, 1.f) },
		{ TEXT("WindowLamp"), FVector(250.0, 160.0, 120.0), FVector::ZeroVector, FLinearColor(0.25f, 0.55f, 1.f) },
		{ TEXT("WorkLamp"), FVector(-170.0, 270.0, 70.0), FVector::ZeroVector, FLinearColor(1.f, 0.4f, 0.12f) },
	};
	for (const auto& Lamp : Lamps)
	{
		USpotLightComponent* Light = CreateDefaultSubobject<USpotLightComponent>(Lamp.Name);
		Light->SetupAttachment(RootComponent);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetRelativeLocation(Lamp.At);
		Light->SetRelativeRotation((Lamp.Toward - Lamp.At).Rotation());
		Light->SetLightColor(Lamp.Colour);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetAttenuationRadius(1400.f);
		Light->SetInnerConeAngle(25.f);
		Light->SetOuterConeAngle(48.f);
		Light->SetCastShadows(HangarLights.IsEmpty()); // Only the key lamp, because shadows are costly on phones.
		Light->SetVisibility(false);
		HangarLights.Add(Light);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	PlainMaterial = Material.Object;
	PlaneMesh = Plane.Object;
	SphereMesh = Sphere.Object;

	ModelPools.SetNum(static_cast<int32>(vb::EModel::Count));
	EffectPools.SetNum(static_cast<int32>(EEffect::Count));
}

void AVBWorldView::BeginPlay()
{
	Super::BeginPlay();
	Sun->SetIntensity(LightIntensity);

	bHasMaterials = true;
	for (const TCHAR* Name : { TEXT("M_Hull"), TEXT("M_Glass"), TEXT("M_Glow"), TEXT("M_Flame"), TEXT("M_Sprite"), TEXT("M_Shield"), TEXT("M_Sky"), TEXT("M_Planet") })
	{
		bHasMaterials = bHasMaterials && LoadGenerated<UMaterialInterface>(Name) != nullptr;
	}

	// Each lamp has its own strength. The key lamp leads.
	const float Shares[] = { 1.f, 0.45f, 0.35f };
	for (int32 i = 0; i < HangarLights.Num(); ++i)
	{
		HangarLights[i]->SetIntensity(HangarLightIntensity * Shares[i]);
	}

	DrawBackground();
	SkyGlow->RecaptureSky();
}

// ---- Materials and models ----

UMaterialInstanceDynamic* AVBWorldView::MakeMaterial(const TCHAR* Name, const FLinearColor& Colour)
{
	UMaterialInterface* Base = LoadGenerated<UMaterialInterface>(Name);
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base ? Base : PlainMaterial.Get(), this);
	Material->SetVectorParameterValue(TEXT("Color"), Colour);
	return Material;
}

UMaterialInterface* AVBWorldView::GetModelMaterial(const vb::MeshSection& Section)
{
	const FLinearColor Colour(Section.Tint.R, Section.Tint.G, Section.Tint.B);
	for (int32 i = 0; i < ModelMaterialKeys.Num(); ++i)
	{
		if (ModelMaterialKeys[i].Surface == Section.Surface && ModelMaterialKeys[i].Colour == Colour)
		{
			return ModelMaterials[i];
		}
	}

	UMaterialInstanceDynamic* Material = nullptr;
	switch (Section.Surface)
	{
	case vb::ESurface::Hull:
		Material = MakeMaterial(TEXT("M_Hull"), Colour);
		break;
	case vb::ESurface::Alien:
		Material = MakeMaterial(TEXT("M_Hull"), Colour);
		Material->SetTextureParameterValue(TEXT("PanelColour"), LoadGenerated<UTexture>(TEXT("Alien_Colour")));
		Material->SetTextureParameterValue(TEXT("PanelNormal"), LoadGenerated<UTexture>(TEXT("Alien_Normal")));
		Material->SetTextureParameterValue(TEXT("PanelLights"), LoadGenerated<UTexture>(TEXT("Alien_Lights")));
		Material->SetScalarParameterValue(TEXT("Metallic"), 0.5f);
		Material->SetScalarParameterValue(TEXT("Roughness"), 0.42f);
		break;
	case vb::ESurface::Rock:
		Material = MakeMaterial(TEXT("M_Hull"), Colour);
		Material->SetTextureParameterValue(TEXT("PanelColour"), LoadGenerated<UTexture>(TEXT("Alien_Colour")));
		Material->SetTextureParameterValue(TEXT("PanelNormal"), LoadGenerated<UTexture>(TEXT("Alien_Normal")));
		Material->SetScalarParameterValue(TEXT("LightStrength"), 0.f);
		Material->SetScalarParameterValue(TEXT("Metallic"), 0.f);
		Material->SetScalarParameterValue(TEXT("Roughness"), 0.92f);
		break;
	case vb::ESurface::Planet:
		Material = MakeMaterial(TEXT("M_Planet"), Colour);
		Material->SetVectorParameterValue(TEXT("Air"), FLinearColor(0.1f, 0.42f, 1.f));
		break;
	case vb::ESurface::Glass: Material = MakeMaterial(TEXT("M_Glass"), Colour); break;
	case vb::ESurface::Glow: Material = MakeMaterial(TEXT("M_Glow"), Colour); break;
	case vb::ESurface::Flame: Material = MakeMaterial(TEXT("M_Flame"), Colour); break;
	case vb::ESurface::Sky: Material = MakeMaterial(TEXT("M_Sky"), Colour); break;
	}
	ModelMaterialKeys.Add({ Section.Surface, Colour });
	ModelMaterials.Add(Material);
	return Material;
}

UProceduralMeshComponent* AVBWorldView::MakeModel(vb::EModel Model)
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
		TArray<FVector2D> UVs;
		TArray<FProcMeshTangent> Tangents;
		TArray<int32> Triangles;
		for (size_t i = 0; i < Section.Positions.size(); ++i)
		{
			const vb::Vec3& P = Section.Positions[i];
			const FVector Normal(Section.Normals[i].X, Section.Normals[i].Y, Section.Normals[i].Z);
			Vertices.Add(FVector(P.X, P.Y, P.Z));
			Normals.Add(Normal);
			UVs.Add(FVector2D(Section.U[i], Section.V[i]));
			// The panel texture runs along the ship, so that is the direction its bumps follow.
			const FVector Along = FVector(1.0, 0.0, 0.0) - Normal * Normal.X;
			Tangents.Add(FProcMeshTangent(Along.IsNearlyZero(0.01) ? FVector(0.0, 1.0, 0.0) : Along.GetSafeNormal(), false));
			Triangles.Add(static_cast<int32>(i));
		}
		Component->CreateMeshSection_LinearColor(SectionIndex, Vertices, Triangles, Normals, UVs, TArray<FLinearColor>(), Tangents, false);
		Component->SetMaterial(SectionIndex, GetModelMaterial(Section));
		++SectionIndex;
	}
	return Component;
}

UMeshComponent* AVBWorldView::MakeEffect(EEffect Effect)
{
	enum class EShape : uint8 { Beam, Flare, Ball };
	EShape Shape = EShape::Flare;
	const TCHAR* Material = TEXT("M_Sprite");
	FLinearColor Colour = FLinearColor::White;
	float Strength = 2.f;
	switch (Effect)
	{
	case EEffect::LaserOuter: Shape = EShape::Beam; Material = TEXT("M_Flame"); Colour = FLinearColor(0.02f, 0.58f, 1.f); Strength = 3.5f; break;
	case EEffect::LaserCore: Shape = EShape::Beam; Material = TEXT("M_Flame"); Colour = FLinearColor(0.5f, 0.92f, 1.f); Strength = 4.5f; break;
	case EEffect::OrbTrail: Shape = EShape::Beam; Material = TEXT("M_Flame"); Colour = FLinearColor(0.25f, 0.03f, 1.f); Strength = 5.f; break;
	case EEffect::OrbCore: Shape = EShape::Ball; Material = TEXT("M_Glow"); Colour = FLinearColor(0.85f, 0.6f, 1.f); Strength = 3.f; break;
	case EEffect::OrbFlare: Colour = FLinearColor(0.47f, 0.13f, 1.f); break;
	case EEffect::PickupFlare: Colour = FLinearColor(0.11f, 1.f, 0.25f); break;
	case EEffect::PickupBubble: Shape = EShape::Ball; Material = TEXT("M_Shield"); Colour = FLinearColor(0.2f, 1.f, 0.4f); break;
	case EEffect::MuzzleFlare: Colour = FLinearColor(0.13f, 0.72f, 1.f); break;
	case EEffect::HitFlare: Colour = FLinearColor(1.f, 0.54f, 0.2f); break;
	case EEffect::Fire: Strength = 3.f; break;
	case EEffect::Bubble: Shape = EShape::Ball; Material = TEXT("M_Shield"); Colour = FLinearColor(0.12f, 0.62f, 0.9f); break;
	case EEffect::Count: break;
	}

	UMeshComponent* Component = nullptr;
	if (Shape == EShape::Beam)
	{
		Component = MakeModel(vb::EModel::Beam);
	}
	else
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Shape == EShape::Ball ? SphereMesh : PlaneMesh);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->RegisterComponent();
		Component = Mesh;
	}

	// Every copy has its own material, because explosions and bubbles fade at different times.
	UMaterialInstanceDynamic* Instance = MakeMaterial(Material, Colour);
	Instance->SetScalarParameterValue(TEXT("Strength"), Strength);
	if (Effect == EEffect::Fire)
	{
		Instance->SetTextureParameterValue(TEXT("Picture"), LoadGenerated<UTexture>(TEXT("Fire")));
		Instance->SetScalarParameterValue(TEXT("Scale"), 0.25f); // One frame of the 4 x 4 sheet.
	}
	Component->SetMaterial(0, Instance);
	return Component;
}

UMeshComponent* AVBWorldView::TakeModel(vb::EModel Model)
{
	const int32 Index = static_cast<int32>(Model);
	if (ModelPools[Index].Used == ModelPools[Index].Items.Num())
	{
		UMeshComponent* Component = MakeModel(Model);
		ModelPools[Index].Items.Add(Component);
	}
	UMeshComponent* Component = ModelPools[Index].Items[ModelPools[Index].Used++];
	Component->SetVisibility(true);
	return Component;
}

UMeshComponent* AVBWorldView::TakeEffect(EEffect Effect)
{
	const int32 Index = static_cast<int32>(Effect);
	if (EffectPools[Index].Used == EffectPools[Index].Items.Num())
	{
		UMeshComponent* Component = MakeEffect(Effect);
		EffectPools[Index].Items.Add(Component);
	}
	UMeshComponent* Component = EffectPools[Index].Items[EffectPools[Index].Used++];
	Component->SetVisibility(true);
	return Component;
}

// ---- Drawing ----

void AVBWorldView::ResetEffects()
{
	Bursts.Reset();
	Shake = 0.f;
	bCameraPlaced = false;
}

void AVBWorldView::Sync(const vb::Mission& Mission, float DeltaSeconds)
{
	Clock += DeltaSeconds;
	BeginDraw(false);

	const float Alpha = Mission.InterpolationAlpha();
	UpdateCamera(Mission, DeltaSeconds);
	ReadEvents(Mission);
	DrawBackground();
	DrawShips(Mission, Alpha);
	DrawShots(Mission, Alpha);
	DrawBursts(DeltaSeconds);

	// The home planet is close in the first mission and gone after that.
	if (Mission.GetMission().Number == 1)
	{
		const FVector At = Camera->GetComponentLocation();
		TakeModel(vb::EModel::Planet)->SetWorldTransform(FTransform(FRotator(70.f, -126.f, 0.f), FVector(At.X + 2750.0, At.Y * 0.7 - 1750.0, -2150.0), FVector(125.0)));
	}
	EndDraw();
}

void AVBWorldView::SyncHangar(int32 ShipIndex, float DeltaSeconds)
{
	Clock += DeltaSeconds;
	BeginDraw(true);

	Camera->SetWorldLocationAndRotation(FVector(-255.0, -20.0, 52.0), FRotator(-8.f, 0.f, 0.f));
	Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(26.f)) * GetAspect())));

	TakeModel(vb::EModel::Sky)->SetWorldTransform(FTransform(FRotator(0.f, -137.f, 0.f), Camera->GetComponentLocation(), FVector(900.0)));
	TakeModel(vb::EModel::Planet)->SetWorldTransform(FTransform(FRotator(28.f, -126.f + Clock * 0.4f, 0.f), FVector(2600.0, 330.0, -1130.0), FVector(150.0)));
	TakeModel(vb::EModel::Hangar)->SetWorldTransform(FTransform::Identity);

	// The ship hovers over its pad and turns slowly.
	const vb::EModel Model = static_cast<vb::EModel>(static_cast<int32>(vb::EModel::Vanguard) + ShipIndex);
	const FRotator Turn(FMath::Sin(Clock * 0.7f) * 0.8f, -146.f + Clock * 7.f, 0.f);
	TakeModel(Model)->SetWorldTransform(FTransform(Turn, FVector(0.0, 0.0, 2.0 + FMath::Sin(Clock * 1.1f) * 1.6), FVector(1.5)));
	EndDraw();
}

void AVBWorldView::BeginDraw(bool bInHangar)
{
	if (bHangarLit != bInHangar)
	{
		bHangarLit = bInHangar;
		Sun->SetVisibility(!bInHangar);
		SkyGlow->SetIntensity(bInHangar ? 0.8f : 3.f);
		for (USpotLightComponent* Light : HangarLights)
		{
			Light->SetVisibility(bInHangar);
		}
		// Lamps and floor lights are much closer than the ones in space, so they need less glow.
		Camera->PostProcessSettings.BloomIntensity = bInHangar ? 0.35f : 0.9f;
	}
	for (TArray<FVBPool>* Pools : { &ModelPools, &EffectPools })
	{
		for (FVBPool& Pool : *Pools)
		{
			Pool.Used = 0;
		}
	}
}

void AVBWorldView::EndDraw()
{
	for (TArray<FVBPool>* Pools : { &ModelPools, &EffectPools })
	{
		for (FVBPool& Pool : *Pools)
		{
			for (int32 i = Pool.Used; i < Pool.Items.Num(); ++i)
			{
				Pool.Items[i]->SetVisibility(false);
			}
		}
	}
}

void AVBWorldView::DrawShips(const vb::Mission& Mission, float Alpha)
{
	if (Mission.GetStage() != vb::EStage::Defeat)
	{
		const vb::Player& Player = Mission.GetPlayer();
		const FVector Pos = Smooth(Player, Alpha);
		const float Turn = FMath::Clamp(Player.Velocity.X / 270.f, -1.4f, 1.4f);
		// Ship models are listed in the same order as the tiers.
		const vb::EModel Model = static_cast<vb::EModel>(static_cast<int32>(vb::EModel::Vanguard) + Mission.GetLoadout().Ship.Tier - 1);
		TakeModel(Model)->SetWorldTransform(FTransform(FRotator(0.f, Turn * 7.f, Turn * 34.f), Pos));

		if (Player.ShieldActive > 0.f || Player.Has(vb::EPickupEffect::Invulnerable))
		{
			// The engine's ball is 100 units wide.
			TakeEffect(EEffect::Bubble)->SetWorldTransform(FTransform(FRotator(0.f, Clock * 115.f, 0.f), Pos, FVector(1.4)));
		}
	}

	for (const vb::Enemy& Enemy : Mission.GetEnemies())
	{
		const std::string& Name = Mission.GetData().Enemies[static_cast<size_t>(Enemy.Type)].Name;
		const vb::EModel Model = Name == "Bulwark" ? vb::EModel::Bulwark : (Name == "Fighter" ? vb::EModel::Fighter : vb::EModel::Scout);
		// They dive in from above the far edge of the field, and rock as they fly.
		const float Height = FMath::Max(0.f, Enemy.Pos.Y - 250.f) * 0.5f;
		const float Rock = FMath::Sin(Clock * 2.2f + Enemy.BaseX) * 12.f;
		TakeModel(Model)->SetWorldTransform(FTransform(FRotator(0.f, 180.f, Rock), Smooth(Enemy, Alpha, Height), FVector(1.15)));
	}

	const vb::Boss& Boss = Mission.GetBoss();
	const bool bWreck = Mission.GetStage() == vb::EStage::BossDefeat;
	if (Boss.Active || bWreck)
	{
		// The battleship lies across the field with its jaw to the left, tilted to show its deck.
		const float Height = (bWreck ? -30.f : 34.f) + FMath::Sin(Clock) * 5.f;
		TakeModel(vb::EModel::Dreadnought)->SetWorldTransform(FTransform(
			FRotator(bWreck ? -9.f : 0.f, -90.f, bWreck ? -34.f : -17.f), Smooth(Boss, Alpha, Height) + FVector(30.0, 0.0, 0.0)));
	}
}

void AVBWorldView::AddBeam(EEffect Effect, const FVector& Front, const FRotator& Rotation, float Width, float Length)
{
	// The beam model is one unit long, with its bright end half a unit ahead of its centre.
	const FVector Centre = Front - Rotation.Vector() * (Length * 0.5);
	TakeEffect(Effect)->SetWorldTransform(FTransform(Rotation, Centre, FVector(Length, Width, Width)));
}

void AVBWorldView::AddFlare(EEffect Effect, const FVector& Pos, float Size)
{
	TakeEffect(Effect)->SetWorldTransform(FTransform(FaceCamera, Pos, FVector(Size / 100.0)));
}

void AVBWorldView::DrawShots(const vb::Mission& Mission, float Alpha)
{
	for (const vb::Bullet& Bullet : Mission.GetBullets())
	{
		const FVector Pos = Smooth(Bullet, Alpha);
		const FRotator Rotation(0.f, FMath::RadiansToDegrees(FMath::Atan2(Bullet.Velocity.X, Bullet.Velocity.Y)), 0.f);
		switch (Bullet.Kind)
		{
		case vb::EShot::Laser:
			for (const double Side : { -9.0, 9.0 })
			{
				const FVector Front = Pos + FVector(30.0, Side, 0.0);
				AddBeam(EEffect::LaserOuter, Front, Rotation, 6.5f, 80.f);
				AddBeam(EEffect::LaserCore, Front, Rotation, 2.8f, 62.f);
			}
			break;
		case vb::EShot::Missile:
			TakeModel(vb::EModel::Missile)->SetWorldTransform(FTransform(Rotation, Pos));
			break;
		case vb::EShot::Enemy:
			AddBeam(EEffect::OrbTrail, Pos, Rotation, 13.f, 95.f);
			AddFlare(EEffect::OrbFlare, Pos, 38.f);
			TakeEffect(EEffect::OrbCore)->SetWorldTransform(FTransform(FRotator::ZeroRotator, Pos, FVector(0.092)));
			break;
		}
	}
	for (const vb::Pickup& Pickup : Mission.GetPickups())
	{
		const FVector Pos = Smooth(Pickup, Alpha);
		AddFlare(EEffect::PickupFlare, Pos, 80.f);
		TakeEffect(EEffect::PickupBubble)->SetWorldTransform(FTransform(FRotator(0.f, Clock * 170.f, 0.f), Pos, FVector(0.3)));
	}
}

void AVBWorldView::AddBurst(EEffect Kind, const FVector& Pos, float Duration, float Size)
{
	if (Bursts.Num() < MaxBursts)
	{
		Bursts.Add({ Kind, Pos, Duration, Duration, Size });
	}
}

void AVBWorldView::ReadEvents(const vb::Mission& Mission)
{
	const bool bBoss = Mission.GetBoss().Active;
	for (const vb::Event& Event : Mission.GetEvents())
	{
		const FVector Pos = ToWorld(Event.Pos);
		switch (Event.Type)
		{
		case vb::EEvent::PlayerShot:
			AddBurst(EEffect::MuzzleFlare, Pos + FVector(0.0, -9.0, 0.0), 0.07f, 26.f);
			AddBurst(EEffect::MuzzleFlare, Pos + FVector(0.0, 9.0, 0.0), 0.07f, 26.f);
			break;
		case vb::EEvent::Hit:
		{
			const bool bHitBoss = bBoss && Event.Pos.Y > 150.f;
			AddBurst(EEffect::HitFlare, Pos + FVector(0.0, 0.0, bHitBoss ? FMath::FRandRange(20.f, 70.f) : 6.f), 0.16f, 36.f);
			if (bHitBoss && FMath::FRand() < 0.12f)
			{
				// Now and then a hit breaks through, with a flash from the boss's shield.
				AddBurst(EEffect::Fire, Pos + FVector(-10.0, 0.0, 50.0), 0.5f, FMath::FRandRange(70.f, 120.f));
				AddBurst(EEffect::Bubble, Pos + FVector(0.0, 0.0, 40.0), 0.55f, FMath::FRandRange(110.f, 170.f));
			}
			break;
		}
		case vb::EEvent::Explosion:
			AddBurst(EEffect::Fire, Pos, 0.7f, Event.Size * 5.2f);
			AddBurst(EEffect::HitFlare, Pos, 0.2f, Event.Size * 11.f);
			break;
		case vb::EEvent::PlayerHit:
			Shake = FMath::Max(Shake, 0.5f);
			break;
		case vb::EEvent::BossPhase:
			Shake = 0.6f;
			break;
		case vb::EEvent::PlayerDestroyed:
		case vb::EEvent::BossDestroyed:
		{
			const bool bBossDied = Event.Type == vb::EEvent::BossDestroyed;
			const float Spread = bBossDied ? 230.f : 25.f;
			for (int32 i = 0; i < (bBossDied ? 16 : 4); ++i)
			{
				const FVector Offset(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-Spread, Spread), FMath::FRandRange(0.f, 70.f));
				AddBurst(EEffect::Fire, Pos + Offset, FMath::FRandRange(0.6f, 1.3f), FMath::FRandRange(120.f, 320.f));
			}
			Shake = 1.f;
			break;
		}
		default:
			break;
		}
	}
}

void AVBWorldView::DrawBursts(float DeltaSeconds)
{
	for (int32 i = Bursts.Num() - 1; i >= 0; --i)
	{
		FBurst& Burst = Bursts[i];
		Burst.Life -= DeltaSeconds;
		if (Burst.Life <= 0.f)
		{
			Bursts.RemoveAtSwap(i);
			continue;
		}
		const float Progress = 1.f - Burst.Life / Burst.Duration;
		UMeshComponent* Component = TakeEffect(Burst.Kind);
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
		if (Burst.Kind == EEffect::Bubble)
		{
			Component->SetWorldTransform(FTransform(FRotator(0.f, Clock * 80.f, 0.f), Burst.Pos, FVector(Burst.Size / 100.0)));
			if (Material)
			{
				Material->SetScalarParameterValue(TEXT("Strength"), 2.f * FMath::Min(1.f, Burst.Life * 4.f));
			}
			continue;
		}
		const float Shrink = Burst.Kind == EEffect::Fire ? 1.f : 1.f - Progress * 0.6f;
		Component->SetWorldTransform(FTransform(FaceCamera, Burst.Pos, FVector(Burst.Size * Shrink / 100.0)));
		if (Burst.Kind == EEffect::Fire && Material)
		{
			const int32 Frame = FMath::Min(15, FMath::FloorToInt32(Progress * 16.f));
			Material->SetScalarParameterValue(TEXT("OffsetU"), static_cast<float>(Frame % 4) * 0.25f);
			Material->SetScalarParameterValue(TEXT("OffsetV"), static_cast<float>(Frame / 4) * 0.25f);
		}
	}
}

void AVBWorldView::DrawBackground()
{
	// The sky surrounds the camera, so it never gets closer.
	TakeModel(vb::EModel::Sky)->SetWorldTransform(FTransform(FRotator(0.f, -126.f, 0.f), Camera->GetComponentLocation(), FVector(900.0)));

	// Asteroids drift past below and beside the field. They are scenery.
	FRandomStream Random(11);
	for (int32 i = 0; i < 22; ++i)
	{
		const float Across = Random.FRandRange(-1300.f, 1300.f);
		const float Height = -160.f - Random.FRandRange(0.f, 420.f) + (i % 4 == 0 ? 260.f : 0.f);
		const float Speed = Random.FRandRange(0.8f, 1.3f), Start = Random.FRandRange(0.f, 2600.f);
		const float Size = 0.5f + Random.FRand() * Random.FRand() * 5.f, Spin = Clock * Speed * 24.f;
		const float Along = 2100.f - FMath::Fmod(Start + Clock * 70.f * Speed, 2600.f);
		TakeModel(vb::EModel::Asteroid)->SetWorldTransform(FTransform(FRotator(Spin, Start, Spin * 0.7f), FVector(Along, Across, Height), FVector(Size)));
	}
}

float AVBWorldView::GetAspect() const
{
	FVector2D Size(16.0, 9.0);
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(Size);
	}
	return Size.Y > 0.0 ? static_cast<float>(Size.X / Size.Y) : 16.f / 9.f;
}

void AVBWorldView::UpdateCamera(const vb::Mission& Mission, float DeltaSeconds)
{
	// Trail slightly behind the ship, so quick moves can be felt.
	const vb::Vec2 Target = Mission.GetPlayer().Pos;
	const float Blend = bCameraPlaced ? 1.f - FMath::Exp(-9.f * DeltaSeconds) : 1.f;
	CameraFocus.X += (Target.X - CameraFocus.X) * Blend;
	CameraFocus.Y += (Target.Y - CameraFocus.Y) * Blend;
	bCameraPlaced = true;

	const vb::CameraView View = vb::FollowCamera(CameraFocus, Mission.GetData().Combat, GetAspect());
	Shake = FMath::Max(0.f, Shake - DeltaSeconds * 1.8f);
	const float Strength = Shake * Shake * 8.f;
	const FVector Offset(0.f, FMath::Sin(Clock * 71.f) * Strength, FMath::Sin(Clock * 53.f) * Strength);
	Camera->SetWorldLocationAndRotation(FVector(View.Y, View.X, View.Height) + Offset, FRotator(-View.PitchDown, 0.f, 0.f));
	Camera->SetFieldOfView(View.FieldOfView);

	// The engine's plane faces up, so point its up side back at the camera.
	FaceCamera = FRotationMatrix::MakeFromZX(-Camera->GetForwardVector(), Camera->GetUpVector()).Rotator();
}
