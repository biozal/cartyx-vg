#include "PartnerPanel.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace Crew
{
void SPartnerPanel::LoadCreditsData()
{
    CreditSections.Reset();
    FString JsonText;
    TSharedPtr<FJsonObject> Root;
    if (FFileHelper::LoadFileToString(JsonText, *Resource(TEXT("Title/Credits.json"))) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(JsonText), Root) &&
        Root.IsValid())
    {
        const TArray<TSharedPtr<FJsonValue>>* Sections = nullptr;
        if (Root->TryGetArrayField(TEXT("sections"), Sections) && Sections)
        {
            for (const auto& Val : *Sections)
            {
                const TSharedPtr<FJsonObject>* Obj = nullptr;
                if (!Val.IsValid() || !Val->TryGetObject(Obj) || !Obj) continue;
                FCreditsSection Sec;
                (*Obj)->TryGetStringField(TEXT("tab"), Sec.Tab);
                (*Obj)->TryGetStringField(TEXT("title"), Sec.Title);
                const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
                if ((*Obj)->TryGetArrayField(TEXT("entries"), Entries) && Entries)
                {
                    for (const auto& EVal : *Entries)
                    {
                        const TSharedPtr<FJsonObject>* EObj = nullptr;
                        if (!EVal.IsValid() || !EVal->TryGetObject(EObj) || !EObj) continue;
                        FCreditsEntry Entry;
                        (*EObj)->TryGetStringField(TEXT("heading"), Entry.Heading);
                        (*EObj)->TryGetStringField(TEXT("body"), Entry.Body);
                        if (!Entry.Heading.IsEmpty() || !Entry.Body.IsEmpty())
                            Sec.Entries.Add(MoveTemp(Entry));
                    }
                }
                if (!Sec.Tab.IsEmpty()) CreditSections.Add(MoveTemp(Sec));
            }
        }
    }
    if (CreditSections.IsEmpty())
    {
        FCreditsSection Fallback;
        Fallback.Tab = TEXT("How It Was Made");
        Fallback.Title = TEXT("Cartyx — Episode 1: Gaa-wanishingig Abinoojiinyag");
        Fallback.Entries.Add({TEXT("Created for Tabletop & Screen"),
            TEXT("Adapted from the Cartyx tabletop RPG into an Unreal Engine 5.9 party RPG featuring full-color pixel art, dynamic lighting, and custom C++ Slate systems.")});
        Fallback.Entries.Add({TEXT("Open Rules License"), License});
        CreditSections.Add(MoveTemp(Fallback));
    }
}

