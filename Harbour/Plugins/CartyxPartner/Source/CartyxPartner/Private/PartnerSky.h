#pragma once
#include "CoreMinimal.h"

class UWorld;
class ADirectionalLight;
class AExponentialHeightFog;
class APointLight;
class ASkyLight;
class AStaticMeshActor;
class UMaterialParameterCollection;

namespace Crew
{
enum class ESkyPhase : uint8 { Dusk = 0, Night, Dawn, Day, Golden, Count };
enum class ECloudMode : uint8 { Partly = 0, Clear, Overcast, Count };
enum class EWeatherMode : uint8 { Dry = 0, Drizzle, Rain, Downpour, Snow, Count };

struct FSkyState
{
    ESkyPhase Phase = ESkyPhase::Dusk;
    ECloudMode Clouds = ECloudMode::Partly;
    EWeatherMode Weather = EWeatherMode::Dry;
    bool AutoCycle = false;

    // Continuous 24-hour clock (0..24) & smoothed runtime values.
    float Hour = 19.65f;
    float TargetHour = 19.65f;
    float CurClouds = 0.48f;
    float CurRain = 0.0f;
    float CurRainSpeed = 0.72f;
    float CurSnow = 0.0f;
    float CameraYawRad = 0.0f;
    double ChangedAt = -100.0;

    void Init(UWorld* World);
    void ApplyCommandLine();
    void Snap();
    void Tick(UWorld* World, double StreetClock, float Dt, double FocusY, bool Indoors);

    void CyclePhase(double StreetClock);
    void CycleClouds(double StreetClock);
    void CycleWeather(double StreetClock);
    void CyclePreset(int Delta, double StreetClock);
    void ToggleCycle(double StreetClock);
    void SetPreset(ESkyPhase InPhase, ECloudMode InClouds, EWeatherMode InWeather, bool Immediate = false);
    int PresetIndex = 0;

    FString PhaseName() const;
    FString CloudName() const;
    FString WeatherName() const;
    FString Summary() const;
    void SetWeatherOrigin(const FVector& Loc);

    static float PhaseToHour(ESkyPhase P);
    static float CloudModeToCover(ECloudMode C);

private:
    struct FLampEntry
    {
        TWeakObjectPtr<APointLight> Actor;
        float BaseIntensity = 0.0f;
    };

    TWeakObjectPtr<UMaterialParameterCollection> SkyMPC;
    TWeakObjectPtr<UMaterialParameterCollection> TideMPC;
    TWeakObjectPtr<ADirectionalLight> BuildingLight;
    TWeakObjectPtr<ADirectionalLight> PierLight;
    TWeakObjectPtr<ADirectionalLight> CelestialRimLight;
    TWeakObjectPtr<ASkyLight> SkyLightActor;
    TWeakObjectPtr<AExponentialHeightFog> FogActor;
    TWeakObjectPtr<AStaticMeshActor> SkyDomeActor;
    TWeakObjectPtr<AStaticMeshActor> SunActor;
    TWeakObjectPtr<AStaticMeshActor> MoonActor;
    TWeakObjectPtr<AStaticMeshActor> WeatherActor;
    TArray<FLampEntry> OutdoorLamps;
    float BaseFogStart = 6140.0f;
    bool Initialized = false;

    void PushToWorld(UWorld* World, double FocusY, bool Indoors);
};
}
