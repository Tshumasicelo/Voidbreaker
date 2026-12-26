#include "VBWorldView.h"

#include "Core/VBCamera.h"
#include "Core/VBOpening.h"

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
constexpr int32 MaxBursts = 64;
const FVector SunWay(0.45, 0.55, -0.9); // The way the key light travels, outside the opening film.
constexpr float FieldLength = 1000.f; // How long beams and lanes are drawn.

/** Colours of the key light in each region. The hangar comes first. */
const FLinearColor KeyColours[] = {
	FLinearColor(1.f, 0.95f, 0.9f), FLinearColor(1.f, 0.95f, 0.9f), FLinearColor(1.f, 0.74f, 0.6f), FLinearColor(0.82f, 0.86f, 1.f),
	FLinearColor(1.f, 0.88f, 0.72f), FLinearColor(0.62f, 0.8f, 1.f), FLinearColor(0.88f, 0.84f, 1.f),
};

/** The sun behind each region's scenery. Region 3 is inside a nebula and has none. */
struct FSunView
{
	FLinearColor Colour;
	float Strength;
	FVector Toward; // Ahead, across and up from the camera.
	float Size;
};
const FSunView Suns[] = {
	{ FLinearColor::Black, 0.f, FVector::ZeroVector, 1.f },
	{ FLinearColor(0.27f, 0.43f, 1.f), 0.3f, FVector(3600.0, -1520.0, -1430.0), 3700.f },
	{ FLinearColor(1.f, 0.19f, 0.04f), 0.26f, FVector(3700.0, 420.0, -150.0), 3000.f },
	{ FLinearColor::Black, 0.f, FVector::ZeroVector, 1.f },
	{ FLinearColor(1.f, 0.39f, 0.08f), 0.3f, FVector(2500.0, -650.0, 60.0), 2300.f },
	{ FLinearColor(0.05f, 1.f, 0.43f), 0.26f, FVector(2500.0, 620.0, 380.0), 2300.f },
	{ FLinearColor(0.49f, 0.36f, 1.f), 0.24f, FVector(2300.0, 0.0, 40.0), 2100.f },
};

vb::EModel ShipModel(int32 Tier)
{
	// Ship models are listed in the same order as the tiers.
	return static_cast<vb::EModel>(static_cast<int32>(vb::EModel::Vanguard) + Tier - 1);
}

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
	Sun->SetRelativeRotation(SunWay.Rotation());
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

	ModelPools.SetNum(static_cast<int32>(vb::EModel::Count) * static_cast<int32>(ELook::Count));
	EffectPools.SetNum(static_cast<int32>(EEffect::Count));
}

void AVBWorldView::BeginPlay()
{
	Super::BeginPlay();
	Sun->SetIntensity(LightIntensity);

	bHasMaterials = true;
	for (const TCHAR* Name : { TEXT("M_Hull"), TEXT("M_Glass"), TEXT("M_Glow"), TEXT("M_Flame"), TEXT("M_Sprite"), TEXT("M_Shield"), TEXT("M_Sky"), TEXT("M_Planet"), TEXT("M_Ghost"), TEXT("M_Lane") })
	{
		bHasMaterials = bHasMaterials && LoadGenerated<UMaterialInterface>(Name) != nullptr;
	}

	// Without its material a fan of light would be a solid grey sheet, so leave it out.
	bHasRays = LoadGenerated<UMaterialInterface>(TEXT("M_Ray")) != nullptr;

	// Each lamp has its own strength. The key lamp leads.
	const float Shares[] = { 1.f, 0.45f, 0.35f };
	for (int32 i = 0; i < HangarLights.Num(); ++i)
	{
		HangarLights[i]->SetIntensity(HangarLightIntensity * Shares[i]);
	}

	SetRegion(0);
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
		// The tint tells the worlds apart. Only home has blue air.
		if (Colour.B < 0.1f)
		{
			Material->SetTextureParameterValue(TEXT("Picture"), LoadGenerated<UTexture>(TEXT("PlanetRed")));
			Material->SetVectorParameterValue(TEXT("Air"), FLinearColor(0.38f, 0.15f, 0.063f));
		}
		else if (Colour.R < 0.1f)
		{
			Material->SetTextureParameterValue(TEXT("Picture"), LoadGenerated<UTexture>(TEXT("PlanetTeal")));
			Material->SetVectorParameterValue(TEXT("Air"), FLinearColor(0.17f, 0.52f, 0.5f));
		}
		else
		{
			Material->SetVectorParameterValue(TEXT("Air"), FLinearColor(0.1f, 0.42f, 1.f));
		}
		break;
	case vb::ESurface::Glass: Material = MakeMaterial(TEXT("M_Glass"), Colour); break;
	case vb::ESurface::Glow: Material = MakeMaterial(TEXT("M_Glow"), Colour); break;
	case vb::ESurface::Flame: Material = MakeMaterial(TEXT("M_Flame"), Colour); break;
	case vb::ESurface::Sky: Material = MakeMaterial(TEXT("M_Sky"), Colour); break;
	case vb::ESurface::Room: Material = MakeMaterial(TEXT("M_Room"), Colour); break;
	case vb::ESurface::Ray: Material = MakeMaterial(TEXT("M_Ray"), Colour); break;
	case vb::ESurface::Land:
		Material = MakeMaterial(TEXT("M_Land"), Colour);
		Material->SetVectorParameterValue(TEXT("Steep"), FLinearColor(0.025f, 0.007f, 0.009f));
		Material->SetVectorParameterValue(TEXT("Haze"), FLinearColor(0.023f, 0.003f, 0.0037f));
		break;
	}
	ModelMaterialKeys.Add({ Section.Surface, Colour });
	ModelMaterials.Add(Material);
	return Material;
}