void SPartnerPanel::DrawStoneBorder(FPage& D)
{
    const Ink Outer = Hex(TEXT("050912"));
    const Ink StoneDark = Hex(TEXT("222c3c"));
    const Ink StoneMid = Hex(TEXT("3b495e"));
    const Ink StoneLight = Hex(TEXT("697c96"));
    const Ink TrimGold = Hex(TEXT("b78b50"));

    // On the live 3D Title Screen, wrap the carved stone crest border around the full
    // viewport so the open night ocean fills edge-to-edge on both 16:10 laptops and ultrawide monitors!
    const bool FullBleed3D = TitleWorldMode && !UseEpisode3Theme;
    const float L = FullBleed3D ? ViewportBounds.Left : 0.f;
    const float T = FullBleed3D ? ViewportBounds.Top : 0.f;
    const float R = FullBleed3D ? ViewportBounds.Right : 1360.f;
    const float B = FullBleed3D ? ViewportBounds.Bottom : 850.f;
    const float W = R - L;
    const float H = B - T;

    if (!FullBleed3D)
    {
        // Mask overscan on ultrawide displays for 2D backdrops (e.g. Episode 3).
        D.Box(-1600, -900, 1600, 2650, Black);
        D.Box(1360, -900, 1600, 2650, Black);
        D.Box(-1600, -900, 4560, 900, Black);
        D.Box(-1600, 850, 4560, 900, Black);
    }

    D.Box(L, T, W, 12, Outer);
    D.Box(L, B - 12, W, 12, Outer);
    D.Box(L, T, 12, H, Outer);
    D.Box(R - 12, T, 12, H, Outer);

    D.Box(L + 4, T + 4, W - 8, 8, StoneDark);
    D.Box(L + 4, B - 12, W - 8, 8, StoneDark);
    D.Box(L + 4, T + 4, 8, H - 8, StoneDark);
    D.Box(R - 12, T + 4, 8, H - 8, StoneDark);

    D.Box(L + 6, T + 6, W - 12, 4, StoneMid);
    D.Box(L + 6, B - 10, W - 12, 4, StoneMid);
    D.Box(L + 6, T + 6, 4, H - 12, StoneMid);
    D.Box(R - 10, T + 6, 4, H - 12, StoneMid);

    // Subtle moonlight bevel along inner top/left and warm bronze inner hairline
    D.Box(L + 10, T + 10, W - 20, 2, StoneLight);
    D.Box(L + 10, T + 10, 2, H - 20, StoneLight);
    D.Box(L + 14, T + 14, W - 28, 1, Fade(TrimGold, .62f));
    D.Box(L + 14, B - 15, W - 28, 1, Fade(TrimGold, .62f));
    D.Box(L + 14, T + 14, 1, H - 28, Fade(TrimGold, .62f));
    D.Box(R - 15, T + 14, 1, H - 28, Fade(TrimGold, .62f));

    // Four chamfered gothic stone corner medallions with gold rivets
    const float CX[4] = {L, R - 38.f, L, R - 38.f};
    const float CY[4] = {T, T, B - 38.f, B - 38.f};
    for (int I = 0; I < 4; ++I)
    {
        const float X = CX[I], Y = CY[I];
        D.Box(X, Y, 38, 38, Outer);
        D.Box(X + 3, Y + 3, 32, 32, StoneDark);
        D.Box(X + 6, Y + 6, 26, 26, StoneMid);
        D.Box(X + 6, Y + 6, 26, 2, StoneLight);
        D.Box(X + 6, Y + 6, 2, 26, StoneLight);
        D.Frame(X + 11, Y + 11, 16, 16, Hex(TEXT("182233")), TrimGold);
        D.Jewel(X + 19, Y + 19, 4, Gold);
    }
}

void SPartnerPanel::DrawTitleBackdrop(FPage& D, bool Dimmed)
{
    if (UseEpisode3Theme && Art.HasEp3TitleArt)
        DrawEpisode3CastleBackdrop(D, Dimmed);
    else
        DrawEpisode1SeaBackdrop(D, Dimmed);
}

void SPartnerPanel::DrawEpisode1SeaBackdrop(FPage& D, bool Dimmed)
{
    const float L = ViewportBounds.Left, T = ViewportBounds.Top;
    const float W = ViewportBounds.Right - L, H = ViewportBounds.Bottom - T;

    if (!TitleWorldMode)
    {
        // Fallback night ocean gradient only if ever opened outside TitleScreen.umap
        D.Box(L, T, W, H, Black);
        for (int I = 0; I < 40; ++I)
        {
            const float Ratio = I / 40.f;
            D.Box(0, I * 22.f, 1360, 22.f, FMath::Lerp(Hex(TEXT("071022")), Hex(TEXT("13243f")), Ratio));
        }
    }

    // Live 3D Unreal Engine TitleScreen renders underneath (real Boston Single-Layer Water,
    // dynamic starry night sky & full moon, massive 1600s 3D galleon with GPU wind-billowing
    // sails, and 3D deck-riding Adam, Sandra & Joey). Layer only clean translucent scrims
    // so the CARTYX wordmark, subtitle, and menus read effortlessly without obstructing the ship.
    if (Dimmed)
    {
        D.Box(L, T, W, H, Fade(Black, 0.64f));
    }
    else
    {
        // Soft seamless gradient veil behind the logo & menu column (fades cleanly on both left & right on ultrawide!)
        const float ScrimLeft = FMath::Max(L, -220.f);
        if (ScrimLeft < 0.f)
        {
            const int LeftSteps = 22;
            const float StepW = (-ScrimLeft) / float(LeftSteps);
            for (int Step = 0; Step < LeftSteps; ++Step)
            {
                const float Ratio = float(Step + 1) / float(LeftSteps);
                const float Alpha = 0.50f * Ratio * Ratio;
                D.Box(ScrimLeft + Step * StepW, T, StepW, H, Fade(Black, Alpha));
            }
        }
        for (int Step = 0; Step < 54; ++Step)
        {
            const float Ratio = Step / 54.f;
            const float Alpha = 0.50f * (1.f - Ratio) * (1.f - Ratio);
            D.Box(Step * 10.f, T, 10.f, H, Fade(Black, Alpha));
        }
        // Soft seamless bottom footer vignette across full width
        for (int Step = 0; Step < 20; ++Step)
        {
            const float Ratio = Step / 20.f;
            D.Box(L, 750.f + Step * 5.f, W, 5.f, Fade(Black, 0.52f * Ratio));
        }
    }

    DrawStoneBorder(D);
}

