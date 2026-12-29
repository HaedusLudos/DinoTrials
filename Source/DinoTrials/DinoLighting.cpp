#include "DinoGame.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"

float ADinoGameMode::CycleTime(const UWorld* World)
{
    if (!World) return 0.f;
    const ADinoGameMode* Mode = Cast<ADinoGameMode>(World->GetAuthGameMode());
    return World->GetTimeSeconds() + (Mode ? Mode->TimeOffset : 0.f);
}

void ADinoGameMode::InitializeLighting()
{
    UWorld* World = GetWorld();
    World->SpawnActor<ASkyAtmosphere>();

    Sun = World->SpawnActor<ADirectionalLight>();
    Moon = World->SpawnActor<ADirectionalLight>();
    NightFill = World->SpawnActor<ADirectionalLight>();
    if (Sun)
    {
        UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetAtmosphereSunLightIndex(0);
        Light->SetAtmosphereSunLight(true);
        Light->SetLightSourceAngle(0.535f);
    }
    if (Moon)
    {
        UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Moon->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetAtmosphereSunLightIndex(1);
        Light->SetAtmosphereSunLight(true);
        Light->SetLightSourceAngle(0.7f);
        Light->SetLightColor(FLinearColor(0.72f, 0.82f, 1.f));
    }
    if (NightFill)
    {
        UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(NightFill->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetAtmosphereSunLight(false);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(0.42f, 0.57f, 1.f));
    }

    if (ASkyLight* Sky = World->SpawnActor<ASkyLight>())
    {
        USkyLightComponent* Light = Sky->GetLightComponent();
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRealTimeCaptureEnabled(true);
        Light->SetIntensity(1.f);
    }

    if (APostProcessVolume* Exposure = World->SpawnActor<APostProcessVolume>())
    {
        Exposure->bUnbound = true;
        Exposure->Priority = 100.f;
        Exposure->Settings.bOverride_AutoExposureMinBrightness = true;
        Exposure->Settings.bOverride_AutoExposureMaxBrightness = true;
        Exposure->Settings.bOverride_AutoExposureSpeedUp = true;
        Exposure->Settings.bOverride_AutoExposureSpeedDown = true;
        Exposure->Settings.AutoExposureMinBrightness = -4.f;
        Exposure->Settings.AutoExposureMaxBrightness = 16.f;
        Exposure->Settings.AutoExposureSpeedUp = 3.f;
        Exposure->Settings.AutoExposureSpeedDown = 1.5f;
    }
    UpdateLighting();
}

void ADinoGameMode::UpdateLighting()
{
    const float Seconds = CycleTime(GetWorld());
    const float Phase = DayFraction(Seconds);
    const float Elevation = FMath::Sin(Phase * 2.f * PI);
    const float Daylight = FMath::SmoothStep(-0.08f, 0.12f, Elevation);
    const float LunarCycle = FMath::Fmod(Seconds / (1200.f * 28.f), 1.f);
    const float Illumination = 0.5f + 0.5f * FMath::Cos(LunarCycle * 2.f * PI);
    const FRotator SunRotation(-360.f * Phase, -35.f, 0.f);
    const FRotator MoonRotation(-360.f * Phase + 180.f + 360.f * LunarCycle, -35.f, 0.f);
    if (Sun)
    {
        Sun->SetActorRotation(SunRotation);
        UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        Light->SetIntensity(65000.f * Daylight);
        const float Warmth = 1.f - FMath::SmoothStep(0.05f, 0.5f, Elevation);
        Light->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.97f, 0.9f),
            FLinearColor(1.f, 0.48f, 0.22f), Warmth));
    }
    if (Moon)
    {
        Moon->SetActorRotation(MoonRotation);
        CastChecked<UDirectionalLightComponent>(Moon->GetLightComponent())->SetIntensity(2.5f * FMath::Max(0.02f, Illumination));
    }
    if (NightFill)
    {
        NightFill->SetActorRotation(FRotator(-55.f, -25.f, 0.f));
        // A modest artistic fill keeps navigation legible even on moonless nights.
        CastChecked<UDirectionalLightComponent>(NightFill->GetLightComponent())->SetIntensity((1.f - Daylight) * 1.5f);
    }
}

void ADinoGameMode::AdvanceClock()
{
    TimeOffset += 300.f;
    UpdateLighting();
}