UProceduralMeshComponent* AVBWorldView::MakeModel(vb::EModel Model, ELook Look)
{
	UMaterialInstanceDynamic* Override = nullptr;
	switch (Look)
	{
	case ELook::Cloaked: Override = MakeMaterial(TEXT("M_Ghost"), FLinearColor(0.05f, 0.22f, 1.f)); Override->SetScalarParameterValue(TEXT("Strength"), 0.9f); break;
	case ELook::Phased: Override = MakeMaterial(TEXT("M_Ghost"), FLinearColor(0.12f, 0.75f, 1.f)); Override->SetScalarParameterValue(TEXT("Strength"), 2.6f); break;
	case ELook::EchoReal: Override = MakeMaterial(TEXT("M_Ghost"), FLinearColor(0.44f, 0.16f, 1.f)); Override->SetScalarParameterValue(TEXT("Strength"), 3.f); break;
	case ELook::EchoFalse: Override = MakeMaterial(TEXT("M_Ghost"), FLinearColor(0.2f, 0.05f, 0.62f)); Override->SetScalarParameterValue(TEXT("Strength"), 1.2f); break;
	case ELook::Hollow: Override = MakeMaterial(TEXT("M_Hull"), FLinearColor(0.09f, 0.008f, 0.014f)); Override->SetScalarParameterValue(TEXT("Fill"), 1.6f); break;
	default: break;
	}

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
			FVector Along = FVector(1.0, 0.0, 0.0) - Normal * Normal.X;
			if (Section.Surface == vb::ESurface::Room)
			{
				// The rooms behind the glass need the exact direction of a row of windows.
				const size_t T = i - i % 3;
				const auto At = [&Section](size_t Index) { return FVector(Section.Positions[Index].X, Section.Positions[Index].Y, Section.Positions[Index].Z); };
				const FVector E1 = At(T + 1) - At(T), E2 = At(T + 2) - At(T);
				const double U1 = Section.U[T + 1] - Section.U[T], V1 = Section.V[T + 1] - Section.V[T], U2 = Section.U[T + 2] - Section.U[T], V2 = Section.V[T + 2] - Section.V[T];
				Along = (E1 * V2 - E2 * V1) * (U1 * V2 - U2 * V1 > 0.0 ? 1.0 : -1.0);
			}
			Tangents.Add(FProcMeshTangent(Along.IsNearlyZero(0.01) ? FVector(0.0, 1.0, 0.0) : Along.GetSafeNormal(), false));
			Triangles.Add(static_cast<int32>(i));
		}
		Component->CreateMeshSection_LinearColor(SectionIndex, Vertices, Triangles, Normals, UVs, TArray<FLinearColor>(), Tangents, false);
		// The dark copy keeps its own lights and flames. Ships made of light do not.
		const bool bKeep = Look == ELook::Hollow && Section.Surface != vb::ESurface::Hull && Section.Surface != vb::ESurface::Alien;
		Component->SetMaterial(SectionIndex, Override && !bKeep ? Override : GetModelMaterial(Section));
		++SectionIndex;
	}
	return Component;
}

UMeshComponent* AVBWorldView::MakeEffect(EEffect Effect)
{
	enum class EShape : uint8 { Beam, Flare, Ball, Sheet, Fan, Cone };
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
	case EEffect::HomingFlare: Colour = FLinearColor(1.f, 0.16f, 0.74f); break;
	case EEffect::HealFlare: Colour = FLinearColor(0.09f, 1.f, 0.54f); break;
	case EEffect::BeamOuter: Shape = EShape::Beam; Material = TEXT("M_Flame"); Colour = FLinearColor(1.f, 0.02f, 0.06f); Strength = 3.f; break;
	case EEffect::BeamCore: Shape = EShape::Beam; Material = TEXT("M_Flame"); Colour = FLinearColor(1.f, 0.6f, 0.64f); Strength = 3.f; break;
	case EEffect::SiegeOuter: Shape = EShape::Beam; Material = TEXT("M_Flame"); Colour = FLinearColor(1.f, 0.34f, 0.05f); Strength = 3.5f; break;
	case EEffect::SiegeCore: Shape = EShape::Beam; Material = TEXT("M_Flame"); Colour = FLinearColor(1.f, 0.88f, 0.62f); Strength = 4.f; break;
	case EEffect::LaneRed: Shape = EShape::Sheet; Material = TEXT("M_Lane"); Colour = FLinearColor(1.f, 0.04f, 0.07f); break;
	case EEffect::LaneAmber: Shape = EShape::Sheet; Material = TEXT("M_Lane"); Colour = FLinearColor(1.f, 0.35f, 0.03f); break;
	case EEffect::LaneViolet: Shape = EShape::Sheet; Material = TEXT("M_Lane"); Colour = FLinearColor(0.33f, 0.14f, 1.f); break;
	case EEffect::LaneGreen: Shape = EShape::Sheet; Material = TEXT("M_Lane"); Colour = FLinearColor(0.09f, 1.f, 0.54f); break;
	case EEffect::WellCore: Shape = EShape::Ball; Material = TEXT("M_Glow"); Colour = FLinearColor(0.002f, 0.f, 0.006f); Strength = 1.f; break;
	case EEffect::SignalFlare: Colour = FLinearColor(1.f, 0.04f, 0.05f); Strength = 4.f; break;
	case EEffect::SunRays: Shape = EShape::Fan; Material = TEXT("M_Ray"); break;
	case EEffect::SunFlare: break;
	case EEffect::Shockwave: Shape = EShape::Cone; Material = TEXT("M_Ray"); Colour = FLinearColor(0.21f, 0.79f, 1.f); break;
	case EEffect::RedShockwave: Shape = EShape::Cone; Material = TEXT("M_Ray"); Colour = FLinearColor(1.f, 0.1f, 0.05f); break;
	case EEffect::Count: break;
	}

	UMeshComponent* Component = nullptr;
	if (Shape == EShape::Beam)
	{
		Component = MakeModel(vb::EModel::Beam);
	}
	else if (Shape == EShape::Fan || Shape == EShape::Cone)
	{
		Component = MakeModel(Shape == EShape::Fan ? vb::EModel::Rays : vb::EModel::Shock);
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
	if (Shape == EShape::Beam && (Effect == EEffect::BeamOuter || Effect == EEffect::BeamCore || Effect == EEffect::SiegeOuter || Effect == EEffect::SiegeCore))
	{
		Instance->SetScalarParameterValue(TEXT("Fade"), 0.12f); // Bright along its whole length.
	}
	if (Effect == EEffect::Fire)
	{
		Instance->SetTextureParameterValue(TEXT("Picture"), LoadGenerated<UTexture>(TEXT("Fire")));
		Instance->SetScalarParameterValue(TEXT("Scale"), 0.25f); // One frame of the 4 x 4 sheet.
	}
	Component->SetMaterial(0, Instance);
	return Component;
}

