#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameSettings.generated.h"

USTRUCT()
struct FCartyxVideoSettings
{
    GENERATED_BODY()
    // 0 = Fullscreen, 1 = Borderless Windowed, 2 = Windowed
    UPROPERTY() int32 WindowMode = 0;
    // 0x0 uses the display's native resolution
    UPROPERTY() int32 ResolutionX = 0;
    UPROPERTY() int32 ResolutionY = 0;
    UPROPERTY() bool RayTracing = true;
    UPROPERTY() int32 RenderScale = 100;
    UPROPERTY() bool VSync = true;
    // 0 = Unlimited, otherwise 30 / 60 / 90 / 120
    UPROPERTY() int32 FrameRateLimit = 0;
    UPROPERTY() bool ShowFPS = false;
};

USTRUCT()
struct FCartyxGraphicsSettings
{
    GENERATED_BODY()
    // 0 = Low, 1 = Medium, 2 = High, 3 = Epic, 4 = Performance (Boston), 5 = Custom
    UPROPERTY() int32 QualityPreset = 4;
    UPROPERTY() int32 ViewDistance = 2;
    UPROPERTY() int32 Shadows = 2;
    UPROPERTY() int32 GlobalIllumination = 2;
    UPROPERTY() int32 Reflections = 2;
    UPROPERTY() int32 AntiAliasing = 2;
    UPROPERTY() int32 Textures = 3;
    UPROPERTY() int32 Effects = 2;
    UPROPERTY() int32 PostProcessing = 2;
};

USTRUCT()
struct FCartyxAudioSettings
{
    GENERATED_BODY()
    UPROPERTY() int32 MasterVolume = 85;
    UPROPERTY() int32 MusicVolume = 75;
    UPROPERTY() int32 SfxVolume = 85;
    UPROPERTY() int32 AmbienceVolume = 80;
    UPROPERTY() int32 VoiceVolume = 90;
    UPROPERTY() bool Muted = false;
    UPROPERTY() bool Subtitles = true;
};

USTRUCT()
struct FCartyxControllerSettings
{
    GENERATED_BODY()
    UPROPERTY() bool Enabled = true;
    UPROPERTY() int32 DeadzonePercent = 24;
    UPROPERTY() int32 SensitivityPercent = 100;
    UPROPERTY() bool InvertX = false;
    UPROPERTY() bool InvertY = false;
    UPROPERTY() bool Vibration = true;
    UPROPERTY() bool AutoCamera = true;
    // Auto, Xbox, PlayStation, Nintendo
    UPROPERTY() FString PromptStyle = TEXT("Auto");
    UPROPERTY() TMap<FString, FString> Bindings;
};

USTRUCT()
struct FCartyxSettingsData
{
    GENERATED_BODY()
    UPROPERTY() int32 Version = 1;
    UPROPERTY() FCartyxVideoSettings Video;
    UPROPERTY() FCartyxGraphicsSettings Graphics;
    UPROPERTY() FCartyxAudioSettings Audio;
    UPROPERTY() TMap<FString, FString> KeyBindings;
    UPROPERTY() FCartyxControllerSettings Controller;
};

namespace Crew
{
enum class EGameAction : uint8
{
    MoveNorth = 0,
    MoveSouth,
    MoveWest,
    MoveEast,
    Sprint,
    Interact,
    Map,
    LeaveRoom,
    QuickSave,
    CycleOutfit,
    PauseMenu,
    SkyTime,
    SkyClouds,
    SkyWeather,
    SkyCycle,
    ToggleWaves,
    Count
};

enum class EPadAction : uint8
{
    Interact = 0,
    Back,
    Map,
    CycleOutfit,
    Sprint,
    ToggleWaves,
    PauseMenu,
    QuickSave,
    WeatherMod,
    Count
};

struct FResolutionOption
{
    int32 Width;
    int32 Height;
    const TCHAR* Label;
};

struct FGameSettings
{
    FCartyxSettingsData Data;
    bool Loaded = false;

    static FString SettingsPath();
    static const TArray<FResolutionOption>& Resolutions();
    static const TCHAR* ActionId(EGameAction Action);
    static const TCHAR* ActionLabel(EGameAction Action);
    static FKey DefaultKey(EGameAction Action);
    static FKey AltKey(EGameAction Action);

    static const TCHAR* PadActionId(EPadAction Action);
    static const TCHAR* PadActionLabel(EPadAction Action);
    static FKey DefaultPadKey(EPadAction Action);

    static FString FriendlyKeyName(FKey Key);
    static FString FriendlyPadName(FKey Key, const FString& PromptStyle);
    static const TCHAR* QualityPresetName(int32 Preset);
    static const TCHAR* QualityLevelName(int32 Level);
    static const TCHAR* WindowModeName(int32 Mode);

    void ResetDefaults();
    void ResetKeyboardDefaults();
    void ResetControllerDefaults();
    void ResetVideoDefaults();
    void ResetGraphicsDefaults();
    void ResetAudioDefaults();

    bool Load();
    bool Save() const;
    void EnsureBindings();

    FKey GetKey(EGameAction Action) const;
    bool MatchesKey(EGameAction Action, FKey Key) const;
    bool IsActionHeld(EGameAction Action, const TSet<FKey>& Held) const;
    void SetKey(EGameAction Action, FKey Key);

    FKey GetPadKey(EPadAction Action) const;
    bool MatchesPad(EPadAction Action, FKey Key) const;
    void SetPadKey(EPadAction Action, FKey Key);

    void SetQualityPreset(int32 Preset);
    void MarkCustomGraphics();
    int32 ResolutionIndex() const;
    void SetResolutionIndex(int32 Index);

    float EffectiveAudioScale(int32 ChannelVolume) const;
    void Apply(UWorld* World, bool bApplyDisplayMode = false) const;
};
}
