#include "CubeDashPawn.h"

#include "CubeDashGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UObject/ConstructorHelpers.h"

ACubeDashPawn::ACubeDashPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Body->SetStaticMesh(Cube.Object);
	}
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetRelativeScale3D(FVector(0.8f));

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(Body);
	Arm->TargetArmLength = 1600.f;
	Arm->bDoCollisionTest = false;
	Arm->bInheritPitch = false;
	Arm->bInheritYaw = false;
	Arm->bInheritRoll = false;
	Arm->SetUsingAbsoluteScale(true);
	Arm->SetRelativeRotation(FRotator(-55.f, 0.f, 0.f));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
}

void ACubeDashPawn::BeginPlay()
{
	Super::BeginPlay();
	// With no PlayerStart in the map the game mode spawns us at the origin.
	SetActorLocation(FVector(0.f, 0.f, 40.f));
}

void ACubeDashPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = Cast<APlayerController>(GetController());
	ACubeDashGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ACubeDashGameMode>() : nullptr;
	if (!PC || !GM)
	{
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::Escape))
	{
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
		return;
	}
	if (GM->IsOver())
	{
		if (PC->WasInputKeyJustPressed(EKeys::R) || PC->WasInputKeyJustPressed(EKeys::SpaceBar))
		{
			GM->Restart();
			SetActorLocation(FVector(0.f, 0.f, 40.f));
		}
		return;
	}

	FVector Dir = FVector::ZeroVector;
	if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up))    { Dir.X += 1.f; }
	if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down))  { Dir.X -= 1.f; }
	if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) { Dir.Y += 1.f; }
	if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left))  { Dir.Y -= 1.f; }

	if (!Dir.IsNearlyZero())
	{
		FVector Loc = GetActorLocation() + Dir.GetSafeNormal() * Speed * DeltaSeconds;
		const float Lim = CubeDash::ArenaHalfSize;
		Loc.X = FMath::Clamp(Loc.X, -Lim, Lim);
		Loc.Y = FMath::Clamp(Loc.Y, -Lim, Lim);
		Loc.Z = 40.f;
		SetActorLocation(Loc);
		// Spin the cube body only; the spring arm ignores parent rotation.
		Body->AddLocalRotation(FRotator(0.f, 360.f * DeltaSeconds, 0.f));
	}

	GM->CheckPickups(GetActorLocation());
}