UMeshComponent* AVBWorldView::TakeModel(vb::EModel Model, ELook Look)
{
	FVBPool& Pool = ModelPools[static_cast<int32>(Model) * static_cast<int32>(ELook::Count) + static_cast<int32>(Look)];
	if (Pool.Used == Pool.Items.Num())
	{
		UMeshComponent* Component = MakeModel(Model, Look);
		Pool.Items.Add(Component);
	}
	UMeshComponent* Component = Pool.Items[Pool.Used++];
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

// ---- Regions ----

void AVBWorldView::SetRegion(int32 Region)
{
	if (CurrentRegion == Region)
	{
		return;
	}
	CurrentRegion = Region;
	Sun->SetLightColor(KeyColours[FMath::Clamp(Region, 0, 6)]);

	// The hangar looks out on the same sky as the first mission.
	const FString SkyName = FString::Printf(TEXT("Sky%d"), FMath::Clamp(Region, 1, 6));
	UMeshComponent* Sky = TakeModel(vb::EModel::Sky);
	if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Sky->GetMaterial(0)))
	{
		Material->SetTextureParameterValue(TEXT("Picture"), LoadGenerated<UTexture>(*SkyName));
	}
	Sky->SetWorldTransform(FTransform(FRotator(0.f, -126.f, 0.f), Camera->GetComponentLocation(), FVector(900.0)));
	SkyGlow->RecaptureSky(); // Metal reflects the new sky.
}

/** For the radar blackouts. Only things that glow stay visible. */
void AVBWorldView::SetDarkness(float Amount)
{
	const float Light = 1.f - 0.93f * Amount;
	SceneLight = Light;
	Sun->SetIntensity(LightIntensity * Light);
	SkyGlow->SetIntensity(3.f * Light);
	SetStars(Light);
}

void AVBWorldView::SetStars(float Strength)
{
	if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(TakeModel(vb::EModel::Sky)->GetMaterial(0)))
	{
		Material->SetScalarParameterValue(TEXT("Strength"), Strength);
	}
	--ModelPools[static_cast<int32>(vb::EModel::Sky) * static_cast<int32>(ELook::Count)].Used; // Only looked at, not drawn.
}

