#include "GameSettings.h"
#include "PartnerSheet.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Crew
{
FString FGameSettings::SettingsPath()
{
    const bool TestMode = FParse::Param(FCommandLine::Get(), TEXT("PartnerTest")) ||
                          FParse::Param(FCommandLine::Get(), TEXT("TitleTest"));
    return FPaths::ProjectSavedDir() / TEXT("Config") /
           (TestMode ? TEXT("CartyxSettingsTest.json") : TEXT("CartyxSettings.json"));
}

const TArray<FResolutionOption>& FGameSettings::Resolutions()
{
    static const TArray<FResolutionOption> Options = {
        {0, 0, TEXT("Native Display")},
        {1280, 720, TEXT("1280 x 720 (HD)")},
        {1600, 900, TEXT("1600 x 900")},
        {1920, 1080, TEXT("1920 x 1080 (Full HD)")},
        {2560, 1440, TEXT("2560 x 1440 (QHD)")},
        {2560, 1600, TEXT("2560 x 1600 (16:10)")},
        {3456, 2168, TEXT("3456 x 2168 (Retina)")},
        {3840, 2160, TEXT("3840 x 2160 (4K UHD)")}
    };
    return Options;
}

const TCHAR* FGameSettings::ActionId(EGameAction Action)
{
    switch (Action)
    {
        case EGameAction::MoveNorth:   return TEXT("MoveNorth");
        case EGameAction::MoveSouth:   return TEXT("MoveSouth");
        case EGameAction::MoveWest:    return TEXT("MoveWest");
        case EGameAction::MoveEast:    return TEXT("MoveEast");
        case EGameAction::Sprint:      return TEXT("Sprint");
        case EGameAction::Interact:    return TEXT("Interact");
        case EGameAction::Map:         return TEXT("Map");
        case EGameAction::LeaveRoom:   return TEXT("LeaveRoom");
        case EGameAction::QuickSave:   return TEXT("QuickSave");
        case EGameAction::CycleOutfit: return TEXT("CycleOutfit");
        case EGameAction::PauseMenu:   return TEXT("PauseMenu");
        case EGameAction::SkyTime:     return TEXT("SkyTime");
        case EGameAction::SkyClouds:   return TEXT("SkyClouds");
        case EGameAction::SkyWeather:  return TEXT("SkyWeather");
        case EGameAction::SkyCycle:    return TEXT("SkyCycle");
        case EGameAction::ToggleWaves: return TEXT("ToggleWaves");
        default:                       return TEXT("");
    }
}

const TCHAR* FGameSettings::ActionLabel(EGameAction Action)
{
    switch (Action)
    {
        case EGameAction::MoveNorth:   return TEXT("Move North / Inland");
        case EGameAction::MoveSouth:   return TEXT("Move South / Toward Camera");
        case EGameAction::MoveWest:    return TEXT("Move Left");
        case EGameAction::MoveEast:    return TEXT("Move Right");
        case EGameAction::Sprint:      return TEXT("Run / Sprint");
        case EGameAction::Interact:    return TEXT("Interact / Advance");
        case EGameAction::Map:         return TEXT("Route Map");
        case EGameAction::LeaveRoom:   return TEXT("Leave Interior");
        case EGameAction::QuickSave:   return TEXT("Quick Save");
        case EGameAction::CycleOutfit: return TEXT("Cycle Outfit");
        case EGameAction::PauseMenu:   return TEXT("Pause / Back");
        case EGameAction::SkyTime:     return TEXT("Cycle Time of Day");
        case EGameAction::SkyClouds:   return TEXT("Cycle Cloud Cover");
        case EGameAction::SkyWeather:  return TEXT("Cycle Weather");
        case EGameAction::SkyCycle:    return TEXT("Toggle Day/Night Cycle");
        case EGameAction::ToggleWaves: return TEXT("Toggle Calm / Rough Sea");
        default:                       return TEXT("");
    }
}

FKey FGameSettings::DefaultKey(EGameAction Action)
{
    switch (Action)
    {
        case EGameAction::MoveNorth:   return EKeys::W;
        case EGameAction::MoveSouth:   return EKeys::S;
        case EGameAction::MoveWest:    return EKeys::A;
        case EGameAction::MoveEast:    return EKeys::D;
        case EGameAction::Sprint:      return EKeys::LeftShift;
        case EGameAction::Interact:    return EKeys::E;
        case EGameAction::Map:         return EKeys::M;
        case EGameAction::LeaveRoom:   return EKeys::X;
        case EGameAction::QuickSave:   return EKeys::F5;
        case EGameAction::CycleOutfit: return EKeys::V;
        case EGameAction::PauseMenu:   return EKeys::Escape;
        case EGameAction::SkyTime:     return EKeys::T;
        case EGameAction::SkyClouds:   return EKeys::C;
        case EGameAction::SkyWeather:  return EKeys::F;
        case EGameAction::SkyCycle:    return EKeys::U;
        case EGameAction::ToggleWaves: return EKeys::R;
        default:                       return EKeys::Invalid;
    }
}

FKey FGameSettings::AltKey(EGameAction Action)
{
    switch (Action)
    {
        case EGameAction::MoveNorth: return EKeys::Up;
        case EGameAction::MoveSouth: return EKeys::Down;
        case EGameAction::MoveWest:  return EKeys::Left;
        case EGameAction::MoveEast:  return EKeys::Right;
        case EGameAction::Sprint:    return EKeys::RightShift;
        case EGameAction::Interact:  return EKeys::SpaceBar;
        default:                     return EKeys::Invalid;
    }
}

const TCHAR* FGameSettings::PadActionId(EPadAction Action)
{
    switch (Action)
    {
        case EPadAction::Interact:    return TEXT("Interact");
        case EPadAction::Back:        return TEXT("Back");
        case EPadAction::Map:         return TEXT("Map");
        case EPadAction::CycleOutfit: return TEXT("CycleOutfit");
        case EPadAction::Sprint:      return TEXT("Sprint");
        case EPadAction::ToggleWaves: return TEXT("ToggleWaves");
        case EPadAction::PauseMenu:   return TEXT("PauseMenu");
        case EPadAction::QuickSave:   return TEXT("QuickSave");
        case EPadAction::WeatherMod:  return TEXT("WeatherMod");
        default:                      return TEXT("");
    }
}

const TCHAR* FGameSettings::PadActionLabel(EPadAction Action)
{
    switch (Action)
    {
        case EPadAction::Interact:    return TEXT("Interact / Confirm");
        case EPadAction::Back:        return TEXT("Cancel / Leave Room");
        case EPadAction::Map:         return TEXT("Route Map");
        case EPadAction::CycleOutfit: return TEXT("Cycle Outfit");
        case EPadAction::Sprint:      return TEXT("Run / Sprint");
        case EPadAction::ToggleWaves: return TEXT("Toggle Calm / Rough Sea");
        case EPadAction::PauseMenu:   return TEXT("Pause Menu");
        case EPadAction::QuickSave:   return TEXT("Quick Save");
        case EPadAction::WeatherMod:  return TEXT("Sky & Weather Modifier");
        default:                      return TEXT("");
    }
}

FKey FGameSettings::DefaultPadKey(EPadAction Action)
{
    switch (Action)
    {
        case EPadAction::Interact:    return EKeys::Gamepad_FaceButton_Bottom;
        case EPadAction::Back:        return EKeys::Gamepad_FaceButton_Right;
        case EPadAction::Map:         return EKeys::Gamepad_FaceButton_Left;
        case EPadAction::CycleOutfit: return EKeys::Gamepad_FaceButton_Top;
        case EPadAction::Sprint:      return EKeys::Gamepad_RightTrigger;
        case EPadAction::ToggleWaves: return EKeys::Gamepad_LeftShoulder;
        case EPadAction::PauseMenu:   return EKeys::Gamepad_Special_Right;
        case EPadAction::QuickSave:   return EKeys::Gamepad_Special_Left;
        case EPadAction::WeatherMod:  return EKeys::Gamepad_LeftTrigger;
        default:                      return EKeys::Invalid;
    }
}

FString FGameSettings::FriendlyKeyName(FKey Key)
{
    if (!Key.IsValid()) return TEXT("Unbound");
    if (Key == EKeys::LeftShift) return TEXT("Left Shift");
    if (Key == EKeys::RightShift) return TEXT("Right Shift");
    if (Key == EKeys::SpaceBar) return TEXT("Space");
    if (Key == EKeys::Enter) return TEXT("Enter");
    if (Key == EKeys::Escape) return TEXT("Esc");
    if (Key == EKeys::BackSpace) return TEXT("Backspace");
    if (Key == EKeys::Tab) return TEXT("Tab");
    return Key.GetDisplayName().ToString();
}

FString FGameSettings::FriendlyPadName(FKey Key, const FString& PromptStyle)
{
    const bool PS = PromptStyle == TEXT("PlayStation");
    const bool Nin = PromptStyle == TEXT("Nintendo");
    if (Key == EKeys::Gamepad_FaceButton_Bottom) return PS ? TEXT("Cross") : Nin ? TEXT("B") : TEXT("A");
    if (Key == EKeys::Gamepad_FaceButton_Right)  return PS ? TEXT("Circle") : Nin ? TEXT("A") : TEXT("B");
    if (Key == EKeys::Gamepad_FaceButton_Left)   return PS ? TEXT("Square") : Nin ? TEXT("Y") : TEXT("X");
    if (Key == EKeys::Gamepad_FaceButton_Top)    return PS ? TEXT("Triangle") : Nin ? TEXT("X") : TEXT("Y");
    if (Key == EKeys::Gamepad_LeftShoulder)      return PS ? TEXT("L1") : Nin ? TEXT("L") : TEXT("LB");
    if (Key == EKeys::Gamepad_RightShoulder)     return PS ? TEXT("R1") : Nin ? TEXT("R") : TEXT("RB");
    if (Key == EKeys::Gamepad_LeftTrigger)       return PS ? TEXT("L2") : Nin ? TEXT("ZL") : TEXT("LT");
    if (Key == EKeys::Gamepad_RightTrigger)      return PS ? TEXT("R2") : Nin ? TEXT("ZR") : TEXT("RT");
    if (Key == EKeys::Gamepad_Special_Right)     return PS ? TEXT("Options") : Nin ? TEXT("+") : TEXT("Menu");
    if (Key == EKeys::Gamepad_Special_Left)      return PS ? TEXT("Share") : Nin ? TEXT("-") : TEXT("View");
    if (Key == EKeys::Gamepad_LeftThumbstick)    return TEXT("L3");
    if (Key == EKeys::Gamepad_RightThumbstick)   return TEXT("R3");
    return Key.GetDisplayName().ToString();
}

const TCHAR* FGameSettings::QualityPresetName(int32 Preset)
{
    switch (Preset)
    {
        case 0: return TEXT("Low");
        case 1: return TEXT("Medium");
        case 2: return TEXT("High");
        case 3: return TEXT("Epic");
        case 4: return TEXT("Performance");
        default: return TEXT("Custom");
    }
}

const TCHAR* FGameSettings::QualityLevelName(int32 Level)
{
    switch (FMath::Clamp(Level, 0, 3))
    {
        case 0: return TEXT("Low");
        case 1: return TEXT("Medium");
        case 2: return TEXT("High");
        default: return TEXT("Epic");
    }
}

const TCHAR* FGameSettings::WindowModeName(int32 Mode)
{
    switch (FMath::Clamp(Mode, 0, 2))
    {
        case 0: return TEXT("Fullscreen");
        case 1: return TEXT("Borderless");
        default: return TEXT("Windowed");
    }
}

void FGameSettings::EnsureBindings()
{
    for (int32 I = 0; I < int32(EGameAction::Count); ++I)
    {
        const EGameAction Act = static_cast<EGameAction>(I);
        const FString Id = ActionId(Act);
        if (!Data.KeyBindings.Contains(Id) || !FKey(*Data.KeyBindings[Id]).IsValid())
            Data.KeyBindings.Add(Id, DefaultKey(Act).GetFName().ToString());
    }
    for (int32 I = 0; I < int32(EPadAction::Count); ++I)
    {
        const EPadAction Act = static_cast<EPadAction>(I);
        const FString Id = PadActionId(Act);
        if (!Data.Controller.Bindings.Contains(Id) || !FKey(*Data.Controller.Bindings[Id]).IsValid())
            Data.Controller.Bindings.Add(Id, DefaultPadKey(Act).GetFName().ToString());
    }
    Data.Video.WindowMode = FMath::Clamp(Data.Video.WindowMode, 0, 2);
    Data.Video.RenderScale = FMath::Clamp(Data.Video.RenderScale, 50, 100);
    Data.Graphics.QualityPreset = FMath::Clamp(Data.Graphics.QualityPreset, 0, 5);
    Data.Graphics.ViewDistance = FMath::Clamp(Data.Graphics.ViewDistance, 0, 3);
    Data.Graphics.Shadows = FMath::Clamp(Data.Graphics.Shadows, 0, 3);
    Data.Graphics.GlobalIllumination = FMath::Clamp(Data.Graphics.GlobalIllumination, 0, 3);
    Data.Graphics.Reflections = FMath::Clamp(Data.Graphics.Reflections, 0, 3);
    Data.Graphics.AntiAliasing = FMath::Clamp(Data.Graphics.AntiAliasing, 0, 3);
    Data.Graphics.Textures = FMath::Clamp(Data.Graphics.Textures, 0, 3);
    Data.Graphics.Effects = FMath::Clamp(Data.Graphics.Effects, 0, 3);
    Data.Graphics.PostProcessing = FMath::Clamp(Data.Graphics.PostProcessing, 0, 3);
    Data.Audio.MasterVolume = FMath::Clamp(Data.Audio.MasterVolume, 0, 100);
    Data.Audio.MusicVolume = FMath::Clamp(Data.Audio.MusicVolume, 0, 100);
    Data.Audio.SfxVolume = FMath::Clamp(Data.Audio.SfxVolume, 0, 100);
    Data.Audio.AmbienceVolume = FMath::Clamp(Data.Audio.AmbienceVolume, 0, 100);
    Data.Audio.VoiceVolume = FMath::Clamp(Data.Audio.VoiceVolume, 0, 100);
    Data.Controller.DeadzonePercent = FMath::Clamp(Data.Controller.DeadzonePercent, 10, 45);
    Data.Controller.SensitivityPercent = FMath::Clamp(Data.Controller.SensitivityPercent, 50, 200);
}

void FGameSettings::ResetVideoDefaults()
{
    Data.Video = FCartyxVideoSettings();
    if (FParse::Param(FCommandLine::Get(), TEXT("noraytracing"))) Data.Video.RayTracing = false;
}

void FGameSettings::ResetGraphicsDefaults()
{
    Data.Graphics = FCartyxGraphicsSettings();
}

void FGameSettings::ResetAudioDefaults()
{
    Data.Audio = FCartyxAudioSettings();
}

void FGameSettings::ResetKeyboardDefaults()
{
    Data.KeyBindings.Reset();
    EnsureBindings();
}

void FGameSettings::ResetControllerDefaults()
{
    Data.Controller = FCartyxControllerSettings();
    EnsureBindings();
}

void FGameSettings::ResetDefaults()
{
    Data = FCartyxSettingsData();
    if (FParse::Param(FCommandLine::Get(), TEXT("noraytracing"))) Data.Video.RayTracing = false;
    EnsureBindings();
}

bool FGameSettings::Load()
{
    ResetDefaults();
    FCartyxSettingsData Disk;
    if (Read(SettingsPath(), Disk))
    {
        Data = Disk;
        EnsureBindings();
        Loaded = true;
        return true;
    }
    Loaded = false;
    return false;
}

bool FGameSettings::Save() const
{
    FString Out;
    if (!FJsonObjectConverter::UStructToJsonObjectString(Data, Out)) return false;
    const FString Path = SettingsPath(), Temp = Path + TEXT(".tmp");
    auto& Files = IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(Path), true);
    if (!FFileHelper::SaveStringToFile(Out, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
    return Files.Move(*Path, *Temp, true);
}

FKey FGameSettings::GetKey(EGameAction Action) const
{
    if (const FString* Found = Data.KeyBindings.Find(ActionId(Action)))
    {
        FKey K(**Found);
        if (K.IsValid()) return K;
    }
    return DefaultKey(Action);
}

bool FGameSettings::MatchesKey(EGameAction Action, FKey Key) const
{
    if (!Key.IsValid()) return false;
    if (Key == GetKey(Action)) return true;
    const FKey Alt = AltKey(Action);
    if (Alt.IsValid() && Key == Alt) return true;
    if (Action == EGameAction::Interact && Key == EKeys::Enter) return true;
    return false;
}

bool FGameSettings::IsActionHeld(EGameAction Action, const TSet<FKey>& Held) const
{
    if (Held.Contains(GetKey(Action))) return true;
    const FKey Alt = AltKey(Action);
    return Alt.IsValid() && Held.Contains(Alt);
}

void FGameSettings::SetKey(EGameAction Action, FKey Key)
{
    if (!Key.IsValid() || Key.IsGamepadKey() || Key.IsMouseButton()) return;
    const FString Id = ActionId(Action);
    const FString KeyName = Key.GetFName().ToString();
    // Swap if another action already uses this key so nothing gets silently orphaned.
    const FString OldKey = GetKey(Action).GetFName().ToString();
    for (auto& Pair : Data.KeyBindings)
    {
        if (Pair.Key != Id && Pair.Value == KeyName) Pair.Value = OldKey;
    }
    Data.KeyBindings.Add(Id, KeyName);
}

FKey FGameSettings::GetPadKey(EPadAction Action) const
{
    if (const FString* Found = Data.Controller.Bindings.Find(PadActionId(Action)))
    {
        FKey K(**Found);
        if (K.IsValid()) return K;
    }
    return DefaultPadKey(Action);
}

bool FGameSettings::MatchesPad(EPadAction Action, FKey Key) const
{
    if (!Data.Controller.Enabled || !Key.IsValid()) return false;
    if (Key == GetPadKey(Action)) return true;
    // Allow right shoulder as secondary sprint when using default right trigger.
    if (Action == EPadAction::Sprint && GetPadKey(Action) == EKeys::Gamepad_RightTrigger && Key == EKeys::Gamepad_RightShoulder)
        return true;
    return false;
}

void FGameSettings::SetPadKey(EPadAction Action, FKey Key)
{
    if (!Key.IsValid() || !Key.IsGamepadKey()) return;
    const FString Id = PadActionId(Action);
    const FString KeyName = Key.GetFName().ToString();
    const FString OldKey = GetPadKey(Action).GetFName().ToString();
    for (auto& Pair : Data.Controller.Bindings)
    {
        if (Pair.Key != Id && Pair.Value == KeyName) Pair.Value = OldKey;
    }
    Data.Controller.Bindings.Add(Id, KeyName);
}

void FGameSettings::SetQualityPreset(int32 Preset)
{
    Data.Graphics.QualityPreset = FMath::Clamp(Preset, 0, 4);
    auto SetAll = [&](int32 L, int32 Tex)
    {
        Data.Graphics.ViewDistance = L;
        Data.Graphics.Shadows = L;
        Data.Graphics.GlobalIllumination = L;
        Data.Graphics.Reflections = L;
        Data.Graphics.AntiAliasing = L;
        Data.Graphics.Textures = Tex;
        Data.Graphics.Effects = L;
        Data.Graphics.PostProcessing = L;
    };
    switch (Data.Graphics.QualityPreset)
    {
        case 0: SetAll(0, 1); break;
        case 1: SetAll(1, 2); break;
        case 2: SetAll(2, 3); break;
        case 3: SetAll(3, 3); break;
        case 4: // Performance (Boston baseline)
            Data.Graphics.ViewDistance = 2;
            Data.Graphics.Shadows = 2;
            Data.Graphics.GlobalIllumination = 2;
            Data.Graphics.Reflections = 2;
            Data.Graphics.AntiAliasing = 2;
            Data.Graphics.Textures = 3;
            Data.Graphics.Effects = 2;
            Data.Graphics.PostProcessing = 2;
            break;
    }
}

void FGameSettings::MarkCustomGraphics()
{
    Data.Graphics.QualityPreset = 5;
}

int32 FGameSettings::ResolutionIndex() const
{
    const auto& List = Resolutions();
    for (int32 I = 0; I < List.Num(); ++I)
        if (List[I].Width == Data.Video.ResolutionX && List[I].Height == Data.Video.ResolutionY) return I;
    return 0;
}

void FGameSettings::SetResolutionIndex(int32 Index)
{
    const auto& List = Resolutions();
    if (!List.IsValidIndex(Index)) return;
    Data.Video.ResolutionX = List[Index].Width;
    Data.Video.ResolutionY = List[Index].Height;
}

float FGameSettings::EffectiveAudioScale(int32 ChannelVolume) const
{
    if (Data.Audio.Muted) return 0.f;
    return FMath::Clamp(Data.Audio.MasterVolume / 100.f, 0.f, 1.f) *
           FMath::Clamp(ChannelVolume / 100.f, 0.f, 1.f);
}

void FGameSettings::Apply(UWorld* World, bool bApplyDisplayMode) const
{
    const bool Offscreen = FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) ||
                           FParse::Param(FCommandLine::Get(), TEXT("PartnerTest"));

    auto SetCVarInt = [](const TCHAR* Name, int32 Value)
    {
        if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
            Var->Set(Value, ECVF_SetByGameSetting);
    };
    auto SetCVarFloat = [](const TCHAR* Name, float Value)
    {
        if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
            Var->Set(Value, ECVF_SetByGameSetting);
    };

    // Ray Tracing & Render Scale
    const bool AllowRT = Data.Video.RayTracing && !FParse::Param(FCommandLine::Get(), TEXT("noraytracing"));
    SetCVarInt(TEXT("r.Lumen.HardwareRayTracing"), AllowRT ? 1 : 0);
    SetCVarFloat(TEXT("r.ScreenPercentage"), float(FMath::Clamp(Data.Video.RenderScale, 50, 100)));

    // Graphics Quality via UGameUserSettings
    if (UGameUserSettings* UGS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
    {
        UGS->SetViewDistanceQuality(Data.Graphics.ViewDistance);
        UGS->SetShadowQuality(Data.Graphics.Shadows);
        UGS->SetGlobalIlluminationQuality(Data.Graphics.GlobalIllumination);
        UGS->SetReflectionQuality(Data.Graphics.Reflections);
        UGS->SetAntiAliasingQuality(Data.Graphics.AntiAliasing);
        UGS->SetTextureQuality(Data.Graphics.Textures);
        UGS->SetVisualEffectQuality(Data.Graphics.Effects);
        UGS->SetPostProcessingQuality(Data.Graphics.PostProcessing);
        UGS->SetVSyncEnabled(Data.Video.VSync);
        UGS->SetFrameRateLimit(float(Data.Video.FrameRateLimit));

        if (!Offscreen && bApplyDisplayMode)
        {
            const EWindowMode::Type Mode = Data.Video.WindowMode == 0 ? EWindowMode::Fullscreen :
                                           Data.Video.WindowMode == 1 ? EWindowMode::WindowedFullscreen :
                                           EWindowMode::Windowed;
            UGS->SetFullscreenMode(Mode);
            if (Data.Video.ResolutionX > 0 && Data.Video.ResolutionY > 0)
            {
                UGS->SetScreenResolution(FIntPoint(Data.Video.ResolutionX, Data.Video.ResolutionY));
            }
            else
            {
                const FIntPoint Desktop = UGS->GetDesktopResolution();
                if (Desktop.X > 0 && Desktop.Y > 0) UGS->SetScreenResolution(Desktop);
            }
            UGS->ApplyResolutionSettings(false);
        }
        UGS->ApplyNonResolutionSettings();
    }

    // Apply Boston Performance Lumen tuning when Performance preset is active.
    if (Data.Graphics.QualityPreset == 4)
    {
        SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), 32);
        SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.DownsampleFactor"), 2);
        SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.BentNormal"), 0);
        SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeResolution"), 16);
        SetCVarInt(TEXT("r.LumenScene.Radiosity.UpdateFactor"), 128);
        SetCVarInt(TEXT("r.LumenScene.DirectLighting.UpdateFactor"), 64);
    }
    else if (Data.Graphics.QualityPreset == 3)
    {
        SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), 16);
        SetCVarInt(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeResolution"), 32);
        SetCVarInt(TEXT("r.LumenScene.Radiosity.UpdateFactor"), 32);
        SetCVarInt(TEXT("r.LumenScene.DirectLighting.UpdateFactor"), 16);
    }

    // Master Audio Volume
    if (World)
    {
        if (FAudioDeviceHandle Audio = World->GetAudioDevice())
        {
            Audio->SetTransientPrimaryVolume(EffectiveAudioScale(100));
        }
    }
}
}