// Preserved for Episode 3: full-color night gothic castle, giant moon, and animated flock of bats.
void SPartnerPanel::DrawEpisode3CastleBackdrop(FPage& D, bool Dimmed)
{
    D.Box(-1600, -900, 4560, 2650, Black);
    const double Time = FPlatformTime::Seconds();

    // Full-bleed night castle painting covering 16:10 canvas cleanly.
    if (Art.HasEp3TitleArt && Art.Ep3CastleBackdrop.Texture.IsValid())
    {
        // Cover 1360x850 while keeping the castle and full moon beautifully framed on the right.
        const float W = 1520.f, H = 855.f;
        const float DriftX = float(FMath::Sin(Time * 0.09) * 5.0);
        const float DriftY = float(FMath::Cos(Time * 0.07) * 2.5);
        D.Box(-92.f + DriftX, -2.5f + DriftY, W, H, Ink::White, &Art.Ep3CastleBackdrop.Brush);
    }
    else
    {
        // Fallback night sky gradient if artwork is ever absent.
        for (int I = 0; I < 40; ++I)
        {
            const float T = I / 40.f;
            D.Box(0, I * 22.f, 1360, 22.f, FMath::Lerp(Hex(TEXT("081024")), Hex(TEXT("1a2645")), T));
        }
    }

    // Soft circular breathing moonlight aura around the giant full moon (zero square edges!)
    const float MoonPulse = 0.018f + 0.010f * float(FMath::Sin(Time * 0.85));
    const float MoonX = 1002.f, MoonY = 236.f;
    for (int Ring = 0; Ring < 3; ++Ring)
    {
        const float R = 148.f + Ring * 46.f;
        const Ink Halo = Fade(Hex(TEXT("d6e6ff")), MoonPulse * (1.f - Ring * 0.28f));
        constexpr int Slices = 20;
        for (int S = -Slices; S < Slices; ++S)
        {
            const float Y0 = float(S) / float(Slices);
            const float Y1 = float(S + 1) / float(Slices);
            const float Mid = 0.5f * (Y0 + Y1);
            const float HalfW = FMath::Sqrt(FMath::Max(0.f, 1.f - Mid * Mid)) * R;
            const float Top = MoonY + Y0 * R;
            const float H = (Y1 - Y0) * R;
            D.Box(MoonX - HalfW, Top, HalfW * 2.f, H, Halo);
        }
    }

    // Animated twinkling stars across the upper starry night sky
    struct FStar { float X, Y, Size, Phase, Speed; bool Warm; };
    static constexpr FStar Stars[] = {
        {64, 52, 2.5f, 0.3f, 2.1f, false},  {118, 86, 2.0f, 1.7f, 1.6f, true},
        {172, 42, 3.0f, 2.9f, 2.4f, false}, {234, 98, 2.0f, 4.1f, 1.8f, false},
        {292, 60, 2.5f, 0.9f, 2.7f, true},  {358, 38, 2.0f, 3.4f, 1.5f, false},
        {412, 82, 3.0f, 5.0f, 2.2f, false}, {486, 48, 2.0f, 1.2f, 2.9f, true},
        {544, 96, 2.5f, 2.4f, 1.9f, false}, {612, 54, 2.0f, 4.6f, 2.3f, false},
        {678, 78, 3.0f, 0.5f, 1.7f, true},  {732, 44, 2.0f, 3.1f, 2.6f, false},
        {818, 62, 2.5f, 5.5f, 2.0f, false}, {912, 42, 3.0f, 1.8f, 2.5f, true},
        {1136, 56, 3.0f, 0.7f, 2.2f, false},{1194, 94, 2.0f, 2.8f, 1.8f, true},
        {1252, 48, 2.5f, 4.2f, 2.4f, false},{1306, 86, 2.0f, 1.1f, 2.0f, false},
        {104, 152, 2.0f, 3.7f, 1.6f, false},{216, 178, 2.0f, 0.4f, 2.3f, true},
        {334, 146, 2.5f, 2.1f, 1.9f, false},{458, 168, 2.0f, 4.9f, 2.1f, false},
        {578, 142, 2.0f, 1.5f, 2.5f, true}, {654, 184, 2.5f, 3.8f, 1.7f, false},
        {1180, 154, 2.5f, 0.2f, 2.2f, false},{1278, 168, 2.0f, 2.6f, 1.9f, true},
        {84, 232, 2.0f, 5.2f, 1.7f, false}, {188, 264, 2.0f, 1.9f, 2.0f, false},
        {392, 224, 2.0f, 4.0f, 2.4f, true}, {518, 248, 2.0f, 0.8f, 1.8f, false},
    };
    for (const auto& S : Stars)
    {
        const float Twinkle = 0.28f + 0.72f * (0.5f + 0.5f * float(FMath::Sin(Time * S.Speed + S.Phase)));
        const Ink Color = S.Warm ? Hex(TEXT("ffefc4")) : Hex(TEXT("d8ebff"));
        D.Box(S.X, S.Y, S.Size, S.Size, Fade(Color, Twinkle * 0.92f));
        if (S.Size >= 2.8f && Twinkle > 0.72f)
        {
            const float Arm = (Twinkle - 0.72f) * 14.f;
            D.Box(S.X - Arm, S.Y + S.Size * 0.35f, S.Size + Arm * 2.f, 1.f, Fade(Color, Twinkle * 0.55f));
            D.Box(S.X + S.Size * 0.35f, S.Y - Arm, 1.f, S.Size + Arm * 2.f, Fade(Color, Twinkle * 0.55f));
        }
    }

    // Occasional subtle shooting star gliding across the left night sky
    const double MeteorCycle = FMath::Fmod(Time, 11.5);
    if (MeteorCycle > 1.2 && MeteorCycle < 1.95)
    {
        const float MT = float((MeteorCycle - 1.2) / 0.75);
        const float MX = FMath::Lerp(480.f, 140.f, MT);
        const float MY = FMath::Lerp(48.f, 185.f, MT);
        const float Alpha = FMath::Sin(MT * PI) * 0.75f;
        for (int Seg = 0; Seg < 8; ++Seg)
        {
            const float Back = Seg * 6.5f;
            D.Box(MX + Back * 1.4f, MY - Back * 0.55f, 3.5f - Seg * 0.3f, 2.f,
                  Fade(Hex(TEXT("eaf5ff")), Alpha * (1.f - Seg / 8.f)));
        }
    }

    // Animated flock of gothic pixel-art bats flying across the big moon and starry night sky!
    if (Art.HasEp3TitleArt && Art.Ep3Bats.Texture.IsValid())
    {
        struct FBat
        {
            float BaseY, AmpY, SpeedX, Scale, FlapHz, Phase, Dir;
            bool Distant;
        };
        static constexpr FBat Flock[] = {
            // Distant bats gliding right across the luminous full moon face
            {172, 16,  52, 0.85f,  7.2f, 0.10f,  1.f, true},
            {218, 22,  46, 0.78f,  6.8f, 0.42f, -1.f, true},
            {254, 14,  58, 0.92f,  7.8f, 0.73f,  1.f, true},
            {194, 19,  42, 0.72f,  6.4f, 0.88f, -1.f, true},
            // Mid-ground bats wheeling across the castle spires and starry sky
            {128, 30,  94, 1.35f,  9.2f, 0.05f,  1.f, false},
            {158, 26,  86, 1.25f,  8.6f, 0.24f,  1.f, false},
            {242, 34, 102, 1.45f,  9.6f, 0.37f, -1.f, false},
            {106, 22,  82, 1.18f,  8.4f, 0.51f,  1.f, false},
            {286, 28,  98, 1.40f,  9.0f, 0.64f, -1.f, false},
            {196, 36, 112, 1.55f, 10.0f, 0.79f,  1.f, false},
            {142, 24,  78, 1.15f,  8.2f, 0.91f, -1.f, false},
            {324, 24,  88, 1.30f,  8.8f, 0.16f,  1.f, false},
            // Dramatic foreground bats swooping across the night sky
            { 88, 38, 146, 2.05f, 10.8f, 0.29f,  1.f, false},
            {210, 42, 158, 2.20f, 11.2f, 0.68f, -1.f, false},
            {344, 32, 134, 1.85f, 10.2f, 0.46f,  1.f, false},
        };

        for (const auto& B : Flock)
        {
            const float Span = 1520.f;
            const double Travel = FMath::Frac(B.Phase + Time * double(B.SpeedX) / double(Span));
            const float X = B.Dir > 0.f ? (-80.f + float(Travel) * Span) : (1440.f - float(Travel) * Span);
            const float Wave = float(FMath::Sin(Time * (1.35 + B.Phase * 1.4) + B.Phase * 19.0));
            const float Bob = float(FMath::Sin(Time * double(B.FlapHz) * 0.5 + B.Phase * 7.0)) * 3.5f * B.Scale;
            const float Y = B.BaseY + Wave * B.AmpY + Bob;

            const int Frame = int(FMath::FloorToInt(Time * double(B.FlapHz) + B.Phase * 13.0)) & 3;
            const float U0 = Frame * 0.25f;
            const float U1 = U0 + 0.25f;
            // All 4 bat frames are symmetrical; keep Min.X < Max.X for valid Slate UVs.
            Art.Ep3Bats.Brush.SetUVRegion(FBox2f({U0, 0.f}, {U1, 1.f}));

            const float W = 32.f * B.Scale;
            const float H = 16.f * B.Scale;
            const Ink Tint = B.Distant ? Fade(Hex(TEXT("1b243b")), 0.82f) : Ink::White;
            D.Box(X - W * 0.5f, Y - H * 0.5f, W, H, Tint, &Art.Ep3Bats.Brush);
        }
    }

    // Subtle animated nocturnal valley mist near the bottom edge
    const float MistShift = float(FMath::Sin(Time * 0.32) * 32.0);
    for (int Band = 0; Band < 5; ++Band)
    {
        const float Y = 716.f + Band * 26.f;
        D.Box(-60.f + MistShift * (Band % 2 ? 1.f : -0.7f), Y, 1480.f, 34.f,
              Fade(Hex(TEXT("18283e")), 0.14f + Band * 0.04f));
    }

    if (Dimmed)
    {
        D.Box(0, 0, 1360, 850, Fade(Black, 0.68f));
    }
    else
    {
        // Soft seamless left-side gradient veil (exact non-overlapping strips, zero banding seams)
        for (int Step = 0; Step < 68; ++Step)
        {
            const float T = Step / 68.f;
            const float Alpha = 0.68f * (1.f - T) * (1.f - T);
            D.Box(Step * 10.f, 0, 10.f, 850, Fade(Black, Alpha));
        }
        // Soft seamless bottom footer vignette
        for (int Step = 0; Step < 22; ++Step)
        {
            const float T = Step / 22.f;
            D.Box(0, 740.f + Step * 5.f, 1360, 5.f, Fade(Black, 0.56f * T));
        }
    }

    DrawStoneBorder(D);
}

