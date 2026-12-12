#include "LGVideoSettings.h"
#include "LGSpaceLightPawn.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace LGVideoSettings
{
static FIntPoint DesktopSize()
{
    const auto* Settings = UGameUserSettings::GetGameUserSettings();
    const FIntPoint Size = Settings ? Settings->GetDesktopResolution() : FIntPoint::ZeroValue;
    return Size.X > 0 && Size.Y > 0 ? Size : FIntPoint(1920, 1080);
}
TArray<FIntPoint> GetChoices()
{
    TArray<FIntPoint> Choices = {
        {1280,720}, {1280,800}, {1366,768}, {1600,900},
        {1920,1080}, {1920,1200}, {2560,1080}, {2560,1440},
        {2560,1600}, {3440,1440}, {3840,2160}
    };
    const FIntPoint Desktop = DesktopSize();
    Choices.RemoveAll([Desktop](FIntPoint Size) {
        return Size.X > Desktop.X || Size.Y > Desktop.Y;
    });
    if (Choices.IsEmpty())
    {
        Choices.Add(FIntPoint(FMath::Min(Desktop.X, 640), FMath::Min(Desktop.Y, 360)));
    }
    return Choices;
}
FIntPoint GetSelected()
{
    const auto Choices = GetChoices();
    FIntPoint Saved(0,0);
    GConfig->GetInt(TEXT("LittleGlow.Video"), TEXT("DisplayWidth"), Saved.X, GGameUserSettingsIni);
    GConfig->GetInt(TEXT("LittleGlow.Video"), TEXT("DisplayHeight"), Saved.Y, GGameUserSettingsIni);
    if (Choices.Contains(Saved)) return Saved;
    const FIntPoint Desktop = DesktopSize();
    FIntPoint Best = Choices[0];
    int64 Distance = MAX_int64;
    for (FIntPoint Choice : Choices)
    {
        const int64 DX = int64(Desktop.X) - Choice.X, DY = int64(Desktop.Y) - Choice.Y;
        if (DX*DX + DY*DY < Distance) { Distance = DX*DX + DY*DY; Best = Choice; }
    }
    return Best;
}
float GetAspectRatio()
{
    const FIntPoint Selected = GetSelected();
    return float(Selected.X) / FMath::Max(1, Selected.Y);
}
FVector2D FitContent(FVector2D Available, float AspectRatio)
{
    const float Ratio = FMath::Max(0.1f, AspectRatio);
    const float Width = FMath::Min(Available.X, Available.Y * Ratio);
    return FVector2D(Width, Width / Ratio);
}
void Apply(FIntPoint Resolution, UWorld* World)
{
    if (!GetChoices().Contains(Resolution)) return;
    GConfig->SetInt(TEXT("LittleGlow.Video"), TEXT("DisplayWidth"), Resolution.X, GGameUserSettingsIni);
    GConfig->SetInt(TEXT("LittleGlow.Video"), TEXT("DisplayHeight"), Resolution.Y, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
    if (World)
    {
        for (TActorIterator<ASpaceLightPawn> It(World); It; ++It)
            It->RefreshCompositionAspectRatio();
    }
    if (!World || World->WorldType != EWorldType::Game) return;
    auto* Settings = UGameUserSettings::GetGameUserSettings();
    if (!Settings) return;
    Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
    Settings->SetScreenResolution(DesktopSize());
    Settings->SetDynamicResolutionEnabled(false);
    Settings->SetResolutionScaleValueEx(100.f);
    Settings->ApplyResolutionSettings(false);
    Settings->ConfirmVideoMode();
    Settings->SaveSettings();
    if (auto* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        CVar->Set(100.f, ECVF_SetByGameSetting);
}
void Initialize(UWorld* World) { Apply(GetSelected(), World); }
}
