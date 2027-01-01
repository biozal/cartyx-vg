#include "PartnerSky.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Crew
{
namespace
{
struct FSkyKey
{
    float Hour;
    FLinearColor Zenith, Mid, Horizon, SunGlow;
    FLinearColor CloudLit, CloudShadow, Ambient, FogTint, FogInscatter;
    FLinearColor BuildingCol, PierCol;
    float BuildingInt, PierInt, FogDensity;
    float BuildPitch, BuildYaw, PierPitch, PierYaw;
    float Lamp, Stars, SunVis, MoonVis;
    FVector SunDir, MoonDir;
};

static FLinearColor LerpC(const FLinearColor& A, const FLinearColor& B, float T)
{
    return FLinearColor(
        FMath::Lerp(A.R, B.R, T),
        FMath::Lerp(A.G, B.G, T),
        FMath::Lerp(A.B, B.B, T),
        FMath::Lerp(A.A, B.A, T));
}

static FVector LerpDir(const FVector& A, const FVector& B, float T)
{
    // SunDir & MoonDir store (azimRad, normalizedSkyHeight, 0) for isotropic dome framing.
    return FMath::Lerp(A, B, T);
}

static float SmoothT(float T)
{
    T = FMath::Clamp(T, 0.f, 1.f);
    return T * T * (3.f - 2.f * T);
}

static FSkyKey EvalSky(float Hour)
{
    // Cyclic 24-hour keyframes sorted by Hour.
    static const FSkyKey Keys[] = {
        // 0:00 Midnight / Deep Night
        {
            0.0f,
            {0.0020f, 0.0055f, 0.022f, 1.f},
            {0.0075f, 0.0185f, 0.058f, 1.f},
            {0.026f,  0.048f,  0.105f, 1.f},
            {0.018f,  0.036f,  0.085f, 0.14f},
            {0.098f,  0.136f,  0.228f, 1.f},
            {0.006f,  0.011f,  0.028f, 1.f},
            {0.019f,  0.029f,  0.058f, 1.f},
            {0.016f,  0.028f,  0.066f, 1.f},
            {0.022f,  0.042f,  0.095f, 1.f},
            {0.44f,   0.60f,   1.00f,  1.f},
            {0.34f,   0.52f,   1.00f,  1.f},
            2.10f, 1.22f, 0.032f,
            -40.f, 50.f, -50.f, 36.f,
            1.0f, 1.0f, 0.0f, 1.0f,
            FVector(-0.18f, -0.45f, 0.f),
            FVector(0.085f, 0.49f, 0.f)
        },
        // 4:30 Pre-dawn blue
        {
            4.5f,
            {0.006f,  0.015f,  0.058f, 1.f},
            {0.030f,  0.056f,  0.142f, 1.f},
            {0.175f,  0.145f,  0.195f, 1.f},
            {0.380f,  0.170f,  0.115f, 0.52f},
            {0.260f,  0.225f,  0.310f, 1.f},
            {0.024f,  0.034f,  0.082f, 1.f},
            {0.034f,  0.042f,  0.078f, 1.f},
            {0.054f,  0.060f,  0.112f, 1.f},
            {0.072f,  0.082f,  0.155f, 1.f},
            {0.58f,   0.64f,   0.96f,  1.f},
            {0.48f,   0.58f,   0.92f,  1.f},
            2.80f, 1.55f, 0.034f,
            -34.f, 36.f, -44.f, 26.f,
            0.88f, 0.62f, 0.0f, 0.42f,
            FVector(0.24f, -0.10f, 0.f),
            FVector(-0.14f, 0.42f, 0.f)
        },
        // 6:05 Dawn / Sunrise
        {
            6.05f,
            {0.024f,  0.068f,  0.245f, 1.f},
            {0.225f,  0.205f,  0.375f, 1.f},
            {0.840f,  0.395f,  0.195f, 1.f},
            {1.350f,  0.530f,  0.155f, 1.05f},
            {1.050f,  0.640f,  0.380f, 1.f},
            {0.105f,  0.108f,  0.215f, 1.f},
            {0.085f,  0.082f,  0.112f, 1.f},
            {0.215f,  0.170f,  0.175f, 1.f},
            {0.275f,  0.210f,  0.205f, 1.f},
            {1.00f,   0.73f,   0.49f,  1.f},
            {1.00f,   0.77f,   0.56f,  1.f},
            5.80f, 3.25f, 0.020f,
            -26.f, 40.f, -44.f, 24.f,
            0.38f, 0.06f, 0.90f, 0.0f,
            FVector(0.11f, 0.30f, 0.f),
            FVector(-0.24f, -0.18f, 0.f)
        },
        // 9:30 Morning
        {
            9.5f,
            {0.022f,  0.125f,  0.515f, 1.f},
            {0.098f,  0.295f,  0.715f, 1.f},
            {0.405f,  0.595f,  0.845f, 1.f},
            {1.020f,  0.860f,  0.640f, 0.45f},
            {1.140f,  1.100f,  1.020f, 1.f},
            {0.165f,  0.240f,  0.405f, 1.f},
            {0.122f,  0.152f,  0.195f, 1.f},
            {0.205f,  0.325f,  0.515f, 1.f},
            {0.265f,  0.415f,  0.645f, 1.f},
            {1.00f,   0.93f,   0.83f,  1.f},
            {1.00f,   0.95f,   0.87f,  1.f},
            7.80f, 4.35f, 0.011f,
            -40.f, 34.f, -48.f, 24.f,
            0.0f, 0.0f, 1.0f, 0.0f,
            FVector(0.10f, 0.48f, 0.f),
            FVector(-0.22f, -0.40f, 0.f)
        },
        // 13:20 Clear Afternoon / Day
        {
            13.20f,
            {0.016f,  0.112f,  0.525f, 1.f},
            {0.082f,  0.285f,  0.735f, 1.f},
            {0.395f,  0.615f,  0.865f, 1.f},
            {1.050f,  0.940f,  0.740f, 0.42f},
            {1.180f,  1.150f,  1.080f, 1.f},
            {0.160f,  0.238f,  0.405f, 1.f},
            {0.132f,  0.165f,  0.212f, 1.f},
            {0.205f,  0.335f,  0.535f, 1.f},
            {0.265f,  0.425f,  0.665f, 1.f},
            {1.00f,   0.95f,   0.88f,  1.f},
            {1.00f,   0.96f,   0.91f,  1.f},
            8.35f, 4.60f, 0.009f,
            -46.f, 36.f, -52.f, 28.f,
            0.0f, 0.0f, 1.0f, 0.0f,
            FVector(0.085f, 0.56f, 0.f),
            FVector(-0.20f, -0.45f, 0.f)
        },
        // 16:45 Late Afternoon
        {
            16.75f,
            {0.034f,  0.135f,  0.485f, 1.f},
            {0.175f,  0.315f,  0.645f, 1.f},
            {0.650f,  0.560f,  0.465f, 1.f},
            {1.180f,  0.740f,  0.380f, 0.75f},
            {1.080f,  0.880f,  0.660f, 1.f},
            {0.185f,  0.220f,  0.345f, 1.f},
            {0.115f,  0.122f,  0.145f, 1.f},
            {0.265f,  0.285f,  0.355f, 1.f},
            {0.335f,  0.355f,  0.435f, 1.f},
            {1.00f,   0.84f,   0.64f,  1.f},
            {1.00f,   0.86f,   0.68f,  1.f},
            7.40f, 4.05f, 0.016f,
            -31.f, 48.f, -38.f, 34.f,
            0.08f, 0.0f, 1.0f, 0.0f,
            FVector(0.13f, 0.48f, 0.f),
            FVector(0.24f, -0.22f, 0.f)
        },
        // 18:45 Golden Hour / Sunset
        {
            18.45f,
            {0.020f,  0.062f,  0.235f, 1.f},
            {0.220f,  0.168f,  0.315f, 1.f},
            {0.920f,  0.390f,  0.120f, 1.f},
            {1.480f,  0.560f,  0.125f, 1.15f},
            {1.160f,  0.610f,  0.255f, 1.f},
            {0.105f,  0.090f,  0.175f, 1.f},
            {0.088f,  0.072f,  0.092f, 1.f},
            {0.245f,  0.158f,  0.130f, 1.f},
            {0.305f,  0.188f,  0.150f, 1.f},
            {1.00f,   0.64f,   0.32f,  1.f},
            {1.00f,   0.68f,   0.38f,  1.f},
            6.35f, 3.35f, 0.018f,
            -21.f, 56.f, -32.f, 40.f,
            0.58f, 0.04f, 0.96f, 0.0f,
            FVector(0.085f, 0.28f, 0.f),
            FVector(0.14f, 0.14f, 0.f)
        },
        // 19:65 Dusk / Blue Hour (classic Boston opening look)
        {
            19.65f,
            {0.007f,  0.017f,  0.068f, 1.f},
            {0.034f,  0.080f,  0.185f, 1.f},
            {0.145f,  0.200f,  0.305f, 1.f},
            {0.295f,  0.175f,  0.072f, 0.85f},
            {0.255f,  0.295f,  0.395f, 1.f},
            {0.028f,  0.048f,  0.102f, 1.f},
            {0.038f,  0.052f,  0.082f, 1.f},
            {0.043f,  0.057f,  0.135f, 1.f},
            {0.067f,  0.102f,  0.225f, 1.f},
            {0.57f,   0.69f,   1.00f,  1.f},
            {0.38f,   0.58f,   1.00f,  1.f},
            3.55f, 1.85f, 0.034f,
            -33.f, 61.f, -49.f, 38.f,
            1.0f, 0.36f, 0.0f, 0.28f,
            FVector(0.05f, -0.14f, 0.f),
            FVector(0.09f, 0.49f, 0.f)
        },
        // 21:30 Nightfall
        {
            21.5f,
            {0.0025f, 0.0065f, 0.026f, 1.f},
            {0.010f,  0.023f,  0.066f, 1.f},
            {0.036f,  0.064f,  0.128f, 1.f},
            {0.042f,  0.052f,  0.102f, 0.20f},
            {0.115f,  0.155f,  0.252f, 1.f},
            {0.009f,  0.016f,  0.040f, 1.f},
            {0.022f,  0.034f,  0.064f, 1.f},
            {0.020f,  0.033f,  0.076f, 1.f},
            {0.026f,  0.049f,  0.108f, 1.f},
            {0.46f,   0.62f,   1.00f,  1.f},
            {0.35f,   0.54f,   1.00f,  1.f},
            2.35f, 1.35f, 0.033f,
            -38.f, 54.f, -50.f, 37.f,
            1.0f, 0.92f, 0.0f, 0.92f,
            FVector(0.0f, -0.32f, 0.f),
            FVector(0.088f, 0.49f, 0.f)
        },
    };
    static constexpr int N = UE_ARRAY_COUNT(Keys);
    float H = FMath::Fmod(Hour, 24.f);
    if (H < 0.f) H += 24.f;

    int I0 = N - 1, I1 = 0;
    float H0 = Keys[N - 1].Hour, H1 = Keys[0].Hour + 24.f;
    for (int I = 0; I < N - 1; ++I)
    {
        if (H >= Keys[I].Hour && H < Keys[I + 1].Hour)
        {
            I0 = I; I1 = I + 1;
            H0 = Keys[I].Hour; H1 = Keys[I + 1].Hour;
            break;
        }
    }
    float T = SmoothT((H - H0) / FMath::Max(0.001f, H1 - H0));
    const FSkyKey& A = Keys[I0];
    const FSkyKey& B = Keys[I1];
    FSkyKey Out;
    Out.Hour = H;
    Out.Zenith = LerpC(A.Zenith, B.Zenith, T);
    Out.Mid = LerpC(A.Mid, B.Mid, T);
    Out.Horizon = LerpC(A.Horizon, B.Horizon, T);
    Out.SunGlow = LerpC(A.SunGlow, B.SunGlow, T);
    Out.CloudLit = LerpC(A.CloudLit, B.CloudLit, T);
    Out.CloudShadow = LerpC(A.CloudShadow, B.CloudShadow, T);
    Out.Ambient = LerpC(A.Ambient, B.Ambient, T);
    Out.FogTint = LerpC(A.FogTint, B.FogTint, T);
    Out.FogInscatter = LerpC(A.FogInscatter, B.FogInscatter, T);
    Out.BuildingCol = LerpC(A.BuildingCol, B.BuildingCol, T);
    Out.PierCol = LerpC(A.PierCol, B.PierCol, T);
    Out.BuildingInt = FMath::Lerp(A.BuildingInt, B.BuildingInt, T);
    Out.PierInt = FMath::Lerp(A.PierInt, B.PierInt, T);
    Out.FogDensity = FMath::Lerp(A.FogDensity, B.FogDensity, T);
    Out.BuildPitch = FMath::Lerp(A.BuildPitch, B.BuildPitch, T);
    Out.BuildYaw = FMath::Lerp(A.BuildYaw, B.BuildYaw, T);
    Out.PierPitch = FMath::Lerp(A.PierPitch, B.PierPitch, T);
    Out.PierYaw = FMath::Lerp(A.PierYaw, B.PierYaw, T);
    Out.Lamp = FMath::Lerp(A.Lamp, B.Lamp, T);
    Out.Stars = FMath::Lerp(A.Stars, B.Stars, T);
    Out.SunVis = FMath::Lerp(A.SunVis, B.SunVis, T);
    Out.MoonVis = FMath::Lerp(A.MoonVis, B.MoonVis, T);
    Out.SunDir = LerpDir(A.SunDir, B.SunDir, T);
    Out.MoonDir = LerpDir(A.MoonDir, B.MoonDir, T);
    return Out;
}
} // namespace

float FSkyState::PhaseToHour(ESkyPhase P)
{
    switch (P)
    {
        case ESkyPhase::Night:  return 23.25f;
        case ESkyPhase::Dawn:   return 6.05f;
        case ESkyPhase::Day:    return 13.20f;
        case ESkyPhase::Golden: return 18.45f;
        default:                return 19.65f; // Dusk
    }
}

float FSkyState::CloudModeToCover(ECloudMode C)
{
    switch (C)
    {
        case ECloudMode::Clear:    return 0.0f;
        case ECloudMode::Overcast: return 0.90f;
        default:                   return 0.48f; // Partly
    }
}

FString FSkyState::PhaseName() const
{
    if (AutoCycle)
    {
        if (Hour < 5.0f || Hour >= 21.0f) return TEXT("Night (cycle)");
        if (Hour < 7.5f) return TEXT("Dawn (cycle)");
        if (Hour < 17.0f) return TEXT("Day (cycle)");
        if (Hour < 19.1f) return TEXT("Golden Hour (cycle)");
        return TEXT("Dusk (cycle)");
    }
    switch (Phase)
    {
        case ESkyPhase::Night:  return TEXT("Night");
        case ESkyPhase::Dawn:   return TEXT("Dawn");
        case ESkyPhase::Day:    return TEXT("Day");
        case ESkyPhase::Golden: return TEXT("Golden Hour");
        default:                return TEXT("Dusk");
    }
}

FString FSkyState::CloudName() const
{
    switch (Clouds)
    {
        case ECloudMode::Clear:    return TEXT("Clear sky");
        case ECloudMode::Overcast: return TEXT("Overcast");
        default:                   return TEXT("Partly cloudy");
    }
}

FString FSkyState::WeatherName() const
{
    switch (Weather)
    {
        case EWeatherMode::Drizzle:  return TEXT("Drizzle");
        case EWeatherMode::Rain:     return TEXT("Rain");
        case EWeatherMode::Downpour: return TEXT("Downpour");
        case EWeatherMode::Snow:     return TEXT("Snow");
        default:                     return TEXT("Dry");
    }
}

FString FSkyState::Summary() const
{
    return PhaseName() + TEXT("   ·   ") + CloudName() + TEXT("   ·   ") + WeatherName();
}

void FSkyState::Init(UWorld* World)
{
    if (!World) return;
    SkyMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Study/MPC_BostonSky.MPC_BostonSky"));
    TideMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Study/MPC_HarbourTide.MPC_HarbourTide"));
    BuildingLight.Reset();
    PierLight.Reset();
    CelestialRimLight.Reset();
    SkyLightActor.Reset();
    FogActor.Reset();
    SkyDomeActor.Reset();
    SunActor.Reset();
    MoonActor.Reset();
    WeatherActor.Reset();
    OutdoorLamps.Reset();

    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
    {
        if (It->ActorHasTag(TEXT("BostonCelestialRim")))
        {
            CelestialRimLight = *It;
            continue;
        }
        auto* C = Cast<UDirectionalLightComponent>(It->GetLightComponent());
        if (!C) continue;
        if (C->LightingChannels.bChannel1 && !C->LightingChannels.bChannel0) BuildingLight = *It;
        else if (C->LightingChannels.bChannel0) PierLight = *It;
    }
    if (TActorIterator<ASkyLight> It(World); It)
    {
        SkyLightActor = *It;
    }
    if (TActorIterator<AExponentialHeightFog> It(World); It)
    {
        FogActor = *It;
        if (auto* FC = It->GetComponent()) BaseFogStart = FC->StartDistance;
    }
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        if (It->ActorHasTag(TEXT("BostonWeather"))) WeatherActor = *It;
        else if (It->ActorHasTag(TEXT("BostonSkyDome"))) SkyDomeActor = *It;
        else if (It->ActorHasTag(TEXT("BostonSun3D"))) SunActor = *It;
        else if (It->ActorHasTag(TEXT("BostonMoon3D"))) MoonActor = *It;
    }
    for (TActorIterator<APointLight> It(World); It; ++It)
    {
        // Outdoor wharf, street and town lamps live at Y > -10000; workroom interiors are at Y <= -14000.
        if (It->GetActorLocation().Y > -10000.0)
        {
            if (auto* LC = It->GetLightComponent())
                OutdoorLamps.Add({*It, LC->Intensity});
        }
    }
    Initialized = true;
    ApplyCommandLine();
    Snap();
    PushToWorld(World, 0.0, false);
}