void SPartnerPanel::DrawTitleScreen(FPage& D)
{
    DrawTitleBackdrop(D, false);

    // Chiseled full-color CARTYX logo wordmark
    const float LogoX = 68.f, LogoY = 72.f, LogoW = 472.f, LogoH = 113.f;
    if (Art.TitleWordmark.Texture.IsValid())
    {
        D.Box(LogoX + 4.f, LogoY + 6.f, LogoW, LogoH, Fade(Black, 0.68f), &Art.TitleWordmark.Brush);
        D.Box(LogoX, LogoY, LogoW, LogoH, Ink::White, &Art.TitleWordmark.Brush);
    }
    else
    {
        D.Label(LogoX, LogoY + 56.f, TEXT("CARTYX"), 64, Gold, 2, LogoW);
    }

    // Ornate gold-and-bronze divider under CARTYX
    D.Box(78, 206, 176, 1, Bronze);
    D.Jewel(266, 206, 4, Gold);
    D.Box(278, 206, 52, 2, Gold);
    D.Jewel(342, 206, 4, Gold);
    D.Box(354, 206, 176, 1, Bronze);

    // Episode 1 subtitle — exact requested title
    D.Label(64, 238, TEXT("Episode 1 - Gaa-wanishingig Abinoojiinyag"), 20, Gold, 2, 480, 480);
    D.Label(64, 268, TEXT("A  DARK  FANTASY  ROLE-PLAYING  GAME"), 10, Grey, 1, 480);

    // Main Menu stack
    const bool HasSaves = !Saves.IsEmpty();
    float MenuY = HasSaves ? 326.f : 352.f;
    const float MenuX = 72.f;
    const float MenuW = 336.f;
    const float MenuH = 54.f;
    const float Gap = 14.f;

    if (HasSaves)
    {
        const FSaveSlotSummary& Latest = Saves[0];
        D.Button(MenuX, MenuY, MenuW, MenuH + 8.f, TEXT("Continue"), [this]
        {
            if (!Saves.IsEmpty()) LoadSavedGame(Saves[0]);
        }, false, true, 16);
        D.Label(MenuX + 12.f, MenuY + MenuH + 22.f,
                Latest.Name + TEXT("   ·   ") + Title(Latest.Species) + TEXT(" ") + Title(Latest.CharacterClass) + TEXT("   ·   ") + Latest.LocationName,
                11, Teal, 1, 0, MenuW + 140.f);
        MenuY += MenuH + 38.f;
    }

    D.Button(MenuX, MenuY, MenuW, MenuH, TEXT("New Game"), [this]
    {
        StartNewGame();
    }, false, !HasSaves, 15);
    MenuY += MenuH + Gap;

    if (HasSaves)
    {
        const FString LoadLabel = Saves.Num() == 1 ? TEXT("Load Game   (1 Save)") :
            FString::Printf(TEXT("Load Game   (%d Saves)"), Saves.Num());
        D.Button(MenuX, MenuY, MenuW, MenuH, LoadLabel, [this]
        {
            RefreshSaves();
            LoadPage = 0;
            DeleteConfirmId.Empty();
            OpenScreen(EGameScreen::LoadGame, EGameScreen::Title);
        }, false, false, 15);
        MenuY += MenuH + Gap;
    }

    D.Button(MenuX, MenuY, MenuW, MenuH, TEXT("Settings"), [this]
    {
        RebindKeyAction = -1;
        RebindPadAction = -1;
        OpenScreen(EGameScreen::Settings, EGameScreen::Title);
    }, false, false, 15);
    MenuY += MenuH + Gap;

    D.Button(MenuX, MenuY, MenuW, MenuH, TEXT("Credits"), [this]
    {
        CreditsTab = 0;
        OpenScreen(EGameScreen::Credits, EGameScreen::Title);
    }, false, false, 15);
    MenuY += MenuH + Gap;

    D.Button(MenuX, MenuY, MenuW, MenuH, TEXT("Quit"), [this]
    {
        FPlatformMisc::RequestExit(false);
    }, false, false, 15);

    if (!Warning.IsEmpty())
        D.Label(88, 768, Warning, 13, Gold, 1, 0, 740);

    // Subtle footer inside stone border
    const FString ControlsHint = PadActive
        ? TEXT("D-Pad / Stick  Navigate     A  Select     B  Back")
        : TEXT("Mouse or Arrow Keys  Navigate     Enter  Select     Esc  Quit");
    D.Label(44, 804, ControlsHint, 12, Grey, 1);
    D.Label(1316, 804, TEXT("Cartyx   ·   Episode 1   ·   Unreal Engine 5.9"), 12, Fade(Paper, 0.72f), 1, -1);
}

