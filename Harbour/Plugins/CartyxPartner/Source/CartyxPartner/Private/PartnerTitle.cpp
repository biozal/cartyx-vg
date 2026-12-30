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

    // Crisp gothic carved stone border inspired by the original Cartyx TTRPG crest frame.
    D.Box(0, 0, 1360, 12, Outer);
    D.Box(0, 838, 1360, 12, Outer);
    D.Box(0, 0, 12, 850, Outer);
    D.Box(1348, 0, 12, 850, Outer);

    D.Box(4, 4, 1352, 8, StoneDark);
    D.Box(4, 838, 1352, 8, StoneDark);
    D.Box(4, 4, 8, 842, StoneDark);
    D.Box(1348, 4, 8, 842, StoneDark);

    D.Box(6, 6, 1348, 4, StoneMid);
    D.Box(6, 840, 1348, 4, StoneMid);
    D.Box(6, 6, 4, 838, StoneMid);
    D.Box(1350, 6, 4, 838, StoneMid);

    // Subtle moonlight bevel along inner top/left and warm bronze inner hairline
    D.Box(10, 10, 1340, 2, StoneLight);
    D.Box(10, 10, 2, 830, StoneLight);
    D.Box(14, 14, 1332, 1, Fade(TrimGold, .62f));
    D.Box(14, 835, 1332, 1, Fade(TrimGold, .62f));
    D.Box(14, 14, 1, 822, Fade(TrimGold, .62f));
    D.Box(1345, 14, 1, 822, Fade(TrimGold, .62f));

    // Four chamfered gothic stone corner medallions with gold rivets
    const float CX[4] = {0, 1322, 0, 1322};
    const float CY[4] = {0, 0, 812, 812};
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
    D.Box(-1600, -900, 4560, 2650, Black);
    const double Time = FPlatformTime::Seconds();

    // 1. Open ocean at night under moonlight and stars (zero land anywhere)
    //    Positioned slightly up-right so the giant full moon floats majestically above Sandra & Joey
    //    while the ship's mast and rigging rise cleanly all the way off the top frame border!
    if (Art.HasEp1TitleArt && Art.Ep1SeaBackdrop.Texture.IsValid())
    {
        const float W = 1580.f, H = 888.f;
        const float DriftX = float(FMath::Sin(Time * 0.08) * 4.0);
        D.Box(-20.f + DriftX, -48.f, W, H, Ink::White, &Art.Ep1SeaBackdrop.Brush);
    }
    else
    {
        for (int I = 0; I < 40; ++I)
        {
            const float T = I / 40.f;
            D.Box(0, I * 22.f, 1360, 22.f, FMath::Lerp(Hex(TEXT("071022")), Hex(TEXT("13243f")), T));
        }
    }

    // 2. Soft circular breathing moonlight halo around the giant full moon (zero square edges)
    const float MoonPulse = 0.018f + 0.010f * float(FMath::Sin(Time * 0.85));
    const float MoonX = 1118.f, MoonY = 192.f;
    for (int Ring = 0; Ring < 3; ++Ring)
    {
        const float R = 148.f + Ring * 46.f;
        const Ink Halo = Fade(Hex(TEXT("dbe8ff")), MoonPulse * (1.f - Ring * 0.28f));
        constexpr int Slices = 20;
        for (int S = -Slices; S < Slices; ++S)
        {
            const float Y0 = float(S) / float(Slices);
            const float Y1 = float(S + 1) / float(Slices);
            const float Mid = 0.5f * (Y0 + Y1);
            const float HalfW = FMath::Sqrt(FMath::Max(0.f, 1.f - Mid * Mid)) * R;
            D.Box(MoonX - HalfW, MoonY + Y0 * R, HalfW * 2.f, (Y1 - Y0) * R, Halo);
        }
    }

    // 3. Twinkling stars in the upper starry night sky
    struct FStar { float X, Y, Size, Phase, Speed; bool Warm; };
    static constexpr FStar Stars[] = {
        {64, 52, 2.5f, 0.3f, 2.1f, false},  {122, 86, 2.0f, 1.7f, 1.6f, true},
        {178, 42, 3.0f, 2.9f, 2.4f, false}, {244, 98, 2.0f, 4.1f, 1.8f, false},
        {302, 60, 2.5f, 0.9f, 2.7f, true},  {368, 38, 2.0f, 3.4f, 1.5f, false},
        {426, 82, 3.0f, 5.0f, 2.2f, false}, {496, 48, 2.0f, 1.2f, 2.9f, true},
        {554, 96, 2.5f, 2.4f, 1.9f, false}, {622, 54, 2.0f, 4.6f, 2.3f, false},
        {688, 78, 3.0f, 0.5f, 1.7f, true},  {746, 44, 2.0f, 3.1f, 2.6f, false},
        {826, 62, 2.5f, 5.5f, 2.0f, false}, {912, 42, 3.0f, 1.8f, 2.5f, true},
        {1152, 56, 3.0f, 0.7f, 2.2f, false},{1208, 94, 2.0f, 2.8f, 1.8f, true},
        {1262, 48, 2.5f, 4.2f, 2.4f, false},{1312, 86, 2.0f, 1.1f, 2.0f, false},
        {114, 152, 2.0f, 3.7f, 1.6f, false},{226, 178, 2.0f, 0.4f, 2.3f, true},
        {344, 146, 2.5f, 2.1f, 1.9f, false},{468, 168, 2.0f, 4.9f, 2.1f, false},
        {588, 142, 2.0f, 1.5f, 2.5f, true}, {664, 184, 2.5f, 3.8f, 1.7f, false},
        {1196, 154, 2.5f, 0.2f, 2.2f, false},{1288, 168, 2.0f, 2.6f, 1.9f, true},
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

    // Subtle occasional shooting star
    const double MeteorCycle = FMath::Fmod(Time, 13.0);
    if (MeteorCycle > 1.4 && MeteorCycle < 2.15)
    {
        const float MT = float((MeteorCycle - 1.4) / 0.75);
        const float MX = FMath::Lerp(540.f, 180.f, MT);
        const float MY = FMath::Lerp(52.f, 188.f, MT);
        const float Alpha = FMath::Sin(MT * PI) * 0.75f;
        for (int Seg = 0; Seg < 8; ++Seg)
        {
            const float Back = Seg * 6.5f;
            D.Box(MX + Back * 1.4f, MY - Back * 0.55f, 3.5f - Seg * 0.3f, 2.f,
                  Fade(Hex(TEXT("eaf5ff")), Alpha * (1.f - Seg / 8.f)));
        }
    }

    // 4. Live animated ocean ripples & moonlit shimmer moving across the open sea below the horizon
    for (int I = 0; I < 16; ++I)
    {
        const float Depth = float(I) / 15.f;
        const float Y = 540.f + Depth * Depth * 265.f;
        const float Speed = 24.f + Depth * 78.f;
        const float Span = 1520.f;
        const float Phase = float(FMath::Frac(I * 0.317 + Time * double(Speed) / double(Span)));
        const float X = 1440.f - Phase * Span;
        const float WaveW = 68.f + Depth * 140.f;
        const float WaveH = 2.f + Depth * 3.f;
        D.Box(X, Y, WaveW, WaveH, Fade(Hex(TEXT("7fb4cc")), 0.10f + Depth * 0.10f));
        D.Box(X + 14.f, Y + WaveH, WaveW * 0.7f, WaveH * 0.8f, Fade(Hex(TEXT("0b1c2e")), 0.16f + Depth * 0.10f));
    }
    // Shimmering vertical silver-gold moonlight path rippling on the open ocean
    for (int I = 0; I < 14; ++I)
    {
        const float T = float(I) / 13.f;
        const float Y = 542.f + T * 262.f;
        const float Wobble = float(FMath::Sin(Time * (2.4 + T * 1.6) + I * 1.7)) * (16.f + T * 26.f);
        const float GlowW = 28.f + T * 72.f + float(FMath::Cos(Time * 3.1 + I)) * 12.f;
        const float Alpha = (0.14f + 0.12f * float(0.5 + 0.5 * FMath::Sin(Time * 3.5 + I * 2.1))) * (1.f - T * 0.25f);
        D.Box(MoonX - GlowW * 0.5f + Wobble, Y, GlowW, 2.f + T * 2.f, Fade(Hex(TEXT("fff2cc")), Alpha));
    }

    // 5. Ship bow on the open sea with Adam, Sandra & Joey — choreographed gaze, blinks & hug!
    //    Loop (13.6s):
    //      0.0 -  4.0s : Look up at moonlight & stars (blinks at 1.60s & 3.35s)
    //      4.0 -  6.6s : Look down warmly at each other (blink at 5.25s)
    //      6.6 - 10.6s : Joey hugs Sandra tenderly (peaceful eyes-closed 7.65-8.55s, blink 9.85s)
    //     10.6 - 12.1s : Warm glance at each other (blink at 11.35s)
    //     12.1 - 13.6s : Return to looking up at the moonlight & stars
    int Pose = 0;
    if (TitlePoseOverride >= 0 && TitlePoseOverride < 6)
    {
        Pose = TitlePoseOverride;
    }
    else
    {
        const double Cycle = FMath::Fmod(Time, 13.6);
        if (Cycle < 4.0)
        {
            const bool Blink = (Cycle >= 1.60 && Cycle < 1.77) || (Cycle >= 3.35 && Cycle < 3.52);
            Pose = Blink ? 1 : 0;
        }
        else if (Cycle < 6.6)
        {
            const bool Blink = (Cycle >= 5.25 && Cycle < 5.42);
            Pose = Blink ? 3 : 2;
        }
        else if (Cycle < 10.6)
        {
            const bool Blink = (Cycle >= 7.65 && Cycle < 8.55) || (Cycle >= 9.85 && Cycle < 10.02);
            Pose = Blink ? 5 : 4;
        }
        else if (Cycle < 12.1)
        {
            const bool Blink = (Cycle >= 11.35 && Cycle < 11.52);
            Pose = Blink ? 3 : 2;
        }
        else
        {
            Pose = 0;
        }
    }

    if (Art.HasEp1TitleArt && Art.Ep1ShipBow[Pose].Texture.IsValid())
    {
        // Gentle ocean-swell heave & surge as the ship sails forward over dark open water.
        // Full-height framing keeps the mast & rigging exiting cleanly past the top border!
        const float HeaveY = float(FMath::Sin(Time * 1.15) * 6.5 + FMath::Sin(Time * 2.05) * 1.8);
        const float SurgeX = float(FMath::Cos(Time * 0.80) * 3.0);
        const float ShipW = 1476.f;
        const float ShipH = 830.f;
        const float ShipX = 48.f + SurgeX;
        const float ShipY = -12.f + HeaveY;

        D.Box(ShipX, ShipY, ShipW, ShipH, Ink::White, &Art.Ep1ShipBow[Pose].Brush);

        // Soft warm breathing candlelight halo around the brass bow lantern
        const float LanternX = ShipX + ShipW * 0.868f;
        const float LanternY = ShipY + ShipH * 0.415f;
        const float Flicker = 0.068f + 0.028f * float(FMath::Sin(Time * 6.3) * FMath::Cos(Time * 2.9));
        for (int Ring = 0; Ring < 4; ++Ring)
        {
            const float R = 24.f + Ring * 26.f;
            const Ink Glow = Fade(Hex(TEXT("ffd47a")), Flicker * (1.f - Ring * 0.22f));
            constexpr int Slices = 12;
            for (int S = -Slices; S < Slices; ++S)
            {
                const float Y0 = float(S) / float(Slices);
                const float Y1 = float(S + 1) / float(Slices);
                const float Mid = 0.5f * (Y0 + Y1);
                const float HalfW = FMath::Sqrt(FMath::Max(0.f, 1.f - Mid * Mid)) * R;
                D.Box(LanternX - HalfW, LanternY + Y0 * R, HalfW * 2.f, (Y1 - Y0) * R, Glow);
            }
        }

        // Foreground ocean swells & bow-wave foam gliding past the waterline so the ship sits IN the sea
        for (int Band = 0; Band < 5; ++Band)
        {
            const float Y = 796.f + Band * 12.f;
            const float Shift = float(FMath::Fmod(Time * (62.0 + Band * 18.0) + Band * 190.0, 420.0));
            D.Box(0, Y, 1360, 14.f, Fade(Hex(TEXT("0a1d2e")), 0.42f + Band * 0.11f));
            for (int Crest = 0; Crest < 4; ++Crest)
            {
                const float CX = 1420.f - FMath::Fmod(Shift + Crest * 360.f, 1520.f);
                const float CW = 90.f + Band * 28.f;
                D.Box(CX, Y + 1.f, CW, 2.5f, Fade(Hex(TEXT("b7dce8")), 0.22f - Band * 0.02f));
            }
        }
        // Subtle silver-white sea spray glancing off the wooden prow on right
        for (int Drop = 0; Drop < 6; ++Drop)
        {
            const float Life = float(FMath::Frac(Time * 0.85 + Drop * 0.167));
            const float SprayX = ShipX + ShipW * 0.84f - Life * 150.f;
            const float SprayY = 804.f - FMath::Sin(Life * PI) * (18.f + (Drop % 3) * 10.f);
            const float Alpha = FMath::Sin(Life * PI) * 0.48f;
            D.Box(SprayX, SprayY, 5.f - Life * 2.f, 3.f, Fade(Hex(TEXT("d6eef7")), Alpha));
        }
    }

    if (Dimmed)
    {
        D.Box(0, 0, 1360, 850, Fade(Black, 0.68f));
    }
    else
    {
        // Soft seamless left-side gradient veil so the logo, subtitle & menu read effortlessly
        // while keeping Adam, Sandra, Joey, the moon, and open sea vivid and unobstructed.
        for (int Step = 0; Step < 62; ++Step)
        {
            const float T = Step / 62.f;
            const float Alpha = 0.66f * (1.f - T) * (1.f - T);
            D.Box(Step * 10.f, 0, 10.f, 850, Fade(Black, Alpha));
        }
        // Soft seamless bottom footer vignette
        for (int Step = 0; Step < 20; ++Step)
        {
            const float T = Step / 20.f;
            D.Box(0, 750.f + Step * 5.f, 1360, 5.f, Fade(Black, 0.54f * T));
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