// Large things that drift past below the field.
void AVBWorldView::DrawScenery(int32 Region)
{
	const auto Place = [this](vb::EModel Model, float Across, float Height, float Start, float Speed, float Size, const FRotator& Turn)
	{
		constexpr float Length = 3640.f;
		const float Past = FMath::Fmod(Start - Clock * Speed, Length);
		const float Along = (Past < 0.f ? Past + Length : Past) - 500.f;
		TakeModel(Model)->SetWorldTransform(FTransform(Turn, FVector(Along, Across, Height), FVector(Size)));
	};
	const auto Side = [](int32 i) { return i % 2 ? 1.f : -1.f; };
	if (Region > 0 && Region < static_cast<int32>(UE_ARRAY_COUNT(Suns)) && Suns[Region].Strength > 0.f)
	{
		DrawSun(Suns[Region].Colour, Suns[Region].Strength, Suns[Region].Toward, Suns[Region].Size);
	}
	switch (Region)
	{
	case 2:
		// Copies of the canyon, end to end. The last one is lost in the haze.
		for (int32 i = 0; i < (bSmooth ? 3 : 4); ++i)
		{
			const float Length = vb::RidgeLength * (bSmooth ? 3.f : 4.f);
			const float Past = FMath::Fmod(static_cast<float>(i) * vb::RidgeLength - Clock * 110.f, Length);
			TakeModel(vb::EModel::Ridge)->SetWorldTransform(FTransform(FRotator::ZeroRotator, FVector((Past < 0.f ? Past + Length : Past) - 1500.f, 0.0, -620.0)));
		}
		break;
	case 3:
		for (int32 i = 0; i < 14; ++i)
		{
			Place(vb::EModel::Crystal, Side(i) * (420.f + static_cast<float>(i % 5) * 190.f), -200.f - static_cast<float>(i % 4) * 90.f, static_cast<float>(i) * 260.f, 50.f,
				1.4f + static_cast<float>(i % 4) * 1.3f, FRotator(static_cast<float>(i) * 40.f + Clock * 6.f, static_cast<float>(i) * 70.f, 0.f));
		}
		break;
	case 4:
		for (int32 i = 0; i < 7; ++i)
		{
			Place(vb::EModel::Gantry, Side(i) * (760.f + static_cast<float>(i % 3) * 260.f), -330.f - static_cast<float>(i % 3) * 150.f, static_cast<float>(i) * 520.f, 60.f,
				1.5f, FRotator(0.f, 90.f + Side(i) * 7.f, 0.f));
		}
		for (int32 i = 0; i < 5; ++i)
		{
			Place(vb::EModel::Habitat, Side(i) * (620.f + static_cast<float>(i % 3) * 190.f), -380.f - static_cast<float>(i % 2) * 60.f, static_cast<float>(i) * 728.f + 200.f, 60.f,
				1.15f + static_cast<float>(i % 3) * 0.25f, FRotator(0.f, Side(i) * -18.f, 0.f));
		}
		for (int32 i = 0; i < 3; ++i)
		{
			Place(vb::EModel::Gate, static_cast<float>(i - 1) * 1500.f, -800.f, 900.f + static_cast<float>(i) * 1300.f, 25.f, 1.6f, FRotator(-68.f, static_cast<float>(i) * 17.f, 0.f));
		}
		break;
	case 5:
		for (int32 i = 0; i < 9; ++i)
		{
			Place(vb::EModel::Spire, Side(i) * (720.f + static_cast<float>(i % 4) * 230.f), -350.f - static_cast<float>(i % 3) * 90.f, static_cast<float>(i) * 420.f, 55.f,
				0.9f + static_cast<float>(i % 3) * 0.4f, FRotator(0.f, static_cast<float>(i) * 57.f, 0.f));
		}
		break;
	case 6:
		for (int32 i = 0; i < 5; ++i)
		{
			Place(vb::EModel::Gate, Side(i) * (900.f + static_cast<float>(i) * 260.f), -420.f + static_cast<float>(i) * 110.f, 600.f + static_cast<float>(i) * 760.f, 22.f,
				1.3f + static_cast<float>(i) * 0.25f, FRotator(-77.f, static_cast<float>(i) * 23.f, 0.f));
		}
		break;
	default:
		break;
	}
}

void AVBWorldView::DrawSun(const FLinearColor& Colour, float Strength, const FVector& Toward, float Size)
{
	if (!bHasRays)
	{
		return;
	}
	const auto Shine = [](UMeshComponent* Component, const FLinearColor& Tint, float Amount)
	{
		if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0)))
		{
			Material->SetVectorParameterValue(TEXT("Color"), Tint);
			Material->SetScalarParameterValue(TEXT("Strength"), Amount);
		}
	};
	const FVector At = Camera->GetComponentLocation() + Toward;
	// Two fans that turn slowly in opposite directions, so the shafts shimmer.
	for (int32 i = 0; i < (bSmooth ? 1 : 2); ++i)
	{
		UMeshComponent* Fan = TakeEffect(EEffect::SunRays);
		const FQuat Spin = FRotator(0.f, Clock * (i ? -1.2f : 1.7f), 0.f).Quaternion();
		Fan->SetWorldTransform(FTransform(FaceCamera.Quaternion() * Spin, At + FVector(-4.0 * i, 0.0, 0.0), FVector(Size * (i ? 0.8f : 1.f))));
		Shine(Fan, Colour, Strength * (i ? 0.7f : 1.f) * SceneLight);
	}
	UMeshComponent* Flare = TakeEffect(EEffect::SunFlare);
	Flare->SetWorldTransform(FTransform(FaceCamera, At, FVector(Size * 0.55f / 100.f)));
	Shine(Flare, Colour, Strength * 3.f * SceneLight);
}

