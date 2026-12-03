#include "CubeDashGameMode.h"

#include "CubeDashHUD.h"
#include "CubeDashPawn.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ACubeDashGameMode::ACubeDashGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ACubeDashPawn::StaticClass();
	HUDClass = ACubeDashHUD::StaticClass();

	// Engine content only. /Engine/BasicShapes is force-cooked in DefaultGame.ini.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CubeMesh = Cube.Object;
	SphereMesh = Sphere.Object;
	PlaneMesh = Plane.Object;
	ShapeMaterial = Mat.Object;
}

void ACubeDashGameMode::StartPlay()
{
	Super::StartPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Floor: the engine plane is 100x100 units.
	const float FloorScale = (CubeDash::ArenaHalfSize * 2.f + 400.f) / 100.f;
	SpawnShape(PlaneMesh, FVector(0.f, 0.f, 0.f), FVector(FloorScale, FloorScale, 1.f), FLinearColor(0.05f, 0.06f, 0.09f));

	// Low walls so the arena edge is visible.
	const float Edge = CubeDash::ArenaHalfSize + 150.f;
	const float WallLen = (Edge * 2.f) / 100.f;
	const FLinearColor WallColor(0.78f, 0.33f, 0.24f);
	SpawnShape(CubeMesh, FVector(Edge, 0.f, 25.f), FVector(0.3f, WallLen, 0.5f), WallColor);
	SpawnShape(CubeMesh, FVector(-Edge, 0.f, 25.f), FVector(0.3f, WallLen, 0.5f), WallColor);
	SpawnShape(CubeMesh, FVector(0.f, Edge, 25.f), FVector(WallLen, 0.3f, 0.5f), WallColor);
	SpawnShape(CubeMesh, FVector(0.f, -Edge, 25.f), FVector(WallLen, 0.3f, 0.5f), WallColor);

	// Two movable directional lights (key + fill); nothing is baked.
	const FRotator KeyRot(-50.f, 30.f, 0.f);
	const FRotator FillRot(-30.f, 210.f, 0.f);
	if (ADirectionalLight* Key = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, KeyRot))
	{
		Key->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		Key->GetLightComponent()->SetIntensity(6.f);
	}
	if (ADirectionalLight* Fill = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FillRot))
	{
		Fill->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		Fill->GetLightComponent()->SetIntensity(2.f);
		Fill->GetLightComponent()->SetCastShadows(false);
	}

	SpawnWave();
}

AStaticMeshActor* ACubeDashGameMode::SpawnShape(UStaticMesh* Mesh, const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	UWorld* World = GetWorld();
	if (!World || !Mesh)
	{
		return nullptr;
	}
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
	if (!Actor)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetStaticMesh(Mesh);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Actor->SetActorScale3D(Scale);
	if (ShapeMaterial)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(ShapeMaterial, Actor);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Comp->SetMaterial(0, MID);
	}
	return Actor;
}

void ACubeDashGameMode::SpawnWave()
{
	for (int32 i = 0; i < 10; ++i)
	{
		const FVector Loc(
			FMath::FRandRange(-CubeDash::ArenaHalfSize, CubeDash::ArenaHalfSize),
			FMath::FRandRange(-CubeDash::ArenaHalfSize, CubeDash::ArenaHalfSize),
			60.f);
		const FLinearColor Color = FLinearColor::MakeFromHSV8(static_cast<uint8>(FMath::RandRange(0, 255)), 200, 255);
		if (AStaticMeshActor* Gem = SpawnShape(SphereMesh, Loc, FVector(0.6f), Color))
		{
			Pickups.Add(Gem);
		}
	}
}

void ACubeDashGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsOver())
	{
		return;
	}
	TimeLeft = FMath::Max(0.f, TimeLeft - DeltaSeconds);

	// Bob the gems up and down.
	SpinAngle += DeltaSeconds * 3.f;
	for (int32 i = 0; i < Pickups.Num(); ++i)
	{
		if (AStaticMeshActor* Gem = Pickups[i])
		{
			FVector L = Gem->GetActorLocation();
			L.Z = 60.f + 20.f * FMath::Sin(SpinAngle + i);
			Gem->SetActorLocation(L);
		}
	}
}

void ACubeDashGameMode::CheckPickups(const FVector& PlayerLocation)
{
	if (IsOver())
	{
		return;
	}
	for (int32 i = Pickups.Num() - 1; i >= 0; --i)
	{
		AStaticMeshActor* Gem = Pickups[i];
		if (!Gem)
		{
			Pickups.RemoveAt(i);
			continue;
		}
		if (FVector::Dist2D(Gem->GetActorLocation(), PlayerLocation) < 90.f)
		{
			Gem->Destroy();
			Pickups.RemoveAt(i);
			++Score;
		}
	}
	if (Pickups.Num() == 0)
	{
		TimeLeft += 10.f; // bonus time for clearing a wave
		SpawnWave();
	}
}

void ACubeDashGameMode::Restart()
{
	for (AStaticMeshActor* Gem : Pickups)
	{
		if (Gem)
		{
			Gem->Destroy();
		}
	}
	Pickups.Reset();
	Score = 0;
	TimeLeft = 60.f;
	SpawnWave();
}
