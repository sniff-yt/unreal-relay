#include "CubeDashHUD.h"

#include "CubeDashGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void ACubeDashHUD::DrawHUD()
{
	Super::DrawHUD();

	const ACubeDashGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ACubeDashGameMode>() : nullptr;
	if (!GM || !Canvas || !GEngine)
	{
		return;
	}
	UFont* Font = GEngine->GetLargeFont();

	DrawText(FString::Printf(TEXT("Gems: %d"), GM->GetScore()), FLinearColor::White, 40.f, 30.f, Font, 1.5f);
	DrawText(FString::Printf(TEXT("Time: %.0f"), GM->GetTimeLeft()), FLinearColor(1.f, 0.8f, 0.4f), 40.f, 70.f, Font, 1.5f);
	DrawText(TEXT("WASD / arrows to move   Esc to quit"), FLinearColor(0.7f, 0.7f, 0.7f), 40.f, Canvas->ClipY - 50.f, Font, 1.f);

	if (GM->IsOver())
	{
		const FString Msg = FString::Printf(TEXT("Time! You got %d gems. Press R to play again."), GM->GetScore());
		DrawText(Msg, FLinearColor::White, Canvas->ClipX * 0.5f - 300.f, Canvas->ClipY * 0.5f, Font, 2.f);
	}
}