void AVBWorldView::DrawShockwave(EEffect Kind, const FVector& Pos, const FRotator& Rotation, float Size, float Strength)
{
	if (!bHasRays)
	{
		return;
	}
	UMeshComponent* Wave = TakeEffect(Kind);
	Wave->SetWorldTransform(FTransform(Rotation, Pos, FVector(Size)));
	if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Wave->GetMaterial(0)))
	{
		Material->SetScalarParameterValue(TEXT("Strength"), Strength);
	}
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
	const int32 Region = Mission.GetMission().Number;
	SetRegion(Region);
	SetDarkness(Mission.GetBlackout());
	DyingSeconds = Mission.GetBoss().Dying || Mission.GetStage() == vb::EStage::BossDefeat ? DyingSeconds + DeltaSeconds : 0.f;
	Approach = Mission.InBossIntro() && !bWasIntro ? 1.f : Approach * FMath::Exp(-1.5f * DeltaSeconds);
	bWasIntro = Mission.InBossIntro();
	UpdateCamera(Mission, DeltaSeconds);
	ReadEvents(Mission);
	DrawBackground();
	DrawScenery(Region);
	DrawShips(Mission, Alpha);
	DrawBoss(Mission, Alpha);
	DrawThings(Mission, Alpha);
	DrawShots(Mission, Alpha);
	DrawBursts(DeltaSeconds);

	// The home planet is close in the first mission and gone after that.
	if (Region == 1)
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
	SetRegion(0);

	Camera->SetWorldLocationAndRotation(FVector(-255.0, -20.0, 52.0), FRotator(-8.f, 0.f, 0.f));
	Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(26.f)) * GetAspect())));

	TakeModel(vb::EModel::Sky)->SetWorldTransform(FTransform(FRotator(0.f, -137.f, 0.f), Camera->GetComponentLocation(), FVector(900.0)));
	TakeModel(vb::EModel::Planet)->SetWorldTransform(FTransform(FRotator(28.f, -126.f + Clock * 0.4f, 0.f), FVector(2600.0, 330.0, -1130.0), FVector(150.0)));
	TakeModel(vb::EModel::Hangar)->SetWorldTransform(FTransform::Identity);

	// The ship hovers over its pad and turns slowly.
	const vb::EModel Model = ShipModel(ShipIndex + 1);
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
	if (bFilmLight)
	{
		// The film is over, so put the light back.
		bFilmLight = false;
		if (UMaterialInstanceDynamic* Home = Cast<UMaterialInstanceDynamic>(TakeModel(vb::EModel::Planet)->GetMaterial(0)))
		{
			Home->SetVectorParameterValue(TEXT("Sunlight"), FLinearColor(0.f, 0.f, 0.f)); // Air all round again.
		}
		CurrentRegion = -1;
		Sun->SetRelativeRotation(SunWay.Rotation());
		Sun->SetIntensity(LightIntensity);
		SkyGlow->SetIntensity(bInHangar ? 0.8f : 3.f);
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
		const ELook Look = Player.Phased ? ELook::Phased : (Player.Cloaked ? ELook::Cloaked : ELook::Normal);
		// A barrel roll is one full turn on top of the bank. Joining the two as quaternions cannot lock up or flip.
		const float RollTime = Mission.GetData().Combat.RollSeconds;
		const float Rolled = Player.RollLeft > 0.f ? FMath::Clamp(1.f - Player.RollLeft / RollTime, 0.f, 1.f) : 0.f;
		const float Spin = 360.f * Player.RollSide * Rolled * Rolled * (3.f - 2.f * Rolled);
		const FQuat Heading = FRotator(0.f, Turn * 7.f, 0.f).Quaternion() * FRotator(0.f, 0.f, Turn * 34.f * (1.f - Rolled)).Quaternion() * FRotator(0.f, 0.f, Spin).Quaternion();
		TakeModel(ShipModel(Mission.GetLoadout().Ship.Tier), Look)->SetWorldTransform(FTransform(Heading, Pos));

		// A wave stands in front of the ship whenever it outruns its normal speed.
		const float Wave = Player.RollLeft > 0.f ? FMath::Sin(UE_PI * Rolled) : (Player.Phased || Player.Has(vb::EPickupEffect::SpeedMultiplier) ? 0.8f : 0.f);
		if (Wave > 0.05f)
		{
			DrawShockwave(EEffect::Shockwave, Pos + FVector(38.0, 0.0, 0.0), FRotator(0.f, Player.RollLeft > 0.f ? Player.RollSide * 28.f : 0.f, 0.f), 50.f, 0.38f * Wave);
		}

		if (Player.ShieldActive > 0.f || Player.Has(vb::EPickupEffect::Invulnerable))
		{
			// The engine's ball is 100 units wide.
			TakeEffect(EEffect::Bubble)->SetWorldTransform(FTransform(FRotator(0.f, Clock * 115.f, 0.f), Pos, FVector(1.4)));
		}
		if (Player.Sieging)
		{
			const FVector Tip = Pos + FVector(FieldLength + 30.0, 0.0, 0.0);
			AddBeam(EEffect::SiegeOuter, Tip, FRotator::ZeroRotator, 46.f, FieldLength);
			AddBeam(EEffect::SiegeCore, Tip, FRotator::ZeroRotator, 19.f, FieldLength);
		}
	}

	for (const vb::Enemy& Enemy : Mission.GetEnemies())
	{
		// Enemy models are listed in the same order as enemies.json.
		const vb::EModel Model = static_cast<vb::EModel>(static_cast<int32>(vb::EModel::Scout) + Enemy.Type);
		// They dive in from above the far edge of the field, and rock as they fly.
		const float Height = FMath::Max(0.f, Enemy.Pos.Y - 250.f) * 0.5f;
		const float Rock = FMath::Sin(Clock * 2.2f + Enemy.BaseX) * 12.f;
		const FVector Pos = Smooth(Enemy, Alpha, Height);
		TakeModel(Model)->SetWorldTransform(FTransform(FRotator(0.f, 180.f, Rock), Pos, FVector(1.15)));
		if (Enemy.Shielded)
		{
			TakeEffect(EEffect::Bubble)->SetWorldTransform(FTransform(FRotator(0.f, Clock * 60.f, 0.f), Pos + FVector(-16.0, 0.0, 0.0), FVector(0.34, 0.84, 0.62)));
		}
		if (Enemy.Meal)
		{
			AddFlare(EEffect::HealFlare, Pos, 90.f);
		}
		if (Model == vb::EModel::Interceptor && Enemy.Step == 2)
		{
			const FVector Way(Enemy.Velocity.Y, Enemy.Velocity.X, 0.0);
			DrawShockwave(EEffect::RedShockwave, Pos + Way.GetSafeNormal() * 26.0, Way.Rotation(), 32.f, 0.4f);
		}
		if (Model == vb::EModel::Interceptor && Enemy.Step == 1)
		{
			// The line it is about to ram along, from the interceptor past its target.
			const FVector Way = ToWorld(Enemy.Spot) - ToWorld(Enemy.Pos);
			const double Long = FMath::Max(1.0, Way.Size()) * 1.6;
			TakeEffect(EEffect::LaneRed)->SetWorldTransform(FTransform(Way.Rotation(), ToWorld(Enemy.Pos, 2.f) + Way * 0.8, FVector(Long / 100.0, 0.04, 1.0)));
		}
	}
}