void FSkyState::ApplyCommandLine()
{
    FString Val;
    if (FParse::Value(FCommandLine::Get(), TEXT("SkyPhase="), Val))
    {
        Val.ToLowerInline();
        if (Val == TEXT("night")) Phase = ESkyPhase::Night;
        else if (Val == TEXT("dawn") || Val == TEXT("sunrise")) Phase = ESkyPhase::Dawn;
        else if (Val == TEXT("day") || Val == TEXT("noon")) Phase = ESkyPhase::Day;
        else if (Val == TEXT("golden") || Val == TEXT("sunset")) Phase = ESkyPhase::Golden;
        else Phase = ESkyPhase::Dusk;
        TargetHour = PhaseToHour(Phase);
    }
    float CustomHour = -1.f;
    if (FParse::Value(FCommandLine::Get(), TEXT("SkyHour="), CustomHour) && CustomHour >= 0.f)
    {
        TargetHour = FMath::Fmod(CustomHour, 24.f);
    }
    if (FParse::Value(FCommandLine::Get(), TEXT("SkyClouds="), Val))
    {
        Val.ToLowerInline();
        if (Val == TEXT("clear") || Val == TEXT("none")) Clouds = ECloudMode::Clear;
        else if (Val == TEXT("overcast") || Val == TEXT("heavy")) Clouds = ECloudMode::Overcast;
        else Clouds = ECloudMode::Partly;
    }
    if (FParse::Value(FCommandLine::Get(), TEXT("SkyWeather="), Val))
    {
        Val.ToLowerInline();
        if (Val == TEXT("drizzle") || Val == TEXT("light")) Weather = EWeatherMode::Drizzle;
        else if (Val == TEXT("rain")) Weather = EWeatherMode::Rain;
        else if (Val == TEXT("downpour") || Val == TEXT("storm") || Val == TEXT("heavy")) Weather = EWeatherMode::Downpour;
        else if (Val == TEXT("snow")) Weather = EWeatherMode::Snow;
        else Weather = EWeatherMode::Dry;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("SkyCycle"))) AutoCycle = true;
}