void SPartnerPanel::DrawLoadGame(FPage& D)
{
    if (ReturnScreen == EGameScreen::Playing && Street.Started)
        D.Box(-1600, -900, 4560, 2650, Fade(Black, 0.72f));
    else
        DrawTitleBackdrop(D, true);

    D.Frame(148, 66, 1064, 718, Fade(Dark, 0.96f), Bronze);
    D.Box(149, 67, 1062, 3, Gold);
    D.Jewel(172, 104, 5, Gold);
    D.Label(192, 104, TEXT("LOAD GAME"), 12, Gold, 1);
    D.Label(192, 144, TEXT("Choose a saved journey"), 28, Paper, 2);
    D.Button(1038, 108, 134, 42, TEXT("Back"), [this]
    {
        DeleteConfirmId.Empty();
        OpenScreen(ReturnScreen, EGameScreen::Title);
    });
    D.Box(188, 182, 984, 1, LineColor);

    if (Saves.IsEmpty())
    {
        D.Label(188, 360, TEXT("No saved characters were found."), 20, Paper, 2, 984);
        D.Label(188, 404, TEXT("Begin a new adventure to create your first character and save point."), 14, Grey, 0, 984);
        D.Button(540, 464, 280, 52, TEXT("Start New Game"), [this]
        {
            if (Street.Started) { Street.Stop(World.Get()); GEngine->GameViewport->bDisableWorldRendering = true; }
            Paused = false;
            StartNewGame();
        }, false, true, 15);
        return;
    }

    constexpr int PerPage = 4;
    const int Pages = FMath::Max(1, (Saves.Num() + PerPage - 1) / PerPage);
    LoadPage = FMath::Clamp(LoadPage, 0, Pages - 1);

    for (int I = 0; I < PerPage; ++I)
    {
        const int Idx = LoadPage * PerPage + I;
        if (!Saves.IsValidIndex(Idx)) break;
        const FSaveSlotSummary& Slot = Saves[Idx];
        const float Y = 204.f + I * 124.f;
        const bool ConfirmDel = DeleteConfirmId == Slot.SaveId;

        D.Frame(188, Y, 984, 108, Slate, I == 0 && LoadPage == 0 ? Gold : LineColor);
        D.Box(189, Y + 1, 4, 106, I == 0 && LoadPage == 0 ? Gold : Bronze);

        D.Label(214, Y + 30, Slot.Name, 21, Paper, 2, 0, 420);
        const FString Meta = TEXT("Level 1   ·   ") + Title(Slot.Species) + TEXT(" ") + Title(Slot.CharacterClass) + TEXT("   ·   ") + Slot.Background;
        D.Label(214, Y + 62, Meta, 13, Gold, 1, 0, 540);

        const FString Where = TEXT("Boston  ·  ") + Slot.LocationName + TEXT("   /   ") + FSaveStore::ChapterSummary(Slot.ChapterStep);
        D.Label(214, Y + 88, Where, 12, Teal, 1, 0, 540);

        const FString Stamp = FSaveStore::FormatSavedTime(Slot.SavedAtUtc, Slot.Timestamp) +
                              TEXT("   ·   Playtime ") + FSaveStore::FormatPlayTime(Slot.PlaySeconds);
        D.Label(780, Y + 28, Stamp, 11, Grey, 0, -1);

        if (ConfirmDel)
        {
            D.Label(808, Y + 32, TEXT("Delete this character?"), 12, Gold, 1, 344);
            D.Button(808, Y + 52, 164, 42, TEXT("Confirm Delete"), [this, Path = Slot.FilePath]
            {
                FSaveStore::DeleteSlot(Path);
                DeleteConfirmId.Empty();
                RefreshSaves();
            }, false, true, 12);
            D.Button(984, Y + 52, 168, 42, TEXT("Cancel"), [this]
            {
                DeleteConfirmId.Empty();
            }, false, false, 12);
        }
        else
        {
            D.Button(816, Y + 32, 198, 46, TEXT("Load Journey"), [this, Slot]
            {
                LoadSavedGame(Slot);
            }, false, true, 14);
            D.Button(1026, Y + 32, 126, 46, TEXT("Delete"), [this, Id = Slot.SaveId]
            {
                DeleteConfirmId = Id;
            }, false, false, 13);
        }
    }

    D.Box(188, 708, 984, 1, LineColor);
    if (Pages > 1)
    {
        D.Button(188, 722, 112, 42, TEXT("<  Prev"), [this, Pages] { LoadPage = (LoadPage + Pages - 1) % Pages; });
        D.Label(310, 743, FString::Printf(TEXT("Page %d of %d"), LoadPage + 1, Pages), 13, Paper, 1, 140);
        D.Button(460, 722, 112, 42, TEXT("Next  >"), [this, Pages] { LoadPage = (LoadPage + 1) % Pages; });
    }
    D.Label(1172, 743, FString::Printf(TEXT("%d saved %s"), Saves.Num(), Saves.Num() == 1 ? TEXT("character") : TEXT("characters")), 12, Grey, 1, -1);
}