void AVBWorldView::DrawBoss(const vb::Mission& Mission, float Alpha)
{
	const vb::Boss& Boss = Mission.GetBoss();
	const bool bWreck = Boss.Dying || Mission.GetStage() == vb::EStage::BossDefeat;
	if (!Boss.Data || (!Boss.Active && !bWreck && !Mission.InBossIntro()))
	{
		return;
	}
	const std::string& Name = Boss.Data->Name;
	const float Fall = FMath::Min(DyingSeconds, 6.f);
	const float Height = 34.f + FMath::Sin(Clock) * 5.f - Fall * 28.f;
	const FVector Pos = Smooth(Boss, Alpha, Height) + FVector(900.0, 0.0, 260.0) * Approach;
	const FRotator Facing(Fall * -3.f, 180.f, Fall * 9.f);

	if (Name == "Varkon" || Name == "Zerath")
	{
		// These two lie across the field with their jaws to the left, tilted to show the deck.
		TakeModel(Name == "Varkon" ? vb::EModel::Dreadnought : vb::EModel::Zerath)->SetWorldTransform(FTransform(
			FRotator(Fall * -3.f, -90.f, -17.f - Fall * 7.f), Pos + FVector(30.0, 0.0, 0.0)));
	}
	else if (Name == "EchoShade")
	{
		// Copies of the player's own ship. The real one is brighter.
		const vb::EModel Model = ShipModel(Mission.GetLoadout().Ship.Tier);
		TakeModel(Model, ELook::EchoReal)->SetWorldTransform(FTransform(Facing, Pos, FVector(1.15)));
		for (const float Decoy : Boss.Decoys)
		{
			if (!bWreck)
			{
				TakeModel(Model, ELook::EchoFalse)->SetWorldTransform(FTransform(Facing, Pos + FVector(0.0, Decoy, 0.0), FVector(1.15)));
			}
		}
	}
	else if (Name == "HollowCaptain")
	{
		TakeModel(ShipModel(Mission.GetLoadout().Ship.Tier), ELook::Hollow)->SetWorldTransform(FTransform(Facing, Pos, FVector(1.35)));
	}
	else if (Name == "Kraevon" && Boss.Phase == 2)
	{
		// The fortress is gone, and the pilot fights on in his own armour.
		TakeModel(vb::EModel::CyberTrooper)->SetWorldTransform(FTransform(Facing, Pos, FVector(4.2)));
	}
	else
	{
		const struct { const char* Name; vb::EModel Model; float Size; } Models[] = {
			{ "CinderWarden", vb::EModel::CinderWarden, 0.95f }, { "Drakthul", vb::EModel::Drakthul, 1.f }, { "Nyxara", vb::EModel::Nyxara, 1.f },
			{ "FoundryColossus", vb::EModel::FoundryColossus, 1.f }, { "Kraevon", vb::EModel::Kraevon, 1.f }, { "MawHerald", vb::EModel::MawHerald, 1.f },
			{ "Xerathion", vb::EModel::Xerathion, 1.15f },
		};
		for (const auto& Item : Models)
		{
			if (Name == Item.Name)
			{
				const FRotator Turn = Item.Model == vb::EModel::CinderWarden ? FRotator(0.f, Clock * 52.f, 0.f) : Facing;
				TakeModel(Item.Model)->SetWorldTransform(FTransform(Turn, Pos, FVector(Item.Size)));
			}
		}
		for (int32 i = 0; Name == "Nyxara" && i < 7; ++i)
		{
			const float Turn = Clock * 1.1f + static_cast<float>(i) * UE_TWO_PI / 7.f;
			TakeModel(vb::EModel::Crystal)->SetWorldTransform(FTransform(FRotator(0.f, FMath::RadiansToDegrees(Turn), 0.f),
				Pos + FVector(FMath::Sin(Turn) * 70.f, FMath::Cos(Turn) * 98.f, FMath::Sin(Turn * 2.f) * 16.f), FVector(0.8)));
		}
	}
	if (bWreck)
	{
		return;
	}

	const bool bTurrets = Name == "Kraevon";
	for (const vb::BossPart& Part : Boss.Parts)
	{
		TakeModel(bTurrets ? vb::EModel::Turret : vb::EModel::ArmourPlate)->SetWorldTransform(FTransform(
			FRotator(bTurrets ? 0.f : -28.f, 180.f, 0.f), Pos + FVector(bTurrets ? -40.0 : -52.0, Part.X, bTurrets ? 54.0 : 26.0)));
	}
	if (Boss.Dive == vb::Boss::EDive::Warning)
	{
		DrawLane(EEffect::LaneRed, Boss.DiveX, Boss.Data->HalfLength + Boss.Data->Radius, 0.22f, -4.f);
	}
	if (Boss.PullSeconds > 0.f)
	{
		// Bands of light rushing into the mouth.
		for (int32 i = 0; i < 5; ++i)
		{
			const float Part = FMath::Fmod(Clock * 1.4f + static_cast<float>(i) * 0.2f, 1.f);
			UMeshComponent* Band = TakeEffect(EEffect::LaneGreen);
			Band->SetWorldTransform(FTransform(FRotator::ZeroRotator, Pos + FVector(-60.0 - (1.0 - Part) * 380.0, 0.0, -20.0), FVector(0.08, 1.2 + (1.0 - Part) * 3.6, 1.0)));
		}
	}
}

