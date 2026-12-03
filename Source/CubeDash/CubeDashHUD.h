#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CubeDashHUD.generated.h"

UCLASS()
class ACubeDashHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