void SPartnerPanel::DrawCreditsScreen(FPage& D)
{
    if (ReturnScreen == EGameScreen::Playing && Street.Started)
        D.Box(-1600, -900, 4560, 2650, Fade(Black, 0.72f));
    else
        DrawTitleBackdrop(D, true);

    D.Frame(148, 66, 1064, 718, Fade(Dark, 0.96f), Bronze);
    D.Box(149, 67, 1062, 3, Gold);
    D.Jewel(172, 104, 5, Gold);
    D.Label(192, 104, TEXT("CARTYX   /   CREDITS"), 12, Gold, 1);
    D.Label(192, 144, TEXT("How We Created Cartyx"), 28, Paper, 2);
    D.Button(1038, 108, 134, 42, TEXT("Back"), [this]
    {
        OpenScreen(ReturnScreen, EGameScreen::Title);
    });

    if (CreditSections.IsEmpty()) LoadCreditsData();
    CreditsTab = FMath::Clamp(CreditsTab, 0, FMath::Max(0, CreditSections.Num() - 1));

    const int TabCount = CreditSections.Num();
    const float TabW = TabCount > 0 ? 984.f / TabCount : 984.f;
    for (int I = 0; I < TabCount; ++I)
    {
        const float X = 188.f + I * TabW;
        D.Button(X, 190, TabW - 10.f, 44, CreditSections[I].Tab, [this, I] { CreditsTab = I; }, I == CreditsTab, false, 13);
    }

    const FCreditsSection& Sec = CreditSections[CreditsTab];
    D.Label(194, 272, Sec.Title, 21, Gold, 2, 0, 970);
    D.Box(194, 298, 972, 1, LineColor);

    float Y = 330.f;
    for (const FCreditsEntry& E : Sec.Entries)
    {
        if (Y > 685.f) break;
        D.Jewel(202, Y, 4, Teal);
        D.Label(218, Y, E.Heading, 15, Teal, 1, 0, 940);
        Y = D.Wrap(218, Y + 28.f, 942.f, E.Body, 14, Paper) + 14.f;
    }

    D.Box(188, 708, 984, 1, LineColor);
    D.Label(194, 742, TEXT("Edit Credits anytime in Plugins/CartyxPartner/Resources/Title/Credits.json"), 12, Grey, 0, 0, 740);
    D.Button(1038, 722, 134, 42, TEXT("Close"), [this]
    {
        OpenScreen(ReturnScreen, EGameScreen::Title);
    }, false, true, 13);
}