/** A flat strip of light down the whole field. */
void AVBWorldView::DrawLane(EEffect Colour, float X, float HalfWidth, float Strength, float Height)
{
	UMeshComponent* Lane = TakeEffect(Colour);
	Lane->SetWorldTransform(FTransform(FRotator::ZeroRotator, FVector(0.0, X, Height), FVector(FieldLength / 100.0, HalfWidth / 50.0, 1.0)));
	if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Lane->GetMaterial(0)))
	{
		Material->SetScalarParameterValue(TEXT("Strength"), Strength);
	}
}

void AVBWorldView::DrawThings(const vb::Mission& Mission, float Alpha)
{
	for (const vb::Thing& Thing : Mission.GetThings())
	{
		const FVector Pos = Smooth(Thing, Alpha);
		const float Seed = static_cast<float>(Thing.Id), Ready = Thing.Warn > 0.f ? FMath::Min(1.f, Thing.Age / Thing.Warn) : 1.f;
		const FRotator Tumble(Clock * 45.f + Seed * 50.f, Clock * 28.f + Seed * 70.f, 0.f);
		switch (Thing.Kind)
		{
		case vb::EThing::Rock:
			TakeModel(vb::EModel::Asteroid)->SetWorldTransform(FTransform(Tumble, Pos, FVector(Thing.Radius / 9.5f)));
			break;
		case vb::EThing::Wreck:
			TakeModel(vb::EModel::Wreck)->SetWorldTransform(FTransform(Tumble, Pos, FVector(1.3)));
			break;
		case vb::EThing::Pod:
			TakeModel(vb::EModel::Pod)->SetWorldTransform(FTransform(FRotator(0.f, Clock * 23.f + Seed * 40.f, 0.f), Pos, FVector(1.2)));
			break;
		case vb::EThing::Beam:
		case vb::EThing::Crusher:
		{
			const bool bBeam = Thing.Kind == vb::EThing::Beam;
			const EEffect Colour = bBeam ? EEffect::LaneRed : EEffect::LaneAmber;
			if (!Thing.Active())
			{
				// Bright edges at once, with the middle filling as the moment comes closer.
				DrawLane(Colour, Thing.Pos.X - Thing.Radius, 1.3f, 1.6f, 1.f);
				DrawLane(Colour, Thing.Pos.X + Thing.Radius, 1.3f, 1.6f, 1.f);
				DrawLane(Colour, Thing.Pos.X, Thing.Radius, 0.1f + 0.3f * Ready, 0.f);
			}
			else if (bBeam)
			{
				const FVector Tip = Pos + FVector(FieldLength * 0.5 + 40.0, 0.0, 0.0);
				AddBeam(EEffect::BeamOuter, Tip, FRotator::ZeroRotator, Thing.Radius * 2.6f, FieldLength);
				AddBeam(EEffect::BeamCore, Tip, FRotator::ZeroRotator, Thing.Radius * 1.1f, FieldLength);
			}
			else
			{
				TakeModel(vb::EModel::Crusher)->SetWorldTransform(FTransform(FRotator::ZeroRotator, Pos, FVector(1.25, Thing.Radius / 52.f, 1.0)));
			}
			break;
		}
		case vb::EThing::Well:
			TakeEffect(EEffect::WellCore)->SetWorldTransform(FTransform(FRotator::ZeroRotator, Pos, FVector(Thing.Radius * 1.6f * Ready / 100.f)));
			TakeEffect(EEffect::Bubble)->SetWorldTransform(FTransform(FRotator(0.f, Clock * 230.f, 0.f), Pos, FVector(Thing.Radius * 3.4f * Ready / 100.f)));
			break;
		case vb::EThing::Echo:
			TakeEffect(EEffect::Bubble)->SetWorldTransform(FTransform(FRotator::ZeroRotator, Pos + FVector(0.0, 0.0, 20.0), FVector((40.f + Thing.Radius * 2.8f * Ready) / 100.f)));
			break;
		}
	}

	// The sides of the field, when they close in.
	if (Mission.GetEdge() < Mission.GetData().Combat.FieldHalfWidth - 4.f)
	{
		for (const float Side : { -1.f, 1.f })
		{
			const double X = Side * Mission.GetEdge();
			TakeEffect(EEffect::LaneViolet)->SetWorldTransform(FTransform(FRotator(0.f, 0.f, 90.f), FVector(0.0, X, 40.0), FVector(FieldLength / 100.0, 1.5, 1.0)));
			DrawLane(EEffect::LaneViolet, static_cast<float>(X), 2.5f, 1.6f, 1.f);
		}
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
			if (Bullet.Homing > 0.f)
			{
				AddFlare(EEffect::HomingFlare, Pos, 85.f);
			}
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
		case vb::EEvent::Slam:
			Shake = FMath::Max(Shake, 0.7f);
			break;
		case vb::EEvent::PartDestroyed:
			for (int32 i = 0; i < 4; ++i)
			{
				AddBurst(EEffect::Fire, Pos + FVector(FMath::FRandRange(-55.f, -20.f), FMath::FRandRange(-25.f, 25.f), 40.0), FMath::FRandRange(0.6f, 0.9f), FMath::FRandRange(120.f, 210.f));
			}
			Shake = FMath::Max(Shake, 0.4f);
			break;
		case vb::EEvent::Blink:
			AddBurst(EEffect::HitFlare, Pos + FVector(0.0, 0.0, 30.0), 0.4f, 350.f);
			AddBurst(EEffect::Bubble, Pos + FVector(0.0, 0.0, 30.0), 0.5f, Event.Size * 3.6f);
			break;
		case vb::EEvent::Roll:
			AddBurst(EEffect::MuzzleFlare, Pos, 0.25f, 260.f);
			break;
		case vb::EEvent::SpecialUsed:
			AddBurst(EEffect::MuzzleFlare, Pos, 0.4f, 420.f);
			if (Mission.GetLoadout().Ship.Special == "VoidStorm")
			{
				for (int32 i = 0; i < 5; ++i)
				{
					AddBurst(EEffect::Bubble, Pos + FVector(80.0 * i, 0.0, 10.0), 0.7f, 260.f + 190.f * static_cast<float>(i));
				}
				Shake = 0.8f;
			}
			break;
		case vb::EEvent::Heal:
			AddBurst(EEffect::Bubble, Pos + FVector(0.0, 0.0, 30.0), 0.6f, 260.f);
			break;
		case vb::EEvent::PlayerDestroyed:
		case vb::EEvent::BossDestroyed:
		{
			const bool bBossDied = Event.Type == vb::EEvent::BossDestroyed;
			const float Spread = bBossDied ? FMath::Min(260.f, Event.Size) : 25.f;
			for (int32 i = 0; i < (bBossDied ? 16 : 4); ++i)
			{
				const FVector Offset(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-Spread, Spread), FMath::FRandRange(0.f, 70.f));
				AddBurst(EEffect::Fire, Pos + Offset, bBossDied ? FMath::FRandRange(0.6f, 1.8f) : FMath::FRandRange(0.6f, 1.2f), FMath::FRandRange(120.f, 320.f));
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
	// While a boss is introduced, the camera drifts toward the middle to show both of them.
	vb::Vec2 Target = Mission.GetPlayer().Pos;
	if (Mission.InBossIntro())
	{
		Target.X *= 0.3f;
		FollowRate = 2.5f;
	}
	FollowRate = FMath::Min(9.f, FollowRate + 6.f * DeltaSeconds);
	const float Blend = bCameraPlaced ? 1.f - FMath::Exp(-FollowRate * DeltaSeconds) : 1.f;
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

// ---- Opening film ----

void AVBWorldView::SyncOpening(float Time, float DeltaSeconds)
{
	Clock += DeltaSeconds;
	BeginDraw(false);
	SetRegion(1);

	// The camera stays still, behind a long lens. Everything it sees is decided in Core/VBOpening.cpp.
	Camera->SetWorldLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(vb::Opening::FieldOfView * 0.5f)) * GetAspect())));
	FaceCamera = FRotationMatrix::MakeFromZX(-Camera->GetForwardVector(), Camera->GetUpVector()).Rotator();

	const vb::Opening::Scene Scene = vb::Opening::Shot(Time);
	bFilmLight = true;
	const FVector Way(Scene.Sun.X, Scene.Sun.Y, Scene.Sun.Z);
	Sun->SetRelativeRotation(Way.Rotation());
	Sun->SetLightColor(FLinearColor(Scene.SunColour.R, Scene.SunColour.G, Scene.SunColour.B));
	Sun->SetIntensity(LightIntensity * Scene.SunLevel);
	SkyGlow->SetIntensity(3.f * Scene.Fill);
	Camera->PostProcessSettings.BloomIntensity = 0.4f;
	SetStars(Scene.Stars);
	DrawBackground();

	for (const vb::Opening::Placed& Item : Scene.Models)
	{
		UMeshComponent* Component = TakeModel(Item.Model);
		Component->SetWorldTransform(FTransform(FRotator(Item.Pitch, Item.Yaw, Item.Roll), FVector(Item.At.X, Item.At.Y, Item.At.Z), FVector(Item.Size)));
		if (Item.Model == vb::EModel::Planet || Item.Model == vb::EModel::PlanetRed || Item.Model == vb::EModel::PlanetTeal)
		{
			// Air only shines on the side that the sun can reach.
			if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0)))
			{
				const FVector Unit = Way.GetSafeNormal();
				Material->SetVectorParameterValue(TEXT("Sunlight"), FLinearColor(static_cast<float>(Unit.X), static_cast<float>(Unit.Y), static_cast<float>(Unit.Z)));
			}
		}
	}
	for (const vb::Opening::Lamp& Lamp : Scene.Lamps)
	{
		AddFlare(EEffect::SignalFlare, FVector(Lamp.At.X, Lamp.At.Y, Lamp.At.Z), Lamp.Size * 2.f);
	}
	if (Scene.Wave > 0.f && !Scene.Models.empty())
	{
		const vb::Opening::Placed& Ship = Scene.Models[0];
		const FRotator Turn(Ship.Pitch, Ship.Yaw, Ship.Roll);
		DrawShockwave(EEffect::Shockwave, FVector(Ship.At.X, Ship.At.Y, Ship.At.Z) + Turn.Vector() * 44.0, Turn, 60.f, Scene.Wave);
	}
	EndDraw();
}
