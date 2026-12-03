#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CubeDashPawn.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;

// A cube you drive with WASD / arrow keys. Input is polled from the player
// controller, so no input mapping assets or ini axis mappings are needed.
UCLASS()
class ACubeDashPawn : public APawn
{
	GENERATED_BODY()

public:
	ACubeDashPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> Arm;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditAnywhere)
	float Speed = 900.f;
};