static float WeatherRainAmt(EWeatherMode W)
{
    switch (W)
    {
        case EWeatherMode::Drizzle:  return 0.32f;
        case EWeatherMode::Rain:     return 0.68f;
        case EWeatherMode::Downpour: return 1.00f;
        default:                     return 0.0f;
    }
}

static float WeatherRainSpd(EWeatherMode W)
{
    switch (W)
    {
        case EWeatherMode::Drizzle:  return 0.34f;
        case EWeatherMode::Rain:     return 0.72f;
        case EWeatherMode::Downpour: return 1.18f;
        default:                     return 0.72f;
    }
}

void FSkyState::Snap()
{
    Hour = TargetHour;
    CurClouds = CloudModeToCover(Clouds);
    CurRain = WeatherRainAmt(Weather);
    CurRainSpeed = WeatherRainSpd(Weather);
    CurSnow = Weather == EWeatherMode::Snow ? 1.0f : 0.0f;
}

void FSkyState::SetPreset(ESkyPhase InPhase, ECloudMode InClouds, EWeatherMode InWeather, bool Immediate)
{
    AutoCycle = false;
    Phase = InPhase;
    Clouds = InClouds;
    Weather = InWeather;
    TargetHour = PhaseToHour(Phase);
    if (Immediate) Snap();
}

