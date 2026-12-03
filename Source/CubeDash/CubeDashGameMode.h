#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CubeDashGameMode.generated.h"

class AStaticMeshActor;
class UStaticMesh;
class UMaterialInterface;

namespace CubeDash
{
	// Half the width of the playable square, in cm (UE units).
	constexpr float ArenaHalfSize = 1400.f;
}

// The whole game lives here: it builds the level from engine basic shapes at
// runtime (no .umap or .uasset in the repo), spawns gems, keeps score and time.
UCLASS()
class ACubeDashGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACubeDashGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Called by the pawn every frame with its location.
	void CheckPickups(const FVector& PlayerLocation);
	void Restart();

	int32 GetScore() const { return Score; }
	float GetTimeLeft() const { return TimeLeft; }
	bool IsOver() const { return TimeLeft <= 0.f; }

private:
	AStaticMeshActor* SpawnShape(UStaticMesh* Mesh, const FVector& Location, const FVector& Scale, const FLinearColor& Color);
	void SpawnWave();

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> PlaneMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> ShapeMaterial;

	UPROPERTY()
	TArray<TObjectPtr<AStaticMeshActor>> Pickups;

	int32 Score = 0;
	float TimeLeft = 60.f;
	float SpinAngle = 0.f;
};