void SPartnerPanel::DrawPauseMenu(FPage& D)
{
    D.Box(-1600, -900, 4560, 2650, Fade(Black, 0.64f));
    D.Frame(430, 122, 500, 606, Fade(Dark, 0.96f), Bronze);
    D.Box(431, 123, 498, 3, Gold);

    D.Label(430, 168, TEXT("PAUSED"), 12, Gold, 1, 500);
    D.Label(430, 206, TEXT("Cartyx"), 30, Paper, 2, 500);
    D.Label(430, 238, TEXT("Episode 1 - Gaa-wanishingig Abinoojiinyag"), 12, Gold, 2, 500, 460);
    D.Box(476, 260, 408, 1, LineColor);
    D.Label(430, 282, Sheet.P.Name + TEXT("   ·   ") + Street.District(), 13, Teal, 1, 500, 460);

    float Y = 314.f;
    const float X = 486.f, W = 388.f, H = 48.f, Gap = 12.f;

    D.Button(X, Y, W, H, TEXT("Resume Journey"), [this]
    {
        Paused = false;
        ClearInput();
    }, false, true, 15);
    Y += H + Gap;

    D.Button(X, Y, W, H, TEXT("Save Game"), [this]
    {
        if (Street.Save())
        {
            SavedAt = Street.Clock;
            RefreshSaves();
            ShowStatus(TEXT("Journey saved to ") + Sheet.P.Name);
        }
        else ShowStatus(TEXT("Unable to save progress."));
    }, false, false, 14);
    Y += H + Gap;

    D.Button(X, Y, W, H, TEXT("Load Game"), [this]
    {
        RefreshSaves();
        LoadPage = 0;
        DeleteConfirmId.Empty();
        OpenScreen(EGameScreen::LoadGame, EGameScreen::Playing);
    }, false, false, 14);
    Y += H + Gap;

    D.Button(X, Y, W, H, TEXT("Settings"), [this]
    {
        RebindKeyAction = -1;
        RebindPadAction = -1;
        OpenScreen(EGameScreen::Settings, EGameScreen::Playing);
    }, false, false, 14);
    Y += H + Gap;

    D.Button(X, Y, W, H, TEXT("Return to Title Screen"), [this]
    {
        ReturnToTitle(true);
    }, false, false, 14);
    Y += H + Gap;

    D.Button(X, Y, W, H, TEXT("Save & Quit to Desktop"), [this]
    {
        ExitPreview();
    }, false, false, 14);

    if (FPlatformTime::Seconds() < StatusUntil && !StatusBanner.IsEmpty())
        D.Label(430, 696, StatusBanner, 13, Gold, 1, 500, 460);
}
}