void FSkyState::CyclePhase(double StreetClock)
{
    AutoCycle = false;
    Phase = static_cast<ESkyPhase>((static_cast<int>(Phase) + 1) % static_cast<int>(ESkyPhase::Count));
    TargetHour = PhaseToHour(Phase);
    ChangedAt = StreetClock;
}

void FSkyState::CycleClouds(double StreetClock)
{
    Clouds = static_cast<ECloudMode>((static_cast<int>(Clouds) + 1) % static_cast<int>(ECloudMode::Count));
    ChangedAt = StreetClock;
}

void FSkyState::CycleWeather(double StreetClock)
{
    Weather = static_cast<EWeatherMode>((static_cast<int>(Weather) + 1) % static_cast<int>(EWeatherMode::Count));
    ChangedAt = StreetClock;
}

void FSkyState::CyclePreset(int Delta, double StreetClock)
{
    struct FPreset { ESkyPhase P; ECloudMode C; EWeatherMode W; };
    static constexpr FPreset Presets[] = {
        {ESkyPhase::Dusk,   ECloudMode::Partly,   EWeatherMode::Dry},
        {ESkyPhase::Day,    ECloudMode::Clear,    EWeatherMode::Dry},
        {ESkyPhase::Day,    ECloudMode::Partly,   EWeatherMode::Dry},
        {ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Dry},
        {ESkyPhase::Golden, ECloudMode::Partly,   EWeatherMode::Dry},
        {ESkyPhase::Dawn,   ECloudMode::Partly,   EWeatherMode::Dry},
        {ESkyPhase::Night,  ECloudMode::Clear,    EWeatherMode::Dry},
        {ESkyPhase::Night,  ECloudMode::Partly,   EWeatherMode::Dry},
        {ESkyPhase::Night,  ECloudMode::Overcast, EWeatherMode::Dry},
        {ESkyPhase::Day,    ECloudMode::Partly,   EWeatherMode::Drizzle},
        {ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Rain},
        {ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Downpour},
        {ESkyPhase::Night,  ECloudMode::Overcast, EWeatherMode::Rain},
        {ESkyPhase::Night,  ECloudMode::Overcast, EWeatherMode::Downpour},
        {ESkyPhase::Day,    ECloudMode::Overcast, EWeatherMode::Snow},
        {ESkyPhase::Night,  ECloudMode::Overcast, EWeatherMode::Snow},
    };
    static constexpr int N = UE_ARRAY_COUNT(Presets);
    PresetIndex = ((PresetIndex + Delta) % N + N) % N;
    const auto& Pr = Presets[PresetIndex];
    SetPreset(Pr.P, Pr.C, Pr.W, false);
    ChangedAt = StreetClock;
}

