#include "PartnerPanel.h"

namespace Crew
{
static void SettingStepper(FPage& D, float X, float Y, float W, const FString& Label, const FString& Value,
                           Action OnPrev, Action OnNext, bool Highlight = false)
{
    D.Frame(X, Y, W, 52, Slate, Highlight ? Gold : LineColor);
    D.Label(X + 18, Y + 26, Label, 13, Paper, 1, 0, W * 0.48f);
    const float CtrlX = X + W - 260.f;
    D.Button(CtrlX, Y + 7, 38, 38, TEXT("<"), MoveTemp(OnPrev));
    D.Label(CtrlX + 42, Y + 26, Value, 13, Highlight ? Gold : Teal, 1, 170, 166);
    D.Button(CtrlX + 214, Y + 7, 38, 38, TEXT(">"), MoveTemp(OnNext));
}

static void SettingToggle(FPage& D, float X, float Y, float W, const FString& Label, bool Value, Action OnToggle)
{
    D.Frame(X, Y, W, 52, Slate, LineColor);
    const float BtnW = W < 400.f ? 116.f : 170.f;
    D.Label(X + 16, Y + 26, Label, 13, Paper, 1, 0, W - BtnW - 36.f);
    D.Button(X + W - BtnW - 8.f, Y + 7, BtnW, 38, Value ? TEXT("On") : TEXT("Off"), MoveTemp(OnToggle), Value, false, 13);
}

static void SettingSlider(FPage& D, float X, float Y, float W, const FString& Label, int32 Value,
                          int32 MinVal, int32 MaxVal, int32 Step, TFunction<void(int32)> SetVal, const TCHAR* Suffix = TEXT("%"))
{
    D.Frame(X, Y, W, 54, Slate, LineColor);
    const float BarW = FMath::Clamp(W - 390.f, 118.f, 240.f);
    const float ValueSpace = 68.f;
    const float BarX = X + W - ValueSpace - 46.f - BarW;
    D.Label(X + 16, Y + 27, Label, 13, Paper, 1, 0, FMath::Max(90.f, BarX - 54.f - (X + 16.f)));
    D.Button(BarX - 46.f, Y + 8, 38, 38, TEXT("-"), [SetVal, Value, MinVal, Step]
    {
        SetVal(FMath::Max(MinVal, Value - Step));
    });
    // Interactive clickable meter bar
    const float Frac = FMath::Clamp(float(Value - MinVal) / float(FMath::Max(1, MaxVal - MinVal)), 0.f, 1.f);
    D.Frame(BarX, Y + 17, BarW, 20, Black, Bronze);
    if (Frac > 0.f) D.Box(BarX + 2, Y + 19, (BarW - 4.f) * Frac, 16, Gold);
    D.Hits.Add({FSlateRect(BarX, Y + 10, BarX + BarW, Y + 44), [SetVal, BarX, BarW, MinVal, MaxVal, Step, MouseX = float(D.Mouse.X)]
    {
        const float T = FMath::Clamp((MouseX - BarX) / BarW, 0.f, 1.f);
        const int32 Raw = FMath::RoundToInt(MinVal + T * (MaxVal - MinVal));
        const int32 Snapped = FMath::Clamp(MinVal + ((Raw - MinVal + Step / 2) / Step) * Step, MinVal, MaxVal);
        SetVal(Snapped);
    }});
    D.Button(BarX + BarW + 8.f, Y + 8, 38, 38, TEXT("+"), [SetVal, Value, MaxVal, Step]
    {
        SetVal(FMath::Min(MaxVal, Value + Step));
    });
    D.Label(X + W - 16.f, Y + 27, FString::Printf(TEXT("%d%s"), Value, Suffix), 13, Gold, 1, -1);
}

void SPartnerPanel::DrawSettingsScreen(FPage& D)
{
    if (ReturnScreen == EGameScreen::Playing && Street.Started)
        D.Box(-1600, -900, 4560, 2650, Fade(Black, 0.72f));
    else
        DrawTitleBackdrop(D, true);

    D.Frame(116, 48, 1128, 754, Fade(Dark, 0.96f), Bronze);
    D.Box(117, 49, 1126, 3, Gold);
    D.Jewel(142, 86, 5, Gold);
    D.Label(162, 86, TEXT("CARTYX   /   SETTINGS"), 12, Gold, 1);
    D.Label(162, 122, TEXT("Game Settings"), 26, Paper, 2);

    D.Button(1078, 86, 134, 42, TEXT("Back"), [this]
    {
        RebindKeyAction = -1;
        RebindPadAction = -1;
        OpenScreen(ReturnScreen, EGameScreen::Title);
    });

    static const TCHAR* TabNames[] = {TEXT("Video"), TEXT("Graphics"), TEXT("Audio"), TEXT("Keyboard"), TEXT("Controller")};
    const float TabW = 1052.f / 5.f;
    for (int I = 0; I < 5; ++I)
    {
        const float X = 154.f + I * TabW;
        D.Button(X, 162, TabW - 10.f, 44, TabNames[I], [this, I]
        {
            SettingsTab = I;
            RebindKeyAction = -1;
            RebindPadAction = -1;
            PadFocus = {-1, -1};
        }, SettingsTab == I, false, 14);
    }

    D.Box(154, 218, 1052, 1, LineColor);

    switch (SettingsTab)
    {
        case 0: DrawSettingsVideo(D); break;
        case 1: DrawSettingsGraphics(D); break;
        case 2: DrawSettingsAudio(D); break;
        case 3: DrawSettingsKeyboard(D); break;
        case 4: DrawSettingsController(D); break;
    }

    // Rebind listening overlay banner
    if (RebindKeyAction >= 0 || RebindPadAction >= 0)
    {
        D.Frame(270, 650, 820, 48, Fade(Pine, 0.96f), Gold);
        const FString Prompt = RebindKeyAction >= 0
            ? FString::Printf(TEXT("Press any keyboard key for \"%s\"  (Esc to cancel)"),
                              FGameSettings::ActionLabel(static_cast<EGameAction>(RebindKeyAction)))
            : FString::Printf(TEXT("Press any controller button for \"%s\"  (Esc to cancel)"),
                              FGameSettings::PadActionLabel(static_cast<EPadAction>(RebindPadAction)));
        D.Label(270, 674, Prompt, 14, Gold, 1, 820, 790);
    }

    // Footer actions
    D.Box(154, 712, 1052, 1, LineColor);
    D.Button(154, 730, 212, 48, TEXT("Reset Tab Defaults"), [this]
    {
        RebindKeyAction = -1;
        RebindPadAction = -1;
        switch (SettingsTab)
        {
            case 0: Settings.ResetVideoDefaults(); break;
            case 1: Settings.ResetGraphicsDefaults(); break;
            case 2: Settings.ResetAudioDefaults(); break;
            case 3: Settings.ResetKeyboardDefaults(); break;
            case 4: Settings.ResetControllerDefaults(); break;
        }
        Settings.Apply(World.Get(), SettingsTab == 0);
        ShowStatus(TEXT("Restored defaults for this tab."));
    }, false, false, 13);

    if (FPlatformTime::Seconds() < StatusUntil && !StatusBanner.IsEmpty())
        D.Label(390, 754, StatusBanner, 13, Teal, 1, 460, 450);

    D.Button(980, 730, 226, 48, TEXT("Apply & Save"), [this]
    {
        RebindKeyAction = -1;
        RebindPadAction = -1;
        Settings.Apply(World.Get(), SettingsTab == 0);
        if (Settings.Save()) ShowStatus(TEXT("Settings applied and saved."));
        else ShowStatus(TEXT("Applied settings, but could not write config."));
    }, false, true, 14);
}

void SPartnerPanel::DrawSettingsVideo(FPage& D)
{
    auto& V = Settings.Data.Video;
    const float X = 154.f, W = 1052.f;
    float Y = 236.f;
    const float Row = 62.f;

    SettingStepper(D, X, Y, W, TEXT("Display Mode"), FGameSettings::WindowModeName(V.WindowMode),
        [this] { Settings.Data.Video.WindowMode = (Settings.Data.Video.WindowMode + 2) % 3; },
        [this] { Settings.Data.Video.WindowMode = (Settings.Data.Video.WindowMode + 1) % 3; });
    Y += Row;

    const auto& ResList = FGameSettings::Resolutions();
    const int32 ResIdx = Settings.ResolutionIndex();
    SettingStepper(D, X, Y, W, TEXT("Resolution"), ResList[ResIdx].Label,
        [this, Count = ResList.Num(), ResIdx] { Settings.SetResolutionIndex((ResIdx + Count - 1) % Count); },
        [this, Count = ResList.Num(), ResIdx] { Settings.SetResolutionIndex((ResIdx + 1) % Count); });
    Y += Row;

    SettingToggle(D, X, Y, W, TEXT("Hardware Ray Tracing  (Lumen Reflections & GI)"), V.RayTracing,
        [this]
        {
            Settings.Data.Video.RayTracing = !Settings.Data.Video.RayTracing;
            Settings.Apply(World.Get(), false);
        });
    Y += Row;

    SettingSlider(D, X, Y, W, TEXT("Render Scale"), V.RenderScale, 50, 100, 5,
        [this](int32 Val)
        {
            Settings.Data.Video.RenderScale = Val;
            Settings.Apply(World.Get(), false);
        });
    Y += Row;

    const float HalfW = 516.f;
    SettingToggle(D, X, Y, HalfW, TEXT("Vertical Sync (VSync)"), V.VSync,
        [this] { Settings.Data.Video.VSync = !Settings.Data.Video.VSync; Settings.Apply(World.Get(), false); });

    static const TArray<int32> FpsCaps = {0, 30, 60, 90, 120};
    int32 CapIdx = FpsCaps.Find(V.FrameRateLimit);
    if (CapIdx == INDEX_NONE) CapIdx = 0;
    const FString CapLabel = FpsCaps[CapIdx] == 0 ? TEXT("Unlimited") : FString::Printf(TEXT("%d FPS"), FpsCaps[CapIdx]);
    SettingStepper(D, X + HalfW + 20.f, Y, HalfW, TEXT("Frame Rate Limit"), CapLabel,
        [this, CapIdx] { Settings.Data.Video.FrameRateLimit = FpsCaps[(CapIdx + FpsCaps.Num() - 1) % FpsCaps.Num()]; Settings.Apply(World.Get(), false); },
        [this, CapIdx] { Settings.Data.Video.FrameRateLimit = FpsCaps[(CapIdx + 1) % FpsCaps.Num()]; Settings.Apply(World.Get(), false); });
    Y += Row;

    SettingToggle(D, X, Y, HalfW, TEXT("Show Frame Rate Counter"), V.ShowFPS,
        [this] { Settings.Data.Video.ShowFPS = !Settings.Data.Video.ShowFPS; });
    D.Label(X + HalfW + 26.f, Y + 26.f,
            TEXT("Resolution & Display Mode apply when you click Apply & Save."), 12, Grey, 0, 0, HalfW - 26.f);
}

void SPartnerPanel::DrawSettingsGraphics(FPage& D)
{
    auto& G = Settings.Data.Graphics;
    const float X = 154.f, W = 1052.f;

    D.Label(X, 242, TEXT("GRAPHICS QUALITY PRESET"), 11, Grey, 1);
    const int32 Presets[] = {0, 1, 2, 3, 4};
    const float PW = 1052.f / 5.f;
    for (int I = 0; I < 5; ++I)
    {
        const int32 P = Presets[I];
        D.Button(X + I * PW, 260, PW - 10.f, 44, FGameSettings::QualityPresetName(P), [this, P]
        {
            Settings.SetQualityPreset(P);
            Settings.Apply(World.Get(), false);
        }, G.QualityPreset == P, false, 13);
    }

    if (G.QualityPreset == 5)
        D.Label(X + W, 242, TEXT("Custom configuration active"), 11, Gold, 1, -1);

    struct FQualityRow { const TCHAR* Name; int32* Field; };
    FQualityRow Rows[] = {
        {TEXT("View Distance"),       &G.ViewDistance},
        {TEXT("Shadows"),             &G.Shadows},
        {TEXT("Global Illumination"), &G.GlobalIllumination},
        {TEXT("Reflections"),         &G.Reflections},
        {TEXT("Anti-Aliasing"),       &G.AntiAliasing},
        {TEXT("Textures"),            &G.Textures},
        {TEXT("Visual Effects"),      &G.Effects},
        {TEXT("Post Processing"),     &G.PostProcessing},
    };

    const float HalfW = 516.f;
    for (int I = 0; I < 8; ++I)
    {
        const float RX = X + (I % 2) * (HalfW + 20.f);
        const float RY = 328.f + (I / 2) * 66.f;
        int32* Field = Rows[I].Field;
        SettingStepper(D, RX, RY, HalfW, Rows[I].Name, FGameSettings::QualityLevelName(*Field),
            [this, Field]
            {
                *Field = (*Field + 3) % 4;
                Settings.MarkCustomGraphics();
                Settings.Apply(World.Get(), false);
            },
            [this, Field]
            {
                *Field = (*Field + 1) % 4;
                Settings.MarkCustomGraphics();
                Settings.Apply(World.Get(), false);
            });
    }

    D.Label(X, 614, TEXT("Performance uses the tuned Boston Lumen lighting profile for smooth 60+ FPS with full-resolution water reflections."),
            12, Grey, 0, 0, W);
}

void SPartnerPanel::DrawSettingsAudio(FPage& D)
{
    auto& A = Settings.Data.Audio;
    const float X = 154.f, W = 1052.f;
    float Y = 236.f;
    const float Row = 62.f;

    SettingToggle(D, X, Y, W, TEXT("Mute All Audio"), A.Muted,
        [this]
        {
            Settings.Data.Audio.Muted = !Settings.Data.Audio.Muted;
            Settings.Apply(World.Get(), false);
        });
    Y += Row;

    SettingSlider(D, X, Y, W, TEXT("Master Volume"), A.MasterVolume, 0, 100, 5,
        [this](int32 V) { Settings.Data.Audio.MasterVolume = V; Settings.Apply(World.Get(), false); });
    Y += Row;

    SettingSlider(D, X, Y, W, TEXT("Music Volume"), A.MusicVolume, 0, 100, 5,
        [this](int32 V) { Settings.Data.Audio.MusicVolume = V; Settings.Apply(World.Get(), false); });
    Y += Row;

    SettingSlider(D, X, Y, W, TEXT("Sound Effects"), A.SfxVolume, 0, 100, 5,
        [this](int32 V) { Settings.Data.Audio.SfxVolume = V; Settings.Apply(World.Get(), false); });
    Y += Row;

    SettingSlider(D, X, Y, W, TEXT("World Ambience"), A.AmbienceVolume, 0, 100, 5,
        [this](int32 V) { Settings.Data.Audio.AmbienceVolume = V; Settings.Apply(World.Get(), false); });
    Y += Row;

    SettingSlider(D, X, Y, W, TEXT("Dialogue & Voice"), A.VoiceVolume, 0, 100, 5,
        [this](int32 V) { Settings.Data.Audio.VoiceVolume = V; Settings.Apply(World.Get(), false); });
    Y += Row;

    SettingToggle(D, X, Y, 516.f, TEXT("Dialogue Subtitles"), A.Subtitles,
        [this] { Settings.Data.Audio.Subtitles = !Settings.Data.Audio.Subtitles; });
    D.Label(X + 540.f, Y + 26.f, TEXT("Audio mix channels are saved and applied automatically."), 12, Grey, 0, 0, 510.f);
}

void SPartnerPanel::DrawSettingsKeyboard(FPage& D)
{
    const float X = 154.f, W = 1052.f;
    const int Total = int(EGameAction::Count);
    constexpr int PerPage = 12;
    const int Pages = (Total + PerPage - 1) / PerPage;
    KeyPage = FMath::Clamp(KeyPage, 0, Pages - 1);

    D.Label(X, 244, TEXT("Click any binding and press a new key. Arrow keys and Space remain available as secondary movement & interact keys."),
            12, Grey, 0, 0, 820);
    if (Pages > 1)
    {
        D.Button(X + W - 216.f, 226, 62, 34, TEXT("<"), [this, Pages] { KeyPage = (KeyPage + Pages - 1) % Pages; RebindKeyAction = -1; });
        D.Label(X + W - 150.f, 243, FString::Printf(TEXT("%d / %d"), KeyPage + 1, Pages), 12, Paper, 1, 80);
        D.Button(X + W - 62.f, 226, 62, 34, TEXT(">"), [this, Pages] { KeyPage = (KeyPage + 1) % Pages; RebindKeyAction = -1; });
    }

    const float HalfW = 516.f;
    for (int I = 0; I < PerPage; ++I)
    {
        const int ActionIdx = KeyPage * PerPage + I;
        if (ActionIdx >= Total) break;
        const EGameAction Act = static_cast<EGameAction>(ActionIdx);
        const float RX = X + (I % 2) * (HalfW + 20.f);
        const float RY = 276.f + (I / 2) * 58.f;
        const bool Listening = RebindKeyAction == ActionIdx;

        D.Frame(RX, RY, HalfW, 48, Slate, Listening ? Gold : LineColor);
        D.Label(RX + 16, RY + 24, FGameSettings::ActionLabel(Act), 13, Paper, 1, 0, 290);
        const FString Bound = Listening ? TEXT("Press key...") : FGameSettings::FriendlyKeyName(Settings.GetKey(Act));
        D.Button(RX + HalfW - 186.f, RY + 6, 178, 36, Bound, [this, ActionIdx]
        {
            RebindPadAction = -1;
            RebindKeyAction = (RebindKeyAction == ActionIdx) ? -1 : ActionIdx;
        }, Listening, Listening, 12);
    }
}

void SPartnerPanel::DrawSettingsController(FPage& D)
{
    auto& C = Settings.Data.Controller;
    const float X = 154.f, W = 1052.f;
    const float HalfW = 516.f;

    // Connection status + enable toggle
    D.Frame(X, 232, HalfW, 46, Slate, PadAttached ? Teal : LineColor);
    D.Jewel(X + 20, 255, 5, PadAttached ? Teal : Grey);
    D.Label(X + 38, 255, PadAttached ? TEXT("Controller Connected") : TEXT("No Controller Detected"), 13, PadAttached ? Teal : Grey, 1);
    D.Button(X + HalfW - 166.f, 237, 158, 36, C.Enabled ? TEXT("Enabled") : TEXT("Disabled"), [this]
    {
        Settings.Data.Controller.Enabled = !Settings.Data.Controller.Enabled;
    }, C.Enabled, false, 12);

    static const TArray<FString> Styles = {TEXT("Auto"), TEXT("Xbox"), TEXT("PlayStation"), TEXT("Nintendo")};
    int StyleIdx = Styles.Find(C.PromptStyle);
    if (StyleIdx == INDEX_NONE) StyleIdx = 0;
    SettingStepper(D, X + HalfW + 20.f, 230, HalfW, TEXT("Button Prompts"), Styles[StyleIdx],
        [this, StyleIdx] { Settings.Data.Controller.PromptStyle = Styles[(StyleIdx + Styles.Num() - 1) % Styles.Num()]; },
        [this, StyleIdx] { Settings.Data.Controller.PromptStyle = Styles[(StyleIdx + 1) % Styles.Num()]; });

    SettingSlider(D, X, 290, HalfW, TEXT("Stick Deadzone"), C.DeadzonePercent, 10, 45, 2,
        [this](int32 V) { Settings.Data.Controller.DeadzonePercent = V; });
    SettingSlider(D, X + HalfW + 20.f, 290, HalfW, TEXT("Stick Sensitivity"), C.SensitivityPercent, 50, 200, 10,
        [this](int32 V) { Settings.Data.Controller.SensitivityPercent = V; });

    const float QuadW = (W - 36.f) / 4.f;
    SettingToggle(D, X, 354, QuadW, TEXT("Invert X Axis"), C.InvertX,
        [this] { Settings.Data.Controller.InvertX = !Settings.Data.Controller.InvertX; });
    SettingToggle(D, X + QuadW + 12.f, 354, QuadW, TEXT("Invert Y Axis"), C.InvertY,
        [this] { Settings.Data.Controller.InvertY = !Settings.Data.Controller.InvertY; });
    SettingToggle(D, X + (QuadW + 12.f) * 2.f, 354, QuadW, TEXT("Vibration"), C.Vibration,
        [this] { Settings.Data.Controller.Vibration = !Settings.Data.Controller.Vibration; });
    SettingToggle(D, X + (QuadW + 12.f) * 3.f, 354, QuadW, TEXT("Auto-Camera"), C.AutoCamera,
        [this] { Settings.Data.Controller.AutoCamera = !Settings.Data.Controller.AutoCamera; });

    D.Label(X, 424, TEXT("CONTROLLER BINDINGS   (click any action, then press a controller button)"), 11, Gold, 1);

    const int Total = int(EPadAction::Count);
    const float ColW = (W - 20.f) / 3.f;
    for (int I = 0; I < Total; ++I)
    {
        const EPadAction Act = static_cast<EPadAction>(I);
        const float RX = X + (I % 3) * (ColW + 10.f);
        const float RY = 444.f + (I / 3) * 58.f;
        const bool Listening = RebindPadAction == I;
        D.Frame(RX, RY, ColW, 48, Slate, Listening ? Gold : LineColor);
        D.Label(RX + 12, RY + 24, FGameSettings::PadActionLabel(Act), 12, Paper, 1, 0, ColW - 134.f);
        const FString Bound = Listening ? TEXT("Press...") : FGameSettings::FriendlyPadName(Settings.GetPadKey(Act), C.PromptStyle);
        D.Button(RX + ColW - 118.f, RY + 6, 110, 36, Bound, [this, I]
        {
            RebindKeyAction = -1;
            RebindPadAction = (RebindPadAction == I) ? -1 : I;
        }, Listening, Listening, 12);
    }
}
}