void FSkyState::ToggleCycle(double StreetClock)
{
    AutoCycle = !AutoCycle;
    if (!AutoCycle) TargetHour = Hour;
    ChangedAt = StreetClock;
}

void FSkyState::Tick(UWorld* World, double StreetClock, float Dt, double FocusY, bool Indoors)
{
    if (!Initialized || !World) return;
    const float Blend = 1.f - FMath::Exp(-FMath::Max(0.f, Dt) * 3.2f);
    if (AutoCycle)
    {
        // Full 24-hour day/night cycle in ~96 seconds so players can watch every phase smoothly.
        Hour = FMath::Fmod(Hour + Dt * 0.25f, 24.f);
        TargetHour = Hour;
    }
    else
    {
        // Shortest circular wrap across midnight.
        float Diff = TargetHour - Hour;
        if (Diff > 12.f) Diff -= 24.f;
        if (Diff < -12.f) Diff += 24.f;
        Hour = FMath::Fmod(Hour + Diff * Blend + 24.f, 24.f);
    }

    const float WantClouds = CloudModeToCover(Clouds);
    const float WantRain = WeatherRainAmt(Weather);
    const float WantRainSpd = WeatherRainSpd(Weather);
    const float WantSnow = Weather == EWeatherMode::Snow ? 1.f : 0.f;
    CurClouds = FMath::Lerp(CurClouds, WantClouds, Blend);
    CurRain = FMath::Lerp(CurRain, WantRain, Blend);
    CurRainSpeed = FMath::Lerp(CurRainSpeed, WantRainSpd, Blend);
    CurSnow = FMath::Lerp(CurSnow, WantSnow, Blend);

    PushToWorld(World, FocusY, Indoors);
}

void FSkyState::PushToWorld(UWorld* World, double FocusY, bool Indoors)
{
    FSkyKey K = EvalSky(Hour);

    // Cloud & weather atmospheric response layered cleanly over any time of day.
    const float Overcast = FMath::Clamp((CurClouds - 0.50f) / 0.40f, 0.f, 1.f);
    const float Rain = FMath::Clamp(CurRain, 0.f, 1.f);
    const float Snow = FMath::Clamp(CurSnow, 0.f, 1.f);
    const float Precip = FMath::Max(Rain, Snow);
    const float Daylight = FMath::Clamp(K.SunVis, 0.f, 1.f);

    const float CloudDark = FMath::Clamp(0.14f + 0.28f * Overcast + 0.48f * Rain + 0.18f * Snow, 0.f, 1.f);
    const float Wind = 0.35f + 0.25f * Overcast + 0.65f * Rain + 0.35f * Snow;

    // Storm/overcast desaturation & cooling for sky, fog, and directional lighting.
    auto Desat = [](const FLinearColor& C, float Amt, const FLinearColor& Tint)
    {
        float L = C.R * 0.28f + C.G * 0.61f + C.B * 0.11f;
        FLinearColor G(L * Tint.R, L * Tint.G, L * Tint.B, C.A);
        return LerpC(C, G, FMath::Clamp(Amt, 0.f, 1.f));
    };

    const float StormDesat = FMath::Clamp(Overcast * 0.38f + Rain * 0.55f + Snow * 0.42f, 0.f, 0.82f);
    const FLinearColor StormTint = Rain >= Snow
        ? FLinearColor(0.76f, 0.84f, 0.96f, 1.f)
        : FLinearColor(0.92f, 0.96f, 1.06f, 1.f);

    FLinearColor Zenith = Desat(K.Zenith, StormDesat, StormTint);
    FLinearColor Mid = Desat(K.Mid, StormDesat, StormTint);
    FLinearColor Horizon = Desat(K.Horizon, StormDesat * 0.85f, StormTint);
    FLinearColor SunGlow = K.SunGlow;
    SunGlow.A *= FMath::Clamp(1.f - 0.58f * Overcast - 0.65f * Rain - 0.55f * Snow, 0.08f, 1.f);

    FLinearColor CloudLit = Desat(K.CloudLit, StormDesat * 0.72f, StormTint);
    FLinearColor CloudShadow = Desat(K.CloudShadow, StormDesat * 0.55f, StormTint);
    if (Snow > 0.01f)
    {
        // Winter snow clouds keep a pale silver-white underside glow.
        FLinearColor SnowCloud(0.42f * (0.28f + 0.72f * Daylight), 0.47f * (0.28f + 0.72f * Daylight), 0.56f * (0.28f + 0.72f * Daylight), 1.f);
        CloudLit = LerpC(CloudLit, SnowCloud * 1.45f, Snow * 0.55f);
        CloudShadow = LerpC(CloudShadow, SnowCloud * 0.62f, Snow * 0.45f);
    }

    FLinearColor Ambient = Desat(K.Ambient, StormDesat * 0.6f, StormTint);
    if (Rain > 0.01f) Ambient = LerpC(Ambient, Ambient * FLinearColor(0.76f, 0.82f, 0.94f, 1.f), Rain);
    if (Snow > 0.01f)
    {
        // Snow bounce lifts shadows softly with cool pale fill.
        FLinearColor SnowFill(0.055f + 0.09f * Daylight, 0.068f + 0.11f * Daylight, 0.095f + 0.14f * Daylight, 1.f);
        Ambient = LerpC(Ambient, FLinearColor(FMath::Max(Ambient.R, SnowFill.R), FMath::Max(Ambient.G, SnowFill.G), FMath::Max(Ambient.B, SnowFill.B), 1.f), Snow * 0.75f);
    }

    FLinearColor FogTint = Desat(K.FogTint, StormDesat * 0.75f, StormTint);
    FLinearColor FogInscatter = Desat(K.FogInscatter, StormDesat * 0.75f, StormTint);
    if (Snow > 0.01f)
    {
        FLinearColor SnowMist(0.24f + 0.34f * Daylight, 0.28f + 0.38f * Daylight, 0.36f + 0.44f * Daylight, 1.f);
        FogTint = LerpC(FogTint, SnowMist * 0.82f, Snow * 0.52f);
        FogInscatter = LerpC(FogInscatter, SnowMist, Snow * 0.52f);
    }

    // Warm lanterns turn on at dusk/night, and glow softly during daytime storms/snowfall.
    const float LampFactor = FMath::Clamp(FMath::Max(K.Lamp, Rain * 0.48f + Snow * 0.58f), 0.f, 1.f);

    // Compute true 3D celestial orbit directions for the real 3D Sun & 3D Moon spheres.
    // On BostonChapter (compact harbour set), celestial bodies sweep across the open sky gap above the skyline.
    // On Boston1840_* (near-1:1 streamed city), they orbit at 1.15 km altitude above Beacon Hill & the harbor.
    const bool LargeCity = World && World->GetMapName().Contains(TEXT("Boston1840"));
    const float SunT = (K.Hour - 5.25f) / 14.10f; // 0 = sunrise (5:15), 0.5 = noon (12:18), 1 = sunset (19:21)
    const bool SunAbove = (SunT >= 0.0f && SunT <= 1.0f);
    const float SunArc = SunAbove ? FMath::Sin(SunT * PI) : 0.0f;
    const float SunAzimDeg = LargeCity
        ? FMath::Lerp(-32.0f, 38.0f, FMath::Clamp(SunT, -0.15f, 1.15f))
        : FMath::Lerp(-10.5f, 11.5f, FMath::Clamp(SunT, -0.15f, 1.15f));
    const float SunPitchDeg = SunAbove
        ? (LargeCity ? FMath::Lerp(7.0f, 25.0f, FMath::Pow(SunArc, 0.72f))
                     : FMath::Lerp(-2.95f, -1.65f, FMath::Pow(SunArc, 0.72f)))
        : -8.5f;
    const FVector SunDir3D = FRotator(SunPitchDeg, SunAzimDeg, 0.0f).Vector().GetSafeNormal();

    const float MoonHr = (K.Hour >= 12.0f) ? (K.Hour - 18.60f) : (K.Hour + 5.40f);
    const float MoonT = MoonHr / 11.20f; // 0 = moonrise (18:36), 0.5 = midnight (0:12), 1 = moonset (5:48)
    const bool MoonAbove = (MoonT >= 0.0f && MoonT <= 1.0f);
    const float MoonArc = MoonAbove ? FMath::Sin(MoonT * PI) : 0.0f;
    const float MoonAzimDeg = LargeCity
        ? FMath::Lerp(-26.0f, 32.0f, FMath::Clamp(MoonT, -0.15f, 1.15f))
        : FMath::Lerp(-9.5f, 10.5f, FMath::Clamp(MoonT, -0.15f, 1.15f));
    const float MoonPitchDeg = MoonAbove
        ? (LargeCity ? FMath::Lerp(8.0f, 23.0f, FMath::Pow(MoonArc, 0.72f))
                     : FMath::Lerp(-2.85f, -1.55f, FMath::Pow(MoonArc, 0.72f)))
        : -8.5f;
    const FVector MoonDir3D = FRotator(MoonPitchDeg, MoonAzimDeg, 0.0f).Vector().GetSafeNormal();

    const float EffSunVis = K.SunVis * FMath::Clamp(1.f - 0.78f * Overcast - 0.65f * Precip, 0.f, 1.f);
    const float EffMoonVis = K.MoonVis * FMath::Clamp(1.f - 0.72f * Overcast - 0.65f * Precip, 0.f, 1.f);

    // Anchor celestial dome & orbiting 3D Sun / 3D Moon around the active camera (true celestial infinity).
    FVector CamOrigin(-3240.0, FocusY, 1345.0);
    if (APlayerController* PC = World->GetFirstPlayerController())
    {
        if (AActor* VT = PC->GetViewTarget())
        {
            CamOrigin = VT->GetActorLocation();
        }
    }
    const double OrbitDist = LargeCity ? 115000.0 : 22000.0;
    if (SkyDomeActor.IsValid())
    {
        SkyDomeActor->SetActorLocation(CamOrigin, false, nullptr, ETeleportType::TeleportPhysics);
    }
    if (SunActor.IsValid())
    {
        const bool ShowSun = !Indoors && SunAbove && EffSunVis > 0.02f;
        SunActor->SetActorHiddenInGame(!ShowSun);
        if (ShowSun)
        {
            SunActor->SetActorLocation(CamOrigin + SunDir3D * OrbitDist, false, nullptr, ETeleportType::TeleportPhysics);
            const float SunScale = LargeCity ? FMath::Lerp(34.0f, 26.0f, SunArc) : FMath::Lerp(6.2f, 5.2f, SunArc);
            SunActor->SetActorScale3D(FVector(SunScale));
        }
    }
    if (MoonActor.IsValid())
    {
        const bool ShowMoon = !Indoors && MoonAbove && EffMoonVis > 0.02f;
        MoonActor->SetActorHiddenInGame(!ShowMoon);
        if (ShowMoon)
        {
            MoonActor->SetActorLocation(CamOrigin + MoonDir3D * OrbitDist, false, nullptr, ETeleportType::TeleportPhysics);
            MoonActor->SetActorScale3D(FVector(LargeCity ? 38.0f : 7.2f));
        }
    }

    // Push parameters to MPC_BostonSky.
    if (SkyMPC.IsValid())
    {
        auto SetS = [&](FName Name, float V) { UKismetMaterialLibrary::SetScalarParameterValue(World, SkyMPC.Get(), Name, V); };
        auto SetV = [&](FName Name, const FLinearColor& V) { UKismetMaterialLibrary::SetVectorParameterValue(World, SkyMPC.Get(), Name, V); };

        SetS(TEXT("TimeOfDay"), Hour);
        SetS(TEXT("CloudCover"), CurClouds);
        SetS(TEXT("CloudDarkness"), CloudDark);
        SetS(TEXT("RainAmount"), Rain);
        SetS(TEXT("RainSpeed"), CurRainSpeed);
        SetS(TEXT("SnowAmount"), Snow);
        SetS(TEXT("WindStrength"), Wind);
        SetS(TEXT("LampFactor"), LampFactor);
        SetS(TEXT("StarVisibility"), K.Stars * FMath::Clamp(1.f - 0.82f * Overcast - 0.75f * Precip, 0.f, 1.f));
        SetS(TEXT("SunVisibility"), EffSunVis);
        SetS(TEXT("MoonVisibility"), EffMoonVis);
        SetS(TEXT("WeatherOriginY"), static_cast<float>(FocusY));
        SetS(TEXT("Indoors"), Indoors ? 1.f : 0.f);
        SetS(TEXT("CameraYaw"), CameraYawRad);

        SetV(TEXT("ZenithColor"), Zenith);
        SetV(TEXT("MidSkyColor"), Mid);
        SetV(TEXT("HorizonColor"), Horizon);
        SetV(TEXT("SunGlowColor"), SunGlow);
        SetV(TEXT("SunDir"), FLinearColor(SunDir3D.X, SunDir3D.Y, SunDir3D.Z, 0.f));
        SetV(TEXT("MoonDir"), FLinearColor(MoonDir3D.X, MoonDir3D.Y, MoonDir3D.Z, 0.f));
        SetV(TEXT("CloudLitColor"), CloudLit);
        SetV(TEXT("CloudShadowColor"), CloudShadow);
        SetV(TEXT("AmbientTint"), Ambient);
        SetV(TEXT("FogTint"), FogTint);
    }

    // Gently boost short harbour chop during rain without overriding the player's R rough-swell toggle.
    if (TideMPC.IsValid())
    {
        UKismetMaterialLibrary::SetScalarParameterValue(World, TideMPC.Get(), TEXT("Swell height"), 0.58f + 0.24f * Rain);
    }

    // Derive dynamic shadow-casting directional light angles directly from the moving 3D Sun / 3D Moon arc!
    const float SunLightWeight = FMath::Clamp(K.SunVis / FMath::Max(0.001f, K.SunVis + K.MoonVis), 0.f, 1.f);
    const float SunShadowPitch = FMath::Lerp(-18.0f, -48.0f, SunArc);
    const float SunShadowYaw = FMath::Lerp(18.0f, 66.0f, FMath::Clamp(SunT, 0.f, 1.f));
    const float MoonShadowPitch = FMath::Lerp(-28.0f, -42.0f, MoonArc);
    const float MoonShadowYaw = FMath::Lerp(28.0f, 60.0f, FMath::Clamp(MoonT, 0.f, 1.f));
    const float DynBuildPitch = FMath::Lerp(MoonShadowPitch, SunShadowPitch, SunLightWeight);
    const float DynBuildYaw = FMath::Lerp(MoonShadowYaw, SunShadowYaw, SunLightWeight);
    const float DynPierPitch = DynBuildPitch - 8.0f;
    const float DynPierYaw = DynBuildYaw - 12.0f;

    // Update the two shadow-casting directional lights (buildings channel 1 & pier/characters channel 0).
    const float DirAtten = FMath::Clamp(1.f - 0.34f * Overcast - 0.42f * Rain - 0.30f * Snow, 0.26f, 1.f);
    if (BuildingLight.IsValid())
    {
        BuildingLight->SetActorRotation(FRotator(DynBuildPitch, DynBuildYaw, 0.f));
        if (auto* LC = BuildingLight->GetLightComponent())
        {
            LC->SetLightColor(Desat(K.BuildingCol, StormDesat * 0.55f, StormTint));
            LC->SetIntensity(K.BuildingInt * DirAtten);
        }
    }
    if (PierLight.IsValid())
    {
        PierLight->SetActorRotation(FRotator(DynPierPitch, DynPierYaw, 0.f));
        if (auto* LC = PierLight->GetLightComponent())
        {
            LC->SetLightColor(Desat(K.PierCol, StormDesat * 0.55f, StormTint));
            LC->SetIntensity(K.PierInt * DirAtten);
        }
    }

    // Align the atmospheric rim directional light directly with the active 3D Sun / 3D Moon sphere
    // so SkyAtmosphere, VolumetricClouds, and harbor water reflections follow the visible 3D orb!
    if (CelestialRimLight.IsValid())
    {
        const bool UseSunRim = (K.SunVis >= K.MoonVis && SunAbove);
        const FVector ActiveDir = UseSunRim ? SunDir3D : MoonDir3D;
        // Aim light rays from the 3D celestial orb downward across the harbor & skyline.
        const FVector RayDir = FVector(-ActiveDir.X, -ActiveDir.Y, -FMath::Max(0.18f, FMath::Abs(ActiveDir.Z) + 0.16f)).GetSafeNormal();
        CelestialRimLight->SetActorRotation(RayDir.Rotation());
        if (auto* RC = CelestialRimLight->GetLightComponent())
        {
            const FLinearColor RimCol = UseSunRim
                ? Desat(LerpC(K.BuildingCol, FLinearColor(1.0f, 0.88f, 0.68f, 1.f), 0.35f), StormDesat * 0.5f, StormTint)
                : Desat(FLinearColor(0.62f, 0.78f, 1.0f, 1.f), StormDesat * 0.5f, StormTint);
            const float RimInt = UseSunRim
                ? (1.15f * FMath::Clamp(K.SunVis, 0.15f, 1.f) * DirAtten)
                : (0.68f * FMath::Clamp(K.MoonVis, 0.15f, 1.f) * DirAtten);
            RC->SetLightColor(RimCol);
            RC->SetIntensity(RimInt);
        }
    }

    // Modulate real-time SkyLight bounce gently with daylight & weather.
    if (SkyLightActor.IsValid())
    {
        if (auto* SLC = SkyLightActor->GetLightComponent())
        {
            const FLinearColor SkyTint = LerpC(FLinearColor(0.38f, 0.54f, 0.88f, 1.f), FLinearColor(0.76f, 0.86f, 1.0f, 1.f), Daylight);
            SLC->SetLightColor(Desat(SkyTint, StormDesat * 0.55f, StormTint));
            SLC->SetIntensity(FMath::Lerp(0.34f, 0.72f, Daylight) * FMath::Clamp(1.f - 0.25f * Rain, 0.55f, 1.f));
        }
    }

    // Update exponential height fog to blend distant 3D buildings without washing out the sky plane.
    if (FogActor.IsValid())
    {
        if (auto* FC = FogActor->GetComponent())
        {
            FC->SetFogInscatteringColor(FogInscatter);
            const float CityFogScale = LargeCity ? 0.30f : 1.0f;
            FC->SetFogDensity((K.FogDensity * FMath::Lerp(1.0f, 0.62f, Daylight) + 0.008f * Overcast + 0.015f * Rain + 0.018f * Snow) * CityFogScale);
            FC->SetStartDistance(LargeCity ? 12000.f : FMath::Max(2200.f, BaseFogStart - 1600.f * Rain - 1800.f * Snow));
            FC->SetFogMaxOpacity(FMath::Clamp((LargeCity ? 0.16f : 0.22f) + 0.26f * (1.f - Daylight) + 0.28f * Precip, 0.16f, 0.84f));
            FC->SetFogCutoffDistance(LargeCity ? 95000.f : 13400.f);
        }
    }

    // Modulate outdoor street & wharf lamps smoothly with LampFactor.
    for (const FLampEntry& Entry : OutdoorLamps)
    {
        if (Entry.Actor.IsValid())
        {
            if (auto* LC = Entry.Actor->GetLightComponent())
            {
                LC->SetIntensity(Entry.BaseIntensity * LampFactor);
            }
        }
    }

    // Keep the 3D GPU weather volume centered on the camera/player and hidden indoors.
    if (WeatherActor.IsValid())
    {
        const bool ShowWeather = !Indoors && Precip > 0.005f;
        WeatherActor->SetActorHiddenInGame(!ShowWeather);
        if (ShowWeather)
        {
            WeatherActor->SetActorLocation(FVector(0.0, FocusY, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
        }
    }
}

void FSkyState::SetWeatherOrigin(const FVector& Loc)
{
    if (WeatherActor.IsValid() && !WeatherActor->IsHidden())
    {
        WeatherActor->SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
    }
}
}
