#pragma once
#include "CoreMinimal.h"
#include "PartnerSky.h"
#include "PartnerArt.h"
#include "PartnerMotion.inl"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace Crew
{
class SChunkExplorerOverlay;

struct FChunkBuildingInfo
{
    FString Id;
    FString Name;
    FString Street;
    double X0 = 0.0, X1 = 0.0, Y0 = 0.0, Y1 = 0.0, ZBase = 0.0, ZTop = 0.0;
};

// High-Resolution 1840s Boston Mariner's Compass & Street Map (smooth 96-seg brass bezel, degree ticks,
// real harbor/land split, building footprints, AND crisp street, wharf & landmark labels!)
class SChunkMiniMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SChunkMiniMap) {}
    SLATE_END_ARGS()

    FVector PlayerPos = FVector::ZeroVector;
    const TArray<FChunkBuildingInfo>* Buildings = nullptr;
    int32 ChunkIdx = 1;

    void Construct(const FArguments&) { SetVisibility(EVisibility::HitTestInvisible); }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(296.f, 296.f); }

    int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&,
                  FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const FVector2D Sz = G.GetLocalSize();
        const FVector2D Center = Sz * 0.5f;
        const float Radius = FMath::Min(Sz.X, Sz.Y) * 0.455f;
        const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
        const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const FSlateFontInfo StreetFont = FCoreStyle::GetDefaultFontStyle("Bold", 8);
        const FSlateFontInfo LandmarkFont = FCoreStyle::GetDefaultFontStyle("Bold", 8);
        const FSlateFontInfo CardinalFont = FCoreStyle::GetDefaultFontStyle("Bold", 10);

        constexpr float Scale = 0.0155f; // crisp zoomed-in pixels per cm
        auto ToMap = [&](double WX, double WY) -> FVector2D
        {
            return Center + FVector2D(float(WY - PlayerPos.Y) * Scale, -float(WX - PlayerPos.X) * Scale);
        };
        auto InDisc = [&](FVector2D P, float Pad = 8.f) -> bool
        {
            return FVector2D::DistSquared(P, Center) <= (Radius - Pad) * (Radius - Pad);
        };
        auto ClampDisc = [&](FVector2D P, float Pad = 10.f) -> FVector2D
        {
            FVector2D V = P - Center;
            const float L = V.Size();
            if (L > Radius - Pad && L > 0.001f) V *= (Radius - Pad) / L;
            return Center + V;
        };

        // 1. Crisp circular compass card background (Chunk #1: Harbor/Land split; Chunk #2: Boston Common & Public Garden!)
        const float ShoreY = ToMap(0.0, PlayerPos.Y).Y;
        constexpr float StepY = 2.0f;
        for (float dy = -Radius + 1.f; dy <= Radius - 1.f; dy += StepY)
        {
            const float HalfW = FMath::Sqrt(FMath::Max(0.f, Radius * Radius - dy * dy));
            const float Py = Center.Y + dy;
            const bool IsHarbor = (ChunkIdx == 1 && Py > ShoreY);
            const FLinearColor RowCol = IsHarbor
                ? FLinearColor(0.032f, 0.068f, 0.125f, 0.90f)
                : FLinearColor(0.075f, 0.082f, 0.095f, 0.90f);
            FSlateDrawElement::MakeBox(Out, Layer,
                G.ToPaintGeometry(FVector2D(HalfW * 2.f, StepY + 0.5f), FSlateLayoutTransform(FVector2D(Center.X - HalfW, Py - StepY * 0.5f))),
                White, ESlateDrawEffect::None, RowCol);
        }

        // 2. Chunk #1 shoreline OR Chunk #2 Boston Common/Public Garden OR Chunk #3 Beacon Hill Squares!
        auto DrawParkRect = [&](double X0, double X1, double Y0, double Y1, const FLinearColor& Col)
        {
            const FVector2D P0 = ToMap(X1, Y0);
            const FVector2D P1 = ToMap(X0, Y1);
            const FVector2D CMin = Center - FVector2D(Radius - 6.f, Radius - 6.f);
            const FVector2D CMax = Center + FVector2D(Radius - 6.f, Radius - 6.f);
            const FVector2D A(FMath::Clamp(P0.X, CMin.X, CMax.X), FMath::Clamp(P0.Y, CMin.Y, CMax.Y));
            const FVector2D B(FMath::Clamp(P1.X, CMin.X, CMax.X), FMath::Clamp(P1.Y, CMin.Y, CMax.Y));
            if (B.X > A.X + 1.f && B.Y > A.Y + 1.f)
            {
                FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(B - A, FSlateLayoutTransform(A)),
                    White, ESlateDrawEffect::None, Col);
            }
        };
        if (ChunkIdx == 1)
        {
            if (FMath::Abs(ShoreY - Center.Y) < Radius - 4.f)
            {
                const float HalfW = FMath::Sqrt(FMath::Max(0.f, (Radius - 2.f) * (Radius - 2.f) - (ShoreY - Center.Y) * (ShoreY - Center.Y)));
                TArray<FVector2D> ShorePts = { FVector2D(Center.X - HalfW, ShoreY), FVector2D(Center.X + HalfW, ShoreY) };
                FSlateDrawElement::MakeLines(Out, Layer + 1, G.ToPaintGeometry(), ShorePts, ESlateDrawEffect::None,
                    FLinearColor(0.55f, 0.62f, 0.72f, 0.85f), true, 2.0f);
            }
        }
        else if (ChunkIdx == 2)
        {
            DrawParkRect(7000, 13600, -6100, 5300, FLinearColor(0.08f, 0.22f, 0.11f, 0.82f));   // Boston Common
            DrawParkRect(14600, 18600, -5600, 4800, FLinearColor(0.09f, 0.26f, 0.13f, 0.82f));  // Public Garden
            DrawParkRect(9100, 11100, -200, 1600, FLinearColor(0.08f, 0.26f, 0.44f, 0.92f));    // Frog Pond
            DrawParkRect(15800, 17200, -2400, 2400, FLinearColor(0.08f, 0.26f, 0.44f, 0.92f));  // Public Garden Lagoon
        }
        else if (ChunkIdx == 3)
        {
            DrawParkRect(1150, 2950, -950, 950, FLinearColor(0.08f, 0.24f, 0.12f, 0.85f));      // Pemberton Square Green
            DrawParkRect(11380, 13380, -950, 1150, FLinearColor(0.08f, 0.24f, 0.12f, 0.85f));   // Louisburg Square Oval Park
        }
        else if (ChunkIdx == 4)
        {
            DrawParkRect(11380, 13680, -4650, -2900, FLinearColor(0.08f, 0.24f, 0.12f, 0.85f)); // Hospital Green
            DrawParkRect(14850, 18500, -9000, 9000, FLinearColor(0.06f, 0.22f, 0.38f, 0.90f));  // Charles River!
            DrawParkRect(18500, 24000, -9000, 9000, FLinearColor(0.08f, 0.20f, 0.10f, 0.85f));  // East Cambridge Shore
        }

        // 3. Draw every building & landmark footprint right on the compass map!
        if (Buildings)
        {
            for (const auto& B : *Buildings)
            {
                const FVector2D P0 = ToMap(B.X1, B.Y0);
                const FVector2D P1 = ToMap(B.X0, B.Y1);
                const FVector2D Mid = (P0 + P1) * 0.5f;
                if (!InDisc(Mid, 12.f)) continue;
                const FVector2D BSize(FMath::Max(3.f, P1.X - P0.X), FMath::Max(3.f, P1.Y - P0.Y));
                const bool IsLandmark = B.Id.StartsWith(TEXT("B"));
                const FLinearColor Fill = IsLandmark
                    ? FLinearColor(0.76f, 0.60f, 0.28f, 0.82f)
                    : FLinearColor(0.42f, 0.26f, 0.22f, 0.78f);
                FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(BSize, FSlateLayoutTransform(P0)),
                    White, ESlateDrawEffect::None, Fill);
            }
        }

        // 4. Crisp 1840s Boston Wharves, Streets & Park Paths (clipped cleanly to the compass disc)
        struct FSeg { double X0, Y0, X1, Y1; bool Wharf; };
        static const FSeg SegsChunk1[] = {
            {-3800,     0,    0,     0, true},  // Long Wharf
            {-1950,     0,-1950,  1850, true},  // T Wharf Neck
            {-3100,  1850,-1400,  1850, true},  // T Wharf
            {-2150,  3550,    0,  3550, true},  // City Wharf
            {-3500, -2350,    0, -2350, true},  // Central Wharf
            {-2900, -4700,    0, -4700, true},  // India Wharf
            {    0,     0, 9550,     0, false}, // State St. -> Old State House
            {  480, -6800,  480,  5800, false}, // Commercial / India St.
            { 3850, -6200, 3850,  5600, false}, // Merchants Row / Broad St.
            { 5700, -6000, 5700,  5600, false}, // Kilby / Exchange St.
            { 9100, -6400, 9100,  4600, false}, // Washington St. / Dock Sq.
            {15000, -7600,15000,  2800, false}, // Tremont St.
            {  480,  1820, 6200,  1820, false}, // South Market St.
            {  480,  4300, 6200,  4300, false}, // North Market St.
            {  480, -3950, 9300, -3950, false}, // Milk St.
            { 3850, -1450, 9300, -1450, false}, // Water St.
            { 9100,  1150,15000,  1150, false}, // Court St.
            { 9100, -5100,15000, -5100, false}, // School St.
        };
        static const FSeg SegsChunk2[] = {
            {  650, -6600,  650,  5600, false}, // Washington St.
            { 3620, -6600, 3620,  5800, false}, // Tremont St.
            { 6700, -6100, 6700,  5300, true},  // Tremont St. Mall
            {14100, -6600,14100,  5600, false}, // Charles St.
            {  650,  2650,14100,  2650, false}, // Bromfield / Park St. Mall
            {  650,  -300, 3620,  -300, false}, // Winter St.
            {  650, -1400, 3620, -1400, false}, // Temple Place
            {  650, -3600,13600, -3600, false}, // West St. & South Common walk
            {  650, -6400,14100, -6400, false}, // Boylston St.
            { 7000,  5600,14100,  5600, false}, // Beacon St.
            { 6700,   700, 9100,   700, true},  // Common path -> Frog Pond
            {11100,     0,18200,     0, true},  // Frog Pond -> Charles St. -> Public Garden Footbridge!
            {10220, -6100,10220,  5300, true},  // North-South Common walk
        };
        static const FSeg SegsChunk3[] = {
            {  620, -4500,  620,  4600, false}, // Somerset / Tremont St.
            { 3600, -4500, 3600,  4600, false}, // Bowdoin St.
            { 6850, -4500, 6850,  4800, false}, // Joy St. / State House Plaza
            {10550, -4500,10550,  4800, false}, // Mt. Vernon & Walnut St.
            {14100, -4500,14100,  4800, false}, // Charles St.
            {  620, -2850,14100, -2850, false}, // Beacon / Acorn St.
            {  620,     0,14100,     0, false}, // Pemberton -> State House -> Louisburg
            {  620,  2600,14100,  2600, false}, // Cambridge / Pinckney St.
            { 1150,     0, 2950,     0, true},  // Pemberton Sq. walk
            {11380,   100,13380,   100, true},  // Louisburg Sq. walk
        };
        static const FSeg SegsChunk4[] = {
            {  620, -4600,  620,  4600, false}, // Hanover St. & Bowdoin Sq.
            { 3600, -4600, 3600,  4600, false}, // Merrimac & Portland St.
            { 6850, -4600, 6850,  4600, false}, // Chambers, Green & Leverett St.
            {10550, -4600,10550,  4600, false}, // Blossom & Causeway St.
            {14300, -4600,14300,  4600, false}, // Charles River Embankment
            {  620, -1850,10550, -1850, false}, // Green / Allen St.
            {  620,  1400,14300,  1400, false}, // Travers / Friend St.
            {11380, -3775,13680, -3775, true},  // Hospital Green walk
            {14800,  -120,18500,  -120, true},  // Canal Bridge (1809)
            {14800,  3540,18500,  3540, true},  // Lowell R.R. & Warren Bridge (1828)
        };
        const FSeg* SegsPtr = (ChunkIdx == 4) ? SegsChunk4 : ((ChunkIdx == 3) ? SegsChunk3 : ((ChunkIdx == 2) ? SegsChunk2 : SegsChunk1));
        const int32 SegsNum = (ChunkIdx == 4) ? UE_ARRAY_COUNT(SegsChunk4) : ((ChunkIdx == 3) ? UE_ARRAY_COUNT(SegsChunk3) : ((ChunkIdx == 2) ? UE_ARRAY_COUNT(SegsChunk2) : UE_ARRAY_COUNT(SegsChunk1)));
        for (int32 si = 0; si < SegsNum; ++si)
        {
            const auto& S = SegsPtr[si];
            const FVector2D A = ToMap(S.X0, S.Y0);
            const FVector2D B = ToMap(S.X1, S.Y1);
            TArray<FVector2D> Pts;
            for (int k = 0; k <= 24; ++k)
            {
                const FVector2D P = FMath::Lerp(A, B, float(k) / 24.f);
                if (InDisc(P, 5.f)) Pts.Add(P);
                else if (Pts.Num() >= 2)
                {
                    FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None,
                        S.Wharf ? FLinearColor(0.74f, 0.58f, 0.36f, 0.95f) : FLinearColor(0.84f, 0.86f, 0.92f, 0.92f),
                        true, S.Wharf ? 5.0f : 4.2f);
                    Pts.Reset();
                }
                else Pts.Reset();
            }
            if (Pts.Num() >= 2)
            {
                FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None,
                    S.Wharf ? FLinearColor(0.74f, 0.58f, 0.36f, 0.95f) : FLinearColor(0.84f, 0.86f, 0.92f, 0.92f),
                    true, S.Wharf ? 5.0f : 4.2f);
            }
        }

        // 5. Crisp Street, Wharf, Park & Major Landmark Labels right on the compass card!
        struct FMapLabel { double X, Y; const TCHAR* Text; bool IsLandmark; };
        static const FMapLabel LabelsC1[] = {
            {-2250,     0, TEXT("Long Whf"),     false},
            {-2300,  1850, TEXT("T Whf"),        false},
            {-1250,  3550, TEXT("City Whf"),     false},
            {-2050, -2350, TEXT("Central Whf"),  false},
            {-1750, -4700, TEXT("India Whf"),    false},
            {  520, -4150, TEXT("India St"),     false},
            {  520,  1200, TEXT("Commercial"),   false},
            { 2800,     0, TEXT("State St"),     false},
            { 6800,     0, TEXT("State St"),     false},
            { 3850, -3950, TEXT("Broad St"),     false},
            { 3850,  1050, TEXT("Merchants"),    false},
            { 5700, -3600, TEXT("Kilby St"),     false},
            { 5700,  1100, TEXT("Exchange"),     false},
            { 3200,  1820, TEXT("S. Market"),    false},
            { 3200,  4300, TEXT("N. Market"),    false},
            { 9100, -2400, TEXT("Washington"),   false},
            { 9100,  2600, TEXT("Dock Sq"),      false},
            {10850, -1480, TEXT("Court Sq"),     false},
            {11200, -5100, TEXT("School St"),    false},
            {15000, -3200, TEXT("Tremont St"),   false},
            { 2265, -2050, TEXT("Custom Ho."),   true},
            { 3295,  3046, TEXT("Quincy Mkt"),   true},
            { 7360,  3046, TEXT("Faneuil Hall"), true},
            {10100,     0, TEXT("Old State"),    true},
            {12350, -1480, TEXT("Court Ho."),    true},
            {12800, -3520, TEXT("King's Chapel"),true},
            {12850, -6480, TEXT("Tremont Thtr"), true},
            {16250, -4750, TEXT("Tremont Ho."),  true},
        };
        static const FMapLabel LabelsC2[] = {
            {  650,  1800, TEXT("Washington"),   false},
            {  650, -3200, TEXT("Washington"),   false},
            { 3620,  2200, TEXT("Tremont St"),   false},
            { 3620, -2800, TEXT("Tremont St"),   false},
            { 6700,  -800, TEXT("Tremont Mall"), false},
            {14100,   600, TEXT("Charles St"),   false},
            {10200, -6300, TEXT("Boylston St"),  false},
            {10200,  5550, TEXT("Beacon St"),    false},
            { 2180,  3750, TEXT("Old South"),    true},
            { 1750,  1150, TEXT("Bromfield"),    true},
            { 1750, -1450, TEXT("Marlboro'"),    true},
            { 1870, -3300, TEXT("Lion Thtr"),    true},
            { 2150, -5350, TEXT("Boylston Mkt"), true},
            { 5230,  3550, TEXT("Park St Ch."),  true},
            { 5230,   650, TEXT("St. Paul's"),   true},
            { 5130, -2250, TEXT("Masonic"),      true},
            {10100,   700, TEXT("Frog Pond"),    true},
            {10850, -2150, TEXT("Great Elm"),    true},
            {16500,     0, TEXT("Public Gdn"),   true},
        };
        static const FMapLabel LabelsC3[] = {
            {  620, -2400, TEXT("Somerset St"),  false},
            { 3600,  -900, TEXT("Bowdoin St"),   false},
            { 6850, -1000, TEXT("Joy St"),       false},
            {10550, -1200, TEXT("Mt. Vernon"),   false},
            {12300, -2850, TEXT("Acorn St"),     false},
            {14100, -1200, TEXT("Charles St"),   false},
            { 9500,  3400, TEXT("Cambridge St"), false},
            { 2050,     0, TEXT("Pemberton Sq"), true},
            { 5230,  3550, TEXT("Bowdoin Ch."),  true},
            { 8750,   600, TEXT("State House"),  true},
            { 8250, -1950, TEXT("Hancock Ho."),  true},
            {12380,   100, TEXT("Louisburg Sq"), true},
            {12350,  3350, TEXT("West Church"),  true},
            {15750,   400, TEXT("Charles Mtg"),  true},
        };
        static const FMapLabel LabelsC4[] = {
            {  620, -2800, TEXT("Hanover St"),   false},
            { 3600, -2200, TEXT("Merrimac St"),  false},
            { 3600,   600, TEXT("Portland St"),  false},
            { 6850,   200, TEXT("Leverett St"),  false},
            { 6850, -3400, TEXT("Chambers St"),  false},
            {10550,   800, TEXT("Causeway St"),  false},
            {16600,  -120, TEXT("Canal Bridge"), false},
            {16600,  3540, TEXT("Warren Br."),   false},
            { 1920,  -350, TEXT("American Ho."), true},
            { 5240,  2380, TEXT("Nat'l Theatre"),true},
            { 8600, -1820, TEXT("Green St Ch."), true},
            { 8580,  2640, TEXT("Leverett Jail"),true},
            {12360, -1480, TEXT("M.G.H."),       true},
            {12420,  3540, TEXT("Lowell Depot"), true},
        };
        const FMapLabel* LblPtr = (ChunkIdx == 4) ? LabelsC4 : ((ChunkIdx == 3) ? LabelsC3 : ((ChunkIdx == 2) ? LabelsC2 : LabelsC1));
        const int32 LblNum = (ChunkIdx == 4) ? UE_ARRAY_COUNT(LabelsC4) : ((ChunkIdx == 3) ? UE_ARRAY_COUNT(LabelsC3) : ((ChunkIdx == 2) ? UE_ARRAY_COUNT(LabelsC2) : UE_ARRAY_COUNT(LabelsC1)));
        for (int32 li = 0; li < LblNum; ++li)
        {
            const auto& L = LblPtr[li];
            const FVector2D P = ToMap(L.X, L.Y);
            if (!InDisc(P, 26.f)) continue;
            const FString Str(L.Text);
            const FSlateFontInfo& Fnt = L.IsLandmark ? LandmarkFont : StreetFont;
            const FVector2D TSz = Measure->Measure(Str, Fnt);
            const FVector2D PadSz = TSz + FVector2D(6.f, 2.f);
            const FVector2D TL = P - PadSz * 0.5f;
            FSlateDrawElement::MakeBox(Out, Layer + 3, G.ToPaintGeometry(PadSz, FSlateLayoutTransform(TL)),
                White, ESlateDrawEffect::None,
                L.IsLandmark ? FLinearColor(0.16f, 0.10f, 0.04f, 0.84f) : FLinearColor(0.03f, 0.05f, 0.09f, 0.78f));
            FSlateDrawElement::MakeText(Out, Layer + 4, G.ToPaintGeometry(TSz, FSlateLayoutTransform(TL + FVector2D(3.f, 1.f))),
                Str, Fnt, ESlateDrawEffect::None,
                L.IsLandmark ? FLinearColor(0.98f, 0.86f, 0.52f, 1.f) : FLinearColor(0.88f, 0.93f, 0.98f, 0.96f));
        }

        // 6. Objective beacon clamped to bezel (C1: King's Chapel; C2: Frog Pond; C3: State House; C4: MGH!)
        const FVector2D BeaconP = ClampDisc(
            (ChunkIdx == 4) ? ToMap(12360.0, -1480.0) : ((ChunkIdx == 3) ? ToMap(8750.0, 600.0) : ((ChunkIdx == 2) ? ToMap(10100.0, 700.0) : ToMap(12800.0, -3520.0))), 12.f);
        FSlateDrawElement::MakeBox(Out, Layer + 5,
            G.ToPaintGeometry(FVector2D(8.f, 8.f), FSlateLayoutTransform(BeaconP - FVector2D(4.f, 4.f))),
            White, ESlateDrawEffect::None, FLinearColor(0.24f, 0.96f, 0.78f, 1.f));

        // Player directional gold marker at center
        FSlateDrawElement::MakeBox(Out, Layer + 6,
            G.ToPaintGeometry(FVector2D(10.f, 10.f), FSlateLayoutTransform(Center - FVector2D(5.f, 5.f))),
            White, ESlateDrawEffect::None, FLinearColor(0.10f, 0.08f, 0.04f, 1.f));
        FSlateDrawElement::MakeBox(Out, Layer + 7,
            G.ToPaintGeometry(FVector2D(7.f, 7.f), FSlateLayoutTransform(Center - FVector2D(3.5f, 3.5f))),
            White, ESlateDrawEffect::None, FLinearColor(1.0f, 0.92f, 0.35f, 1.f));

        // 7. Smooth 96-segment double brass compass bezel + 36 degree ticks + cardinal W/E/N/S rose!
        TArray<FVector2D> OuterRing, InnerRing;
        constexpr int Segs = 96;
        OuterRing.Reserve(Segs + 1);
        InnerRing.Reserve(Segs + 1);
        for (int i = 0; i <= Segs; ++i)
        {
            const float A = float(i) * (2.f * PI / Segs);
            const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
            OuterRing.Add(Center + Dir * (Radius + 2.5f));
            InnerRing.Add(Center + Dir * (Radius - 1.5f));
        }
        for (int t = 0; t < 36; ++t)
        {
            const float A = float(t) * (2.f * PI / 36.f);
            const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
            const float Len = (t % 9 == 0) ? 9.f : ((t % 3 == 0) ? 6.f : 3.5f);
            TArray<FVector2D> Tick = { Center + Dir * (Radius - Len), Center + Dir * (Radius - 1.f) };
            FSlateDrawElement::MakeLines(Out, Layer + 7, G.ToPaintGeometry(), Tick, ESlateDrawEffect::None,
                FLinearColor(0.86f, 0.78f, 0.58f, 0.85f), true, (t % 9 == 0) ? 2.0f : 1.0f);
        }
        FSlateDrawElement::MakeLines(Out, Layer + 8, G.ToPaintGeometry(), OuterRing,
            ESlateDrawEffect::None, FLinearColor(0.88f, 0.78f, 0.54f, 0.96f), true, 3.0f);
        FSlateDrawElement::MakeLines(Out, Layer + 8, G.ToPaintGeometry(), InnerRing,
            ESlateDrawEffect::None, FLinearColor(0.45f, 0.38f, 0.24f, 0.92f), true, 1.5f);

        // Cardinal directions matching 1840 Boston orientation (+X Up = West/Beacon Hill, -X Down = East/Harbor, +Y Right = North, -Y Left = South)
        struct FCard { FVector2D Off; const TCHAR* Ch; };
        static const FCard Cards[4] = {
            { {  0.f, -(Radius + 10.f) }, TEXT("W") },
            { {  0.f,  (Radius + 10.f) }, TEXT("E") },
            { {  (Radius + 10.f), 0.f  }, TEXT("N") },
            { { -(Radius + 10.f), 0.f  }, TEXT("S") },
        };
        for (const auto& C : Cards)
        {
            const FString S(C.Ch);
            const FVector2D CSz = Measure->Measure(S, CardinalFont);
            const FVector2D P = Center + C.Off - CSz * 0.5f;
            FSlateDrawElement::MakeBox(Out, Layer + 8,
                G.ToPaintGeometry(CSz + FVector2D(6.f, 2.f), FSlateLayoutTransform(P - FVector2D(3.f, 1.f))),
                White, ESlateDrawEffect::None, FLinearColor(0.06f, 0.08f, 0.12f, 0.92f));
            FSlateDrawElement::MakeText(Out, Layer + 9, G.ToPaintGeometry(CSz, FSlateLayoutTransform(P)),
                S, CardinalFont, ESlateDrawEffect::None, FLinearColor(0.96f, 0.86f, 0.58f, 1.f));
        }

        return Layer + 10;
    }
};

// Toggleable (press L) 3D-projected floating architectural building nameplates for fast review & note-taking!
class SBuildingLabelsLayer : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBuildingLabelsLayer) {}
    SLATE_END_ARGS()

    TWeakObjectPtr<UWorld> World;
    const TArray<FChunkBuildingInfo>* Buildings = nullptr;
    FVector PlayerPos = FVector::ZeroVector;
    bool bEnabled = false;

    void Construct(const FArguments&) { SetVisibility(EVisibility::HitTestInvisible); }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(100.f, 100.f); }

    int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&,
                  FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        if (!bEnabled || !Buildings || !World.IsValid()) return Layer;
        APlayerController* PC = World->GetFirstPlayerController();
        if (!PC) return Layer;

        const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
        const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Bold", 11);
        const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const FVector2D LocalSz = G.GetLocalSize();
        const float InvScale = (G.Scale > 0.01f) ? (1.f / G.Scale) : 1.f;

        for (const auto& B : *Buildings)
        {
            const double CX = 0.5 * (B.X0 + B.X1);
            const double CY = 0.5 * (B.Y0 + B.Y1);
            const double Dist2 = FMath::Square(CX - PlayerPos.X) + FMath::Square(CY - PlayerPos.Y);
            if (Dist2 > 6200.0 * 6200.0) continue;

            // Anchor cleanly near the front roofline / mid-facade so labels stay in frame and easy to read!
            const double AnchorZ = FMath::Min(B.ZTop + 45.0, B.ZBase + 720.0);
            FVector2D ScreenPx;
            if (!PC->ProjectWorldLocationToScreen(FVector(B.X0 + 180.0, CY, AnchorZ), ScreenPx, true)) continue;
            const FVector2D Pt = ScreenPx * InvScale;
            if (Pt.X < 20.f || Pt.X > LocalSz.X - 20.f || Pt.Y < 80.f || Pt.Y > LocalSz.Y - 30.f) continue;

            const FString Text = FString::Printf(TEXT("[%s] %s"), *B.Id, *B.Name);
            const FVector2D TextSz = Measure->Measure(Text, LabelFont);
            const FVector2D BoxSz = TextSz + FVector2D(14.f, 7.f);
            const FVector2D TopLeft = Pt - BoxSz * 0.5f;
            const bool IsLandmark = B.Id.StartsWith(TEXT("B"));
            const FLinearColor BgCol = IsLandmark ? FLinearColor(0.18f, 0.11f, 0.06f, 0.88f) : FLinearColor(0.05f, 0.09f, 0.15f, 0.84f);
            const FLinearColor RimCol = IsLandmark ? FLinearColor(0.92f, 0.76f, 0.42f, 0.96f) : FLinearColor(0.68f, 0.78f, 0.90f, 0.88f);

            FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(BoxSz + FVector2D(2.f, 2.f), FSlateLayoutTransform(TopLeft - FVector2D(1.f, 1.f))),
                White, ESlateDrawEffect::None, RimCol);
            FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(BoxSz, FSlateLayoutTransform(TopLeft)),
                White, ESlateDrawEffect::None, BgCol);
            FSlateDrawElement::MakeText(Out, Layer + 2, G.ToPaintGeometry(TextSz, FSlateLayoutTransform(TopLeft + FVector2D(7.f, 3.5f))),
                Text, LabelFont, ESlateDrawEffect::None, FLinearColor(0.97f, 0.93f, 0.84f, 1.f));
        }
        return Layer + 3;
    }
};

class FChunkExplorerInput : public IInputProcessor
{
public:
    TWeakPtr<SChunkExplorerOverlay> Owner;
    explicit FChunkExplorerInput(TSharedRef<SChunkExplorerOverlay> InOwner) : Owner(InOwner) {}
    void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
    bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent&) override;
    bool HandleKeyUpEvent(FSlateApplication&, const FKeyEvent&) override;
    bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent&) override;
    bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent&) override;
    bool HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent&) override;
    bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent&) override;
    bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent&, const FPointerEvent*) override;
};

class SChunkExplorerOverlay : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SChunkExplorerOverlay) {}
    SLATE_END_ARGS()

    struct FWarpPoint
    {
        const TCHAR* Name;
        FVector Pos;
    };

    enum class ENPCActivity : uint8
    {
        Patrol = 0, // Walking open street/wharf routes
        Work,       // Hauling ropes, tying rigging, tending wares, writing manifests, lookout watch (frames 8..15!)
        Carry,      // Dock porter carrying wooden cargo crates along the wharves (CastIndex 15, frames 0..3!)
        Converse,   // Animated conversing pairs facing each other, gesturing & nodding (Motion::Social!)
    };

    struct FSpriteActor
    {
        TWeakObjectPtr<AStaticMeshActor> Body;
        TWeakObjectPtr<AStaticMeshActor> Shadow;
        TStrongObjectPtr<UMaterialInstanceDynamic> Mat;
        FPicture Sheet;
        int32 CastIndex = 1;
        bool HasFull4Dir = false;
        int32 OddWalkBase = Motion::CompanionWalkOdd;
        int32 OddRunBase = Motion::CompanionRunOdd;
        ENPCActivity Activity = ENPCActivity::Patrol;
        int32 FixedFacing = 2;    // 2 = right, 6 = left (for Work & Converse pairs)
        int32 TalkSlot = 0;       // 0 = speaker A, 1 = speaker B (takes turns gesturing & listening!)
        float Height = 204.f;
        float Width = 204.f;
        FVector Pos = FVector::ZeroVector;
        double WalkPhase = 0.0;
        int32 Facing = 0;
        int32 LastFrame = -1;
        bool Flipped = false;
        bool HiddenByRowCut = false;
        // Patrol / carry route for townsfolk & workers
        FVector PatrolA = FVector::ZeroVector;
        FVector PatrolB = FVector::ZeroVector;
        double PatrolSpeed = 0.0;
        double PauseTimer = 0.0;
        bool ToB = true;
        int32 ShipDeckIdx = -1; // >= 0 if this NPC is aboard one of the 5 bobbing boardable ships!
    };

    struct FBoardableDeck
    {
        double CenterX, CenterY, HalfLen, HalfBeam; // spacious walkable interior deck oval
        double PlankX, PierY, DeckY, DeckZ;         // wide gently sloped boarding gangplank
        double SailCutOffset;                       // height above DeckZ where sails/masts dissolve when aboard!
        const TCHAR* ShipName;
    };

    struct FBobbingShip
    {
        TWeakObjectPtr<AActor> Actor;
        FVector BaseLoc = FVector::ZeroVector;
        FRotator BaseRot = FRotator::ZeroRotator;
        double PhaseSeed = 0.0;
        float SizeFactor = 1.0f;
        double CurHeaveZ = 0.0;
    };

    struct FHingedGangplank
    {
        TWeakObjectPtr<AActor> Actor;
        int32 DeckIdx = 0;
        int32 ShipIdx = -1;
        double SpanY = 450.0;
        double SignY = -1.0;
        FVector LocalAttach = FVector::ZeroVector; // exact gangplank tip in owning ship's local space!
        double LiveTipZ = 160.0;
    };

    static const TArray<FBoardableDeck>& BoardableDecks()
    {
        static const TArray<FBoardableDeck> Decks = {
            // Exact measured wooden main-deck plank heights, ZERO-ROPE midships waist gangplanks & clean sail cutaway!
            // 0: Long Wharf Arrival Packet (28.5 m — open waist at X=-2350, deck Z=158, cut at 300)
            { -2350.0, -1040.0, 1020.0, 340.0, -2350.0,  -285.0,  -720.0, 158.0, 142.0, TEXT("Aboard Long Wharf Arrival Packet") },
            // 1: T Wharf Lionhead Galleon (28.5 m — open waist at X=-2250, deck Z=166, cut at 278)
            { -2250.0,  2760.0, 1020.0, 340.0, -2250.0,  2085.0,  2480.0, 166.0, 112.0, TEXT("Aboard T Wharf Galleon") },
            // 2: City Wharf Fishing Boat (19.5 m — open waist at X=-880, deck Z=148, cut at 248)
            { -1180.0,  4360.0,  680.0, 260.0,  -880.0,  3785.0,  4120.0, 148.0, 100.0, TEXT("Aboard City Wharf Fishing Boat") },
            // 3: Central Wharf Lionhead Galleon (30.5 m — open waist at X=-2050 clear of all shrouds, deck Z=168, cut at 280)
            { -2050.0, -3420.0, 1120.0, 370.0, -2050.0, -2605.0, -3060.0, 168.0, 112.0, TEXT("Aboard Central Wharf Galleon") },
            // 4: India Wharf Midnight Galleon (30.5 m — open waist at X=-1680 clear of all shrouds, deck Z=168, cut at 280)
            { -1680.0, -5680.0, 1120.0, 370.0, -1680.0, -4945.0, -5340.0, 168.0, 112.0, TEXT("Aboard India Wharf Galleon") },
        };
        return Decks;
    }

    struct FFadeTree
    {
        TWeakObjectPtr<AStaticMeshActor> Actor;
        FBox RealBox = FBox(ForceInit);
        TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> MIDs;
        float Alpha = 1.0f;
    };

    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<ACameraActor> ExplorerCam;
    TWeakObjectPtr<UMaterialParameterCollection> CamMPC;
    TSet<TWeakObjectPtr<AActor>> HiddenOccluders;
    TArray<FFadeTree> FadeTrees;
    TArray<FSpriteActor> Party;    // [0] Adam, [1] Sandra, [2] Joey
    TArray<FSpriteActor> Townsfolk; // 24 townsfolk + 8 onboard ship crew!
    TArray<FPicture> TailoredNPCs; // 12 distinct 4-direction 8-frame 1840s Boston citizen sheets (South/Side/North!)
    TArray<FVector> PartyTrail;    // Breadcrumb trail so Sandra & Joey follow Adam smoothly around corners!
    TArray<FBobbingShip> Ships;    // Moored tall ships bobbing continuously in calm & storm waves!
    TArray<FHingedGangplank> Gangplanks; // Hinged gangplanks pivoting at wharf edge & riding smoothly with each ship!
    TArray<TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<AActor>>> HeroPads; // Exact ground footprint pads paired 1:1 with each Hero Landmark!
    TArray<TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<AActor>>> HeroAddons; // 3D civic doors synced 1:1 with each Hero Landmark's visibility!
    TArray<FChunkBuildingInfo> Buildings; // Single-source-of-truth building catalog loaded from chunk1_buildings.tsv!
    TSharedPtr<SChunkMiniMap> MiniMap;
    TSharedPtr<SBuildingLabelsLayer> LabelsLayer;
    TSharedPtr<FChunkExplorerInput> InputProcessor;
    FSkyState Sky;

    FVector Pos = FVector(-2550.0, 0.0, 8.0);
    FVector CamCurrentPos = FVector(-5500.0, 0.0, 1020.0);
    FVector CamLookLead = FVector::ZeroVector;
    float CamCurrentPitch = -15.5f;
    float CutawayAlpha = 0.0f;
    int32 CurrentStreetRow = 0;
    double ActiveStreetCutX = -99999.0;
    double PrevStreetCutX = -99999.0;
    float StreetCutFade = 0.0f;
    float ShipSailCutAlpha = 0.0f;
    int32 LastBoardedDeck = -1;
    float HeroHeight = 216.0f;
    FVector2D PadLeftStick = FVector2D::ZeroVector;
    float PadRightTrigger = 0.f;
    int32 WarpIndex = 0;
    TSet<FKey> HeldKeys;
    double Clock = 0.0;
    int32 ChunkIdx = 1;
    bool bShowBuildingLabels = false;
    FString LocationLabel = TEXT("Long Wharf — Arrival Berth");
    FString NearestBuildingLabel = TEXT("Harbor Waterfront");

    const TArray<FWarpPoint>& WarpPoints() const
    {
        static const TArray<FWarpPoint> PtsC1 = {
            { TEXT("1. Long Wharf & Arrival Packet Ship"),   FVector(-2550.0,     0.0,   8.0) },
            { TEXT("2. T Wharf & Harbor Slips"),             FVector(-2100.0,  1850.0,   8.0) },
            { TEXT("3. Custom House & India St."),           FVector(  620.0, -2050.0,   4.0) },
            { TEXT("4. Quincy Market & Faneuil Hall"),       FVector( 5680.0,  2050.0,   4.0) },
            { TEXT("5. State Street -> Old State House"),    FVector( 8650.0,     0.0, 142.0) },
            { TEXT("6. School St., Court Sq. & King's Chapel"),FVector(10800.0, -5100.0, 232.0) },
            { TEXT("7. Tremont St., Chapel & Tremont House"), FVector(15000.0, -4750.0, 415.0) },
        };
        static const TArray<FWarpPoint> PtsC2 = {
            { TEXT("1. Park St. Church & Granary (Chunk #1 Border)"), FVector( 3620.0,  3550.0, 4.0) },
            { TEXT("2. St. Paul's Church & Tremont Shop Row"),        FVector( 3620.0,   550.0, 4.0) },
            { TEXT("3. Masonic Temple & Temple Place"),               FVector( 3620.0, -2150.0, 4.0) },
            { TEXT("4. Old South Meeting House & Washington St."),    FVector(  650.0,  3750.0, 4.0) },
            { TEXT("5. Boylston Market & Lion Theatre"),              FVector(  650.0, -5250.0, 4.0) },
            { TEXT("6. Boston Common & Frog Pond"),                   FVector( 8650.0,   700.0, 4.0) },
            { TEXT("7. Charles St., Public Garden & Footbridge"),     FVector(15250.0,     0.0, 4.0) },
        };
        static const TArray<FWarpPoint> PtsC3 = {
            { TEXT("1. Massachusetts State House & Beacon Hill Summit"), FVector( 6620.0,   600.0,  50.0) },
            { TEXT("2. Pemberton Square Courtyard & Pavilion"),          FVector(  780.0,     0.0,   4.0) },
            { TEXT("3. Bowdoin Street Gothic Granite Church"),           FVector( 3500.0,  3550.0,   4.0) },
            { TEXT("4. Hancock House & Beacon Street"),                  FVector( 6620.0, -1950.0,  50.0) },
            { TEXT("5. Louisburg Square Oval Park & Statues"),           FVector(10620.0,   100.0, 224.0) },
            { TEXT("6. Acorn Street & West Church"),                     FVector(10620.0, -2850.0, 224.0) },
            { TEXT("7. Charles Street & Meeting House"),                 FVector(13920.0,   400.0, 368.0) },
        };
        static const TArray<FWarpPoint> PtsC4 = {
            { TEXT("1. Massachusetts General Hospital & Ether Dome"),    FVector(10300.0, -1480.0, 4.0) },
            { TEXT("2. American House (#9) & Hanover Street"),           FVector(  620.0,  -350.0, 4.0) },
            { TEXT("3. National Theatre (#16) & Bulfinch Triangle"),     FVector( 3500.0,  2380.0, 4.0) },
            { TEXT("4. Leverett Street Jail & Stone Gatehouse"),         FVector( 6620.0,  2640.0, 4.0) },
            { TEXT("5. Green Street Church & West End"),                 FVector( 6620.0, -1820.0, 4.0) },
            { TEXT("6. Boston & Lowell R.R. Depot & Warren Bridge"),     FVector(10300.0,  3540.0, 4.0) },
            { TEXT("7. Hospital Green & Canal Bridge (Charles River)"),  FVector(14300.0,  -120.0, 4.0) },
        };
        return (ChunkIdx == 4) ? PtsC4 : ((ChunkIdx == 3) ? PtsC3 : ((ChunkIdx == 2) ? PtsC2 : PtsC1));
    }

    ~SChunkExplorerOverlay() override { UnregisterInput(); }

    void UnregisterInput()
    {
        if (InputProcessor.IsValid() && FSlateApplication::IsInitialized())
        {
            FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
        }
        InputProcessor.Reset();
        auto DestroyList = [](TArray<FSpriteActor>& List)
        {
            for (auto& S : List)
            {
                if (S.Body.IsValid()) S.Body->Destroy();
                if (S.Shadow.IsValid()) S.Shadow->Destroy();
                S.Mat.Reset();
            }
            List.Reset();
        };
        DestroyList(Party);
        DestroyList(Townsfolk);
        TailoredNPCs.Reset();
    }

    bool SupportsKeyboardFocus() const override { return true; }

    void Construct(const FArguments&)
    {
        FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 15);
        FSlateFontInfo SubFont = FCoreStyle::GetDefaultFontStyle("Regular", 12);
        FSlateFontInfo HintFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);

        MiniMap = SNew(SChunkMiniMap);
        LabelsLayer = SNew(SBuildingLabelsLayer);

        ChildSlot
        [
            SNew(SOverlay)
            + SOverlay::Slot()
            .HAlign(HAlign_Fill)
            .VAlign(VAlign_Fill)
            [
                LabelsLayer.ToSharedRef()
            ]
            + SOverlay::Slot()
            .HAlign(HAlign_Left)
            .VAlign(VAlign_Top)
            .Padding(FMargin(18.f, 16.f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.03f, 0.06f, 0.12f, 0.82f))
                .Padding(FMargin(14.f, 10.f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(STextBlock)
                        .Font(TitleFont)
                        .ColorAndOpacity(FLinearColor(0.96f, 0.90f, 0.72f, 1.f))
                        .Text_Lambda([this]()
                        {
                            return FText::FromString(
                                (ChunkIdx == 4) ? TEXT("CARTYX  |  1840s Boston — Chunk #4 (West End, Bulfinch Triangle & Depots)") :
                                ((ChunkIdx == 3) ? TEXT("CARTYX  |  1840s Boston — Chunk #3 (Beacon Hill & State House)") :
                                ((ChunkIdx == 2) ? TEXT("CARTYX  |  1840s Boston — Chunk #2 (Common & Tremont Row)") :
                                                   TEXT("CARTYX  |  1840s Boston — Chunk #1 (Harbor & King's Chapel)"))));
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
                    [
                        SNew(STextBlock)
                        .Font(SubFont)
                        .ColorAndOpacity(FLinearColor(0.84f, 0.91f, 1.0f, 1.f))
                        .Text_Lambda([this]()
                        {
                            return FText::FromString(FString::Printf(
                                TEXT("%s   ·   Near: %s   |   %s"),
                                *LocationLabel, *NearestBuildingLabel, *Sky.Summary()));
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 5.f, 0.f, 0.f))
                    [
                        SNew(STextBlock)
                        .Font(HintFont)
                        .ColorAndOpacity(FLinearColor(0.72f, 0.84f, 0.96f, 0.95f))
                        .Text_Lambda([this]()
                        {
                            return FText::FromString(FString::Printf(
                                TEXT("WASD/Stick: Walk  ·  Shift/R2: Run  ·  1-7/B: Landmarks  ·  Tab: Switch District  ·  L: Labels [%s]  ·  T/V/C: Sky/Weather  ·  Esc: Quit"),
                                bShowBuildingLabels ? TEXT("ON") : TEXT("OFF")));
                        })
                    ]
                ]
            ]
            + SOverlay::Slot()
            .HAlign(HAlign_Right)
            .VAlign(VAlign_Bottom)
            .Padding(FMargin(24.f, 22.f))
            [
                MiniMap.ToSharedRef()
            ]
        ];
    }

    bool BindSpriteTexture(UWorld* InWorld, FSpriteActor& Out, UTexture2D* Tex, float ScaleRatio, bool Full4Dir, int32 OddWalk, int32 OddRun, const FVector& StartPos)
    {
        auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        auto* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Study/M_ChapterTraveler.M_ChapterTraveler"));
        auto* Shade = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Study/M_BootShadow.M_BootShadow"));
        if (!Plane || !Paint || !Shade || !Tex) return false;
        Paint->EnsureIsComplete();

        UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Paint, InWorld);
        if (!MID) return false;

        Out.HasFull4Dir = Full4Dir;
        Out.OddWalkBase = OddWalk;
        Out.OddRunBase = OddRun;
        Out.Height = HeroHeight * ScaleRatio;
        Out.Width = Out.Height;
        Out.Pos = StartPos;
        Out.Mat.Reset(MID);

        MID->SetTextureParameterValue(TEXT("Strip"), Tex);
        MID->SetScalarParameterValue(TEXT("Columns"), 4.f);
        MID->SetScalarParameterValue(TEXT("Rows"), Tex->GetSizeY() / 272.f);
        MID->SetScalarParameterValue(TEXT("Width"), Out.Width);
        MID->SetScalarParameterValue(TEXT("Height"), Out.Height);
        MID->SetScalarParameterValue(TEXT("Frame"), 0.f);

        FActorSpawnParameters SP;
        SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (AStaticMeshActor* Body = InWorld->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), StartPos, FRotator(90.f, 0.f, 0.f), SP))
        {
            auto* C = Body->GetStaticMeshComponent();
            C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Plane);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetMaterial(0, MID);
            C->SetCastShadow(true);
            C->SetBoundsScale(3.f);
            Body->SetActorScale3D(FVector(Out.Height * 0.01f, Out.Width * 0.01f, 0.01f));
            Out.Body = Body;
        }
        if (AStaticMeshActor* Sh = InWorld->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), StartPos, FRotator::ZeroRotator, SP))
        {
            auto* C = Sh->GetStaticMeshComponent();
            C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Plane);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetMaterial(0, Shade);
            C->SetCastShadow(false);
            Sh->SetActorScale3D(FVector(0.76f * ScaleRatio, 0.66f * ScaleRatio, 0.01f));
            Out.Shadow = Sh;
        }
        return Out.Body.IsValid();
    }

    bool InitSpriteActor(UWorld* InWorld, FSpriteActor& Out, int32 CastIndex, float ScaleRatio, bool IsComp, const FVector& StartPos)
    {
        Out.CastIndex = CastIndex;
        if (!FNeighbors::Cast(Out.Sheet, CastIndex, 0) || !Out.Sheet.Texture.IsValid()) return false;
        return BindSpriteTexture(InWorld, Out, Out.Sheet.Texture.Get(), ScaleRatio, IsComp,
            Motion::CompanionWalkOdd, Motion::CompanionRunOdd, StartPos);
    }

    void BuildTailoredNPCPool()
    {
        TailoredNPCs.Reset();
        FSheet Sheet;
        if (!Sheet.Init()) return;

        // 12 period-authentic 1840s Bostonians (6 sailors/dockhands + 6 townsfolk) with FULL 4-direction 8-frame sheets!
        struct FTailorPreset { bool Female; int32 Garb; const TCHAR* Upper; const TCHAR* Pants; const TCHAR* Cloak; };
        static const FTailorPreset Presets[12] = {
            // 0..5: Sailors, officers & dockhands (navy, slate, weathered ochre, charcoal)
            { false, 2, TEXT("26394d"), TEXT("2f2b27"), TEXT("1d2938") },
            { false, 0, TEXT("1f2f44"), TEXT("403932"), TEXT("263344") },
            { false, 2, TEXT("4a3b2c"), TEXT("2c333c"), TEXT("362c22") },
            { true,  2, TEXT("2d4252"), TEXT("332e2a"), TEXT("1e2c38") },
            { false, 0, TEXT("333a42"), TEXT("4b4136"), TEXT("232930") },
            { false, 2, TEXT("553c2a"), TEXT("2a3038"), TEXT("38291f") },
            // 6..11: 1840s Boston merchants, clerks, shopkeepers & parishioners
            { true,  0, TEXT("5c2d31"), TEXT("2d2926"), TEXT("3e2124") },
            { false, 0, TEXT("363a33"), TEXT("2e2a25"), TEXT("242823") },
            { true,  0, TEXT("2e443b"), TEXT("38312b"), TEXT("1f3029") },
            { false, 0, TEXT("4d3626"), TEXT("35322e"), TEXT("342419") },
            { true,  0, TEXT("384359"), TEXT("3a332e"), TEXT("242c3b") },
            { false, 0, TEXT("44383b"), TEXT("2a292b"), TEXT("2f2729") },
        };
        for (int32 i = 0; i < 12; ++i)
        {
            const auto& Pr = Presets[i];
            Sheet.New();
            Sheet.P.Species = TEXT("human");
            Sheet.P.Look.Boston = true;
            Sheet.SetSex(Pr.Female ? TEXT("female") : TEXT("male"));
            Sheet.P.Look.Garb = Pr.Garb;
            const auto Faces = Sheet.Faces();
            const auto Styles = Sheet.Styles();
            const auto Beards = Sheet.Beards();
            const auto& Skins = Sheet.Kind().Skin;
            if (Faces.Num() > 0) Sheet.P.Look.Face = Faces[(i * 3 + 1) % Faces.Num()];
            if (Styles.Num() > 0) Sheet.P.Look.Hair = Styles[(i * 5 + 2) % Styles.Num()];
            Sheet.P.Look.Beard = (!Pr.Female && Beards.Num() > 0 && (i % 2 == 0))
                ? Beards[(i * 3 + 1) % Beards.Num()]
                : TEXT("none");
            if (Skins.Num() > 0) Sheet.P.Look.Skin = Skins[(i * 2) % Skins.Num()];
            if (Sheet.Data.Hair.Num() > 0) Sheet.P.Look.HairColor = Sheet.Data.Hair[(i * 3 + 1) % Sheet.Data.Hair.Num()];
            Sheet.P.Look.UpperDye = Pr.Upper;
            Sheet.P.Look.PantsDye = Pr.Pants;
            Sheet.P.Look.CloakDye = Pr.Cloak;
            Sheet.Fit();
            FArt ArtGen;
            if (ArtGen.Compose(Sheet, 0, true) && ArtGen.Sprite.Texture.IsValid())
            {
                TailoredNPCs.Add(MoveTemp(ArtGen.Sprite));
            }
        }
    }

    void UpdateSpriteActor(FSpriteActor& S, bool Moving, bool Running, FVector MoveDir, double DistMoved, double PhaseSeed = 0.0)
    {
        if (!S.Body.IsValid() || !S.Mat.IsValid()) return;
        S.Body->SetActorRotation(FRotator(90.f, 0.f, 0.f));

        if (Moving && !MoveDir.IsNearlyZero())
        {
            S.Facing = (FMath::RoundToInt(FMath::Atan2(MoveDir.Y, -MoveDir.X) * 4.0 / UE_DOUBLE_PI) + 8) % 8;
            const double ScaleF = S.Height / HeroHeight;
            const double Cycle = (Running ? 295.0 : 165.0) * FMath::Clamp(ScaleF, 0.72, 1.12);
            S.WalkPhase = FMath::Frac(S.WalkPhase + DistMoved / Cycle);
        }

        const int Step8 = int(S.WalkPhase * 8.0) & 7;
        const int Step = Step8 >> 1;
        const bool Flip = S.Facing >= 5;
        const int View = FMath::Min(S.Facing, 8 - S.Facing);
        const int Dir = (View == 0) ? 0 : ((View >= 3) ? 2 : 1);
        int Frame = FMath::Min(3, View);

        if (S.Activity == ENPCActivity::Work)
        {
            const int32 ResIdx = FMath::Clamp(S.CastIndex - 4, 0, 29);
            const auto& Art = Motion::Cast[0][ResIdx];
            S.Facing = S.FixedFacing;
            const double CycleT = FMath::Frac(Clock * 0.34 + PhaseSeed * 0.41);
            static constexpr int Sweep[12] = { 0, 0, 0, 1, 2, 3, 4, 4, 4, 5, 6, 7 };
            Frame = 8 + (Art.Lookout ? Sweep[FMath::Min(11, int(CycleT * 12.0))] : FMath::Min(7, int(CycleT * 8.0)));
        }
        else if (S.Activity == ENPCActivity::Converse)
        {
            const int32 ResIdx = FMath::Clamp(S.CastIndex - 4, 0, 29);
            const auto& Art = Motion::Cast[0][ResIdx];
            S.Facing = S.FixedFacing;
            // Alternate speaking & nodding smoothly between the two conversation partners!
            const int32 Turn = int32((Clock + PhaseSeed * 1.3) / 3.4);
            const bool Speaking = ((Turn & 1) == (S.TalkSlot & 1));
            const double T = FMath::Frac((Clock + PhaseSeed * 1.3) / 3.4);
            const int32 Beat = FMath::Clamp(int32(T * 24.0), 0, 23);
            const int32 Variant = (S.CastIndex + Turn) & 3;
            Frame = Art.Social + Motion::Social[Speaking ? 1 : 0][Variant][Beat];
        }
        else if (S.Activity == ENPCActivity::Carry)
        {
            // Dock Porter (CastIndex 15) has TRUE 4-direction crate-carrying frames:
            // South (toward camera, Facing==0) = 8..11, North (away, Facing==4) = 12..15, Side (2/6) = 0..3!
            if (Moving)
            {
                const int Base = (S.Facing == 4) ? 12 : ((S.Facing == 0) ? 8 : 0);
                Frame = Base + Step;
            }
            else
            {
                Frame = 1; // Holding crate at pause before turning back
            }
        }
        else if (S.HasFull4Dir)
        {
            if (Moving)
            {
                const int OddBase = Running ? S.OddRunBase : S.OddWalkBase;
                Frame = (Step8 & 1) ? (OddBase + Dir * 4 + Step) : ((Running ? 16 : 4) + Dir * 4 + Step);
            }
            else
            {
                Frame = FMath::Min(3, View);
            }
        }
        else
        {
            const int32 ResIdx = FMath::Clamp(S.CastIndex - 4, 0, 29);
            const auto& Art = Motion::Cast[0][ResIdx];
            if (Moving)
            {
                if (Running && Art.RunStart > 0) Frame = Art.RunStart + Step8;
                else if (Art.WalkMid > 0) Frame = (Step8 & 1) ? (Art.WalkMid + Step) : (4 + Step);
                else Frame = 4 + Step;
            }
            else
            {
                Frame = 0;
            }
        }
        const bool FinalFlip = (S.Facing >= 5);
        if (S.Flipped != FinalFlip)
        {
            S.Mat->SetScalarParameterValue(TEXT("Width"), FinalFlip ? -S.Width : S.Width);
            S.Flipped = FinalFlip;
        }
        if (Frame != S.LastFrame)
        {
            S.Mat->SetScalarParameterValue(TEXT("Frame"), float(Frame));
            S.LastFrame = Frame;
        }

        const float BreathRise = !Moving ? float(FMath::RoundToInt(1.0 + FMath::Sin(Clock * 2.13 + PhaseSeed))) : 0.f;
        const float Span = S.Height * (1.f + BreathRise / 178.f);
        S.Mat->SetScalarParameterValue(TEXT("Height"), Span);
        S.Body->SetActorScale3D(FVector(Span * 0.01f, S.Width * 0.01f, 0.01f));
        S.Body->SetActorLocation(FVector(S.Pos.X, S.Pos.Y, S.Pos.Z + Span * 46.0 / 136.0 + 1.2), false, nullptr, ETeleportType::TeleportPhysics);
        if (S.Shadow.IsValid())
        {
            S.Shadow->SetActorLocation(FVector(S.Pos.X, S.Pos.Y, S.Pos.Z + 3.0), false, nullptr, ETeleportType::TeleportPhysics);
        }
    }

    void SpawnPartyAndNPCs(UWorld* InWorld)
    {
        // Party Train: [0] Adam, [1] Sandra (0.79x), [2] Joey (0.68x)
        Party.SetNum(3);
        InitSpriteActor(InWorld, Party[0], 1, 1.00f, true, Pos);
        InitSpriteActor(InWorld, Party[1], 3, 0.79f, true, Pos + FVector(-115.0, -30.0, 0.0));
        InitSpriteActor(InWorld, Party[2], 2, 0.68f, true, Pos + FVector(-225.0,  28.0, 0.0));

        struct FNPCSpec { int32 CastIdx; float Scale; double AX, AY, BX, BY, Speed; ENPCActivity Act; int32 FixFace; int32 TalkSlot; };
        static const FNPCSpec SpecsC2[] = {
            // Conversing Bostonians outside Park Street Church, Frog Pond, Tremont Mall & Old South (100% clear of benches & lamps!)
            { 21, 0.97f,  3490,  3120,  3490,  3120,   0.0, ENPCActivity::Converse, 2, 0 },
            { 27, 0.99f,  3490,  3245,  3490,  3245,   0.0, ENPCActivity::Converse, 6, 1 },
            { 10, 0.98f,  8680,   635,  8680,   635,   0.0, ENPCActivity::Converse, 2, 0 },
            { 12, 1.00f,  8680,   760,  8680,   760,   0.0, ENPCActivity::Converse, 6, 1 },
            {  5, 0.98f,  6575,  -450,  6575,  -450,   0.0, ENPCActivity::Converse, 2, 0 },
            { 11, 0.96f,  6575,  -325,  6575,  -325,   0.0, ENPCActivity::Converse, 6, 1 },
            { 18, 1.00f,   520,  3300,   520,  3300,   0.0, ENPCActivity::Converse, 2, 0 },
            { 19, 0.97f,   520,  3425,   520,  3425,   0.0, ENPCActivity::Converse, 6, 1 },
            // Strolling Bostonians along wide open walkways (audited 100% clear of ALL benches, lamps, trees & signs!)
            {  7, 0.98f,   520, -5400,   520,  2450, 136.0, ENPCActivity::Patrol,   2, 0 }, // Washington St.
            {  9, 0.99f,  3480, -5200,  3480,  2950, 140.0, ENPCActivity::Patrol,   2, 0 }, // Tremont St.
            { 13, 0.98f,  6740, -4800,  6740,  3800, 126.0, ENPCActivity::Patrol,   2, 0 }, // Tremont St. Mall center walk (benches at X=6910!)
            { 17, 1.00f,  7250,  2670, 13300,  2670, 122.0, ENPCActivity::Patrol,   2, 0 }, // Park St. Mall across Common
            { 20, 1.00f,  7250, -3600, 13300, -3600, 124.0, ENPCActivity::Patrol,   2, 0 }, // South Common walk
            { 22, 0.97f, 10220, -5400, 10220,  -750, 120.0, ENPCActivity::Patrol,   2, 0 }, // Great Elm walk (stops clear of Frog Pond bench!)
            { 25, 0.99f, 14220, -4200, 14220,  3200, 132.0, ENPCActivity::Patrol,   2, 0 }, // Charles St.
            { 28, 0.96f, 14800,     0, 18000,     0, 118.0, ENPCActivity::Patrol,   2, 0 }, // Public Garden Footbridge!
        };
        static const FNPCSpec SpecsC3[] = {
            // Conversing Beacon Hill residents outside State House, Pemberton Sq., Louisburg Sq. & Charles St.!
            { 21, 0.97f,  6620,   350,  6620,   350,   0.0, ENPCActivity::Converse, 2, 0 },
            { 27, 0.99f,  6620,   475,  6620,   475,   0.0, ENPCActivity::Converse, 6, 1 },
            { 10, 0.98f,  1020,   260,  1020,   260,   0.0, ENPCActivity::Converse, 2, 0 },
            { 12, 1.00f,  1020,   385,  1020,   385,   0.0, ENPCActivity::Converse, 6, 1 },
            {  5, 0.98f, 10820,   360, 10820,   360,   0.0, ENPCActivity::Converse, 2, 0 },
            { 11, 0.96f, 10820,   485, 10820,   485,   0.0, ENPCActivity::Converse, 6, 1 },
            { 18, 1.00f, 13920,   820, 13920,   820,   0.0, ENPCActivity::Converse, 2, 0 },
            { 19, 0.97f, 13920,   945, 13920,   945,   0.0, ENPCActivity::Converse, 6, 1 },
            // Strolling Beacon Hill townsfolk strictly on audited open streets & square promenades!
            {  7, 0.98f,   520, -3600,   520,  3200, 134.0, ENPCActivity::Patrol,   2, 0 }, // Somerset / Tremont St.
            {  9, 0.99f,  3500, -3600,  3500,  3800, 138.0, ENPCActivity::Patrol,   2, 0 }, // Bowdoin St.
            { 13, 0.98f,  6620, -2800,  6620,  3600, 128.0, ENPCActivity::Patrol,   2, 0 }, // Joy St. & State House Plaza
            { 17, 1.00f, 10300, -3600, 10300,  3600, 124.0, ENPCActivity::Patrol,   2, 0 }, // Mt. Vernon St.
            { 20, 1.00f, 13920, -2800, 13920,  3600, 130.0, ENPCActivity::Patrol,   2, 0 }, // Charles St.
            { 22, 0.97f,  1100,     0,  3100,     0, 118.0, ENPCActivity::Patrol,   2, 0 }, // Pemberton Sq. walk
            { 25, 0.99f, 11250,   100, 13500,   100, 120.0, ENPCActivity::Patrol,   2, 0 }, // Louisburg Sq. walk
            { 28, 0.96f, 11100, -2850, 13600, -2850, 116.0, ENPCActivity::Patrol,   2, 0 }, // Acorn St. cobblestone lane
        };
        static const FNPCSpec SpecsC4[] = {
            // Conversing West End townsfolk outside MGH, American House, National Theatre & Lowell Depot!
            { 21, 0.97f, 10620, -1720, 10620, -1720,   0.0, ENPCActivity::Converse, 2, 0 },
            { 27, 0.99f, 10620, -1595, 10620, -1595,   0.0, ENPCActivity::Converse, 6, 1 },
            { 10, 0.98f,   820,  -620,   820,  -620,   0.0, ENPCActivity::Converse, 2, 0 },
            { 12, 1.00f,   820,  -495,   820,  -495,   0.0, ENPCActivity::Converse, 6, 1 },
            {  5, 0.98f,  3820,  2250,  3820,  2250,   0.0, ENPCActivity::Converse, 2, 0 },
            { 11, 0.96f,  3820,  2375,  3820,  2375,   0.0, ENPCActivity::Converse, 6, 1 },
            { 18, 1.00f, 10620,  3250, 10620,  3250,   0.0, ENPCActivity::Converse, 2, 0 },
            { 19, 0.97f, 10620,  3375, 10620,  3375,   0.0, ENPCActivity::Converse, 6, 1 },
            // Strolling West End & Bulfinch Triangle residents on audited open streets, Hospital Green & river bridges!
            {  7, 0.98f,   520, -3800,   520,  3800, 134.0, ENPCActivity::Patrol,   2, 0 }, // Hanover St.
            {  9, 0.99f,  3500, -3800,  3500,  3800, 138.0, ENPCActivity::Patrol,   2, 0 }, // Merrimac & Portland St.
            { 13, 0.98f,  6620, -3800,  6620,  3800, 128.0, ENPCActivity::Patrol,   2, 0 }, // Chambers, Green & Leverett St.
            { 17, 1.00f, 10300, -3800, 10300,  3800, 126.0, ENPCActivity::Patrol,   2, 0 }, // Blossom & Causeway St.
            { 20, 1.00f, 14180, -3800, 14180,  3200, 130.0, ENPCActivity::Patrol,   2, 0 }, // Causeway Waterfront Promenade
            { 22, 0.97f, 11300, -3775, 13750, -3775, 116.0, ENPCActivity::Patrol,   2, 0 }, // Hospital Green walk
            { 25, 0.99f, 14600,  -120, 18100,  -120, 120.0, ENPCActivity::Patrol,   2, 0 }, // Canal Bridge promenade
            { 28, 0.96f, 14600,  3540, 18100,  3540, 118.0, ENPCActivity::Patrol,   2, 0 }, // Lowell R.R. / Warren Bridge
        };
        if (ChunkIdx >= 2)
        {
            BuildTailoredNPCPool();
            const FNPCSpec* Arr = (ChunkIdx == 4) ? SpecsC4 : ((ChunkIdx == 3) ? SpecsC3 : SpecsC2);
            const int32 ArrNum  = (ChunkIdx == 4) ? UE_ARRAY_COUNT(SpecsC4) : ((ChunkIdx == 3) ? UE_ARRAY_COUNT(SpecsC3) : UE_ARRAY_COUNT(SpecsC2));
            Townsfolk.Reserve(ArrNum);
            int32 TailorIdx = 0;
            for (int32 i = 0; i < ArrNum; ++i)
            {
                const auto& Sp = Arr[i];
                FSpriteActor NPC;
                const bool FlatChunk = (ChunkIdx == 2 || ChunkIdx == 4);
                const FVector A(Sp.AX, Sp.AY, AnalyticalGroundZ(Sp.AX, Sp.AY, FlatChunk));
                const FVector B(Sp.BX, Sp.BY, AnalyticalGroundZ(Sp.BX, Sp.BY, FlatChunk));
                const bool WalksNS = (Sp.Act == ENPCActivity::Patrol) && (Sp.Speed > 1.0)
                    && (FMath::Abs(Sp.BX - Sp.AX) > FMath::Abs(Sp.BY - Sp.AY));
                bool Ready = false;
                if (WalksNS && TailoredNPCs.Num() > 0)
                {
                    const int32 PoolPick = (6 + (TailorIdx++ % FMath::Max(1, TailoredNPCs.Num() - 6))) % TailoredNPCs.Num();
                    Ready = BindSpriteTexture(InWorld, NPC, TailoredNPCs[PoolPick].Texture.Get(), Sp.Scale, true,
                        FArt::PlayerWalkOdd, FArt::PlayerRunOdd, A);
                }
                else
                {
                    Ready = InitSpriteActor(InWorld, NPC, Sp.CastIdx, Sp.Scale, false, A);
                }
                if (Ready)
                {
                    NPC.Activity = Sp.Act;
                    NPC.FixedFacing = Sp.FixFace;
                    NPC.TalkSlot = Sp.TalkSlot;
                    NPC.PatrolA = A;
                    NPC.PatrolB = B;
                    NPC.PatrolSpeed = Sp.Speed;
                    NPC.ToB = (i % 2 == 0);
                    NPC.Pos = (Sp.Speed > 1.0) ? FMath::Lerp(A, B, float((i * 41) % 100) / 100.f) : A;
                    SnapToGround(NPC.Pos);
                    Townsfolk.Add(MoveTemp(NPC));
                }
            }
            return;
        }
        static const FNPCSpec Specs[] = {
            // --- A) CRATE-CARRYING DOCK PORTERS (CastIndex 15 carrying wooden cargo crates along the piers!) ---
            { 15, 1.00f, -3250,   145, -1200,   145, 112.0, ENPCActivity::Carry,    2, 0 }, // Long Wharf crate porter
            { 15, 1.00f, -2950, -2210,  -900, -2210, 108.0, ENPCActivity::Carry,    2, 0 }, // Central Wharf crate porter
            { 15, 1.00f, -2450, -4560,  -750, -4560, 110.0, ENPCActivity::Carry,    2, 0 }, // India Wharf crate porter

            // --- B) WORKING DOCKHANDS, CLERKS & RIGGERS (frames 8..15 working on manifests, ropes, barrels!) ---
            {  4, 1.00f,  -480,   175,  -480,   175,   0.0, ENPCActivity::Work,     6, 0 }, // Long Wharf clerk writing manifest
            { 16, 1.01f, -2080,  1960, -2080,  1960,   0.0, ENPCActivity::Work,     2, 0 }, // T Wharf rigger coiling line
            { 23, 0.99f,  -450, -2480,  -450, -2480,   0.0, ENPCActivity::Work,     2, 0 }, // Central Wharf chandler working
            {  8, 1.00f, -1550,  3430, -1550,  3430,   0.0, ENPCActivity::Work,     6, 0 }, // City Wharf fisherman sorting catch
            { 14, 0.97f,  2380,  1880,  2380,  1880,   0.0, ENPCActivity::Work,     2, 0 }, // Quincy Market produce vendor tending wares

            // --- C) LIVELY CONVERSING PAIRS (facing each other, taking turns gesturing & nodding via Motion::Social!) ---
            // Pair 1: Sailors chatting on Long Wharf near the arrival berth
            { 24, 1.00f, -1420,  -150, -1420,  -150,   0.0, ENPCActivity::Converse, 2, 0 },
            { 26, 0.99f, -1420,   -30, -1420,   -30,   0.0, ENPCActivity::Converse, 6, 1 },
            // Pair 2: Merchants talking on Commercial St. North of State St. (well clear of Custom House!)
            {  5, 0.98f,   460,   680,   460,   680,   0.0, ENPCActivity::Converse, 2, 0 },
            { 11, 0.96f,   460,   805,   460,   805,   0.0, ENPCActivity::Converse, 6, 1 },
            // Pair 3: Shoppers chatting in South Market Plaza (clear of Quincy Market & stalls!)
            { 10, 0.98f,  2780,  1640,  2780,  1640,   0.0, ENPCActivity::Converse, 2, 0 },
            { 12, 1.00f,  2780,  1765,  2780,  1765,   0.0, ENPCActivity::Converse, 6, 1 },
            // Pair 4: Bankers conversing on State St. approaching Old State House
            { 18, 1.00f,  8650,   240,  8650,   240,   0.0, ENPCActivity::Converse, 2, 0 },
            { 19, 0.97f,  8650,   365,  8650,   365,   0.0, ENPCActivity::Converse, 6, 1 },
            // Pair 5: Parishioners talking by King's Chapel portico on School & Tremont St.
            { 21, 0.97f, 11050, -3750, 11050, -3750,   0.0, ENPCActivity::Converse, 2, 0 },
            { 27, 0.99f, 11050, -3625, 11050, -3625,   0.0, ENPCActivity::Converse, 6, 1 },

            // --- D) VERIFIED OPEN-CORRIDOR STROLLERS (4-direction sheets on North/South avenues, zero clipping!) ---
            {  6, 1.01f, -1950,   360, -1950,  1720, 128.0, ENPCActivity::Patrol,   2, 0 }, // T Wharf Neck (open Y pier)
            {  7, 0.98f,   360, -5200,   360, -1000, 134.0, ENPCActivity::Patrol,   2, 0 }, // India St. right in front of Custom House!
            {  9, 0.99f,   360,  1250,   360,  4500, 136.0, ENPCActivity::Patrol,   2, 0 }, // Commercial St. North (open waterfront road)
            { 13, 0.98f,  1550,  1740,  5550,  1740, 138.0, ENPCActivity::Patrol,   2, 0 }, // South Market St. open south lane!
            { 17, 1.00f,  1550,  4320,  5850,  4320, 136.0, ENPCActivity::Patrol,   2, 0 }, // North Market St. (100% clear!)
            { 20, 1.00f,  1300,  -160,  8450,  -160, 146.0, ENPCActivity::Patrol,   2, 0 }, // State St. uphill (100% clear!)
            { 22, 0.97f,  5700, -4800,  5700,  1650, 134.0, ENPCActivity::Patrol,   2, 0 }, // Kilby / Exchange St. (strictly in X=5700 open roadway!)
            { 25, 0.99f,  9100, -4850,  9100,  2650, 142.0, ENPCActivity::Patrol,   2, 0 }, // Washington St. / Dock Sq. (1,287 cm open plaza!)
            { 28, 0.96f,  9800, -5100, 14650, -5100, 136.0, ENPCActivity::Patrol,   2, 0 }, // School St. uphill between King's Chapel & Tremont Theatre!
            { 29, 1.00f, 15000, -6800, 15000, -2450, 130.0, ENPCActivity::Patrol,   2, 0 }, // Tremont St. right in front of Tremont House!
        };
        // Onboard Working Ship Crew: Sailors actively HAULING ROPES, WORKING RIGGING & STANDING LOOKOUT on ALL 5 ships!
        struct FShipCrewSpec { int32 DeckIdx; int32 CastIdx; double OffAX, OffAY, OffBX, OffBY, Speed; ENPCActivity Act; int32 FixFace; };
        static const FShipCrewSpec ShipCrew[] = {
            { 0, 30, -480,   45,  420,   45, 108.0, ENPCActivity::Patrol, 2 }, // Long Wharf deckhand patrolling waist
            { 0, 31,  340, -110,  340, -110,   0.0, ENPCActivity::Work,   6 }, // Long Wharf sailor hauling stern lines!
            { 0, 32, -520,  -95, -520,  -95,   0.0, ENPCActivity::Work,   2 }, // Long Wharf bow lookout sweeping horizon!
            { 1, 31, -380,  -30, -380,  -30,   0.0, ENPCActivity::Work,   2 }, // T Wharf Galleon sailor working ropes!
            { 1, 33,  360,   55,  360,   55,   0.0, ENPCActivity::Work,   6 }, // T Wharf Galleon rigger checking tackle!
            { 2, 26, -240,    0, -240,    0,   0.0, ENPCActivity::Work,   2 }, // City Wharf Fishing Boat fisherman hauling nets!
            { 3, 30, -460,   55,  460,   55, 112.0, ENPCActivity::Patrol, 2 }, // Central Wharf Galleon deckhand
            { 3, 32,  420, -100,  420, -100,   0.0, ENPCActivity::Work,   6 }, // Central Wharf Galleon lookout/bosun working!
            { 4, 31, -480,   50,  460,   50, 112.0, ENPCActivity::Patrol, 2 }, // India Wharf Galleon sailor patrolling
            { 4, 33,  430,  -95,  430,  -95,   0.0, ENPCActivity::Work,   6 }, // India Wharf Galleon sailor working rigging!
        };
        BuildTailoredNPCPool();
        Townsfolk.Reserve(UE_ARRAY_COUNT(Specs) + UE_ARRAY_COUNT(ShipCrew));
        int32 TailorIdx = 0;
        for (int32 i = 0; i < UE_ARRAY_COUNT(Specs); ++i)
        {
            const auto& Sp = Specs[i];
            FSpriteActor NPC;
            const FVector A(Sp.AX, Sp.AY, AnalyticalGroundZ(Sp.AX, Sp.AY));
            const FVector B(Sp.BX, Sp.BY, AnalyticalGroundZ(Sp.BX, Sp.BY));
            // Any Patrol NPC walking North/South (X-axis) uses a true 4-direction 8-frame Bostonian sheet;
            // Carry/Work/Converse roles and pure East/West walkers use the handcrafted Wharf-Demo cast sheets!
            const bool WalksNorthSouth = (Sp.Act == ENPCActivity::Patrol) && (Sp.Speed > 1.0)
                && (FMath::Abs(Sp.BX - Sp.AX) > FMath::Abs(Sp.BY - Sp.AY));
            bool Ready = false;
            if (WalksNorthSouth && TailoredNPCs.Num() > 0)
            {
                const bool IsWharf = (Sp.AX < 200.0);
                const int32 PoolPick = IsWharf
                    ? (TailorIdx % FMath::Min(6, TailoredNPCs.Num()))
                    : (6 + (TailorIdx % FMath::Max(1, TailoredNPCs.Num() - 6))) % TailoredNPCs.Num();
                ++TailorIdx;
                Ready = BindSpriteTexture(InWorld, NPC, TailoredNPCs[PoolPick].Texture.Get(), Sp.Scale, true,
                    FArt::PlayerWalkOdd, FArt::PlayerRunOdd, A);
            }
            else
            {
                Ready = InitSpriteActor(InWorld, NPC, Sp.CastIdx, Sp.Scale, false, A);
            }
            if (Ready)
            {
                NPC.Activity = Sp.Act;
                NPC.FixedFacing = Sp.FixFace;
                NPC.TalkSlot = Sp.TalkSlot;
                NPC.PatrolA = A;
                NPC.PatrolB = B;
                NPC.PatrolSpeed = Sp.Speed;
                NPC.ToB = (i % 2 == 0);
                NPC.Pos = (Sp.Speed > 1.0) ? FMath::Lerp(A, B, float((i * 37) % 100) / 100.f) : A;
                NPC.Pos.Z = AnalyticalGroundZ(NPC.Pos.X, NPC.Pos.Y);
                Townsfolk.Add(MoveTemp(NPC));
            }
        }
        const auto& Decks = BoardableDecks();
        for (int32 i = 0; i < UE_ARRAY_COUNT(ShipCrew); ++i)
        {
            const auto& C = ShipCrew[i];
            if (!Decks.IsValidIndex(C.DeckIdx)) continue;
            const auto& D = Decks[C.DeckIdx];
            FSpriteActor Sailor;
            const FVector A(D.CenterX + C.OffAX, D.CenterY + C.OffAY, D.DeckZ);
            const FVector B(D.CenterX + C.OffBX, D.CenterY + C.OffBY, D.DeckZ);
            bool Ready = false;
            if (C.Act == ENPCActivity::Patrol && TailoredNPCs.Num() > 0)
            {
                const int32 PoolPick = i % FMath::Min(6, TailoredNPCs.Num());
                Ready = BindSpriteTexture(InWorld, Sailor, TailoredNPCs[PoolPick].Texture.Get(), 1.00f, true,
                    FArt::PlayerWalkOdd, FArt::PlayerRunOdd, A);
            }
            else
            {
                Ready = InitSpriteActor(InWorld, Sailor, C.CastIdx, 1.00f, false, A);
            }
            if (Ready)
            {
                Sailor.Activity = C.Act;
                Sailor.FixedFacing = C.FixFace;
                Sailor.PatrolA = A;
                Sailor.PatrolB = B;
                Sailor.PatrolSpeed = C.Speed;
                Sailor.ToB = (i % 2 == 0);
                Sailor.ShipDeckIdx = C.DeckIdx;
                Sailor.Pos = (C.Speed > 1.0) ? FMath::Lerp(A, B, 0.35f) : A;
                Townsfolk.Add(MoveTemp(Sailor));
            }
        }
    }

    void CollectBobbingShips(UWorld* InWorld)
    {
        Ships.Reset();
        Gangplanks.Reset();
        const auto& Decks = BoardableDecks();
        int32 idx = 0;
        // Pass 1: Collect every moored ship first so gangplanks can bind directly to their owning ship's local attachment point!
        for (TActorIterator<AStaticMeshActor> It(InWorld); It; ++It)
        {
            if (It->ActorHasTag(FName(TEXT("Boston1840Ship"))))
            {
                FBobbingShip BS;
                BS.Actor = *It;
                BS.BaseLoc = It->GetActorLocation();
                BS.BaseRot = It->GetActorRotation();
                BS.PhaseSeed = idx * 1.67;
                BS.SizeFactor = It->GetActorLabel().Contains(TEXT("Rowboat")) ? 1.45f : 1.0f;
                Ships.Add(BS);
                ++idx;
            }
        }
        // Pass 2: Bind every dock gangplank's ship-side tip directly in its owning ship's local space!
        for (TActorIterator<AStaticMeshActor> It(InWorld); It; ++It)
        {
            for (int32 d = 0; d < Decks.Num(); ++d)
            {
                if (It->ActorHasTag(FName(*FString::Printf(TEXT("Boston1840Gangplank_%d"), d))))
                {
                    FHingedGangplank GP;
                    GP.Actor = *It;
                    GP.DeckIdx = d;
                    GP.SignY = (Decks[d].DeckY > Decks[d].PierY) ? 1.0 : -1.0;
                    GP.SpanY = FMath::Abs(Decks[d].DeckY - Decks[d].PierY) + 90.0;
                    GP.LiveTipZ = Decks[d].DeckZ;
                    // Find closest owning ship
                    double BestD2 = 1e14;
                    for (int32 s = 0; s < Ships.Num(); ++s)
                    {
                        const double D2 = FMath::Square(Ships[s].BaseLoc.X - Decks[d].CenterX)
                                        + FMath::Square(Ships[s].BaseLoc.Y - Decks[d].CenterY);
                        if (D2 < BestD2) { BestD2 = D2; GP.ShipIdx = s; }
                    }
                    if (Ships.IsValidIndex(GP.ShipIdx) && Ships[GP.ShipIdx].Actor.IsValid())
                    {
                        const FVector RestTip = It->GetActorTransform().TransformPosition(FVector(0.0, GP.SignY * GP.SpanY, 0.0));
                        GP.LocalAttach = Ships[GP.ShipIdx].Actor->GetActorTransform().InverseTransformPosition(RestTip);
                    }
                    Gangplanks.Add(GP);
                }
            }
        }
        // Pass 3: Pair every Hero Landmark (Boston1840Hero) 1:1 with its dedicated ground footprint pad & 3D civic door!
        HeroPads.Reset();
        HeroAddons.Reset();
        TMap<FName, AActor*> KeyToHero;
        for (TActorIterator<AStaticMeshActor> It(InWorld); It; ++It)
        {
            if (!It->ActorHasTag(FName(TEXT("Boston1840Hero")))) continue;
            for (const FName& T : It->Tags)
            {
                if (T.ToString().StartsWith(TEXT("HeroKey:"))) { KeyToHero.Add(T, *It); break; }
            }
        }
        for (TActorIterator<AStaticMeshActor> It(InWorld); It; ++It)
        {
            const bool IsPad = It->ActorHasTag(FName(TEXT("Boston1840HeroPad")));
            const bool IsAddon = It->ActorHasTag(FName(TEXT("Boston1840HeroAddon")));
            if (!IsPad && !IsAddon) continue;
            if (IsPad) It->SetActorHiddenInGame(true);
            for (const FName& T : It->Tags)
            {
                if (AActor** FoundHero = KeyToHero.Find(T))
                {
                    if (IsPad) HeroPads.Add(TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<AActor>>(*FoundHero, *It));
                    if (IsAddon) HeroAddons.Add(TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<AActor>>(*FoundHero, *It));
                    break;
                }
            }
        }
    }

    void TickShips()
    {
        // Always bobbing smoothly in the harbor — amplified dramatically during Rain / Storm Downpour!
        float StormScale = 1.0f;
        switch (Sky.Weather)
        {
            case EWeatherMode::Drizzle:  StormScale = 1.45f; break;
            case EWeatherMode::Rain:     StormScale = 2.05f; break;
            case EWeatherMode::Downpour: StormScale = 3.10f; break;
            case EWeatherMode::Snow:     StormScale = 1.35f; break;
            default:                     StormScale = 1.00f; break;
        }
        const double Freq = 0.85 + 0.25 * (StormScale - 1.0);
        for (auto& BS : Ships)
        {
            if (!BS.Actor.IsValid()) continue;
            const double T = Clock * Freq + BS.PhaseSeed;
            const double HeaveZ = (12.5 * FMath::Sin(T) + 4.5 * FMath::Sin(T * 1.73 + 0.9)) * StormScale * BS.SizeFactor;
            BS.CurHeaveZ = HeaveZ;
            const float RollDeg = float((1.55 * FMath::Sin(T * 0.92 + 0.4) + 0.55 * FMath::Cos(T * 1.61)) * StormScale * BS.SizeFactor);
            const float PitchDeg = float((0.85 * FMath::Cos(T * 0.78 + 1.1)) * StormScale * BS.SizeFactor);
            // Roll & pitch around the realistic WATERLINE pivot (Z = -80 cm) instead of mid-mast (+760 cm)!
            const FVector WaterPivot(BS.BaseLoc.X, BS.BaseLoc.Y, -80.0);
            const FQuat WaveQ = FRotator(PitchDeg, 0.f, RollDeg).Quaternion();
            const FVector NewLoc = WaterPivot + FVector(0.0, 0.0, HeaveZ) + WaveQ.RotateVector(BS.BaseLoc - WaterPivot);
            const FQuat NewRot = WaveQ * BS.BaseRot.Quaternion();
            BS.Actor->SetActorLocationAndRotation(NewLoc, NewRot.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
        }
        // Pin EVERY dock gangplank's ship end directly to its owning ship's live 3D hull point (heave + roll + pitch),
        // while letting the wharf end roll smoothly across the timber pier at Z = 3.0 cm!
        for (auto& GP : Gangplanks)
        {
            if (!GP.Actor.IsValid() || !Ships.IsValidIndex(GP.ShipIdx) || !Ships[GP.ShipIdx].Actor.IsValid()) continue;
            const FVector LiveTip = Ships[GP.ShipIdx].Actor->GetActorTransform().TransformPosition(GP.LocalAttach);
            GP.LiveTipZ = LiveTip.Z;
            const double DZ = FMath::Clamp(LiveTip.Z - 3.0, -GP.SpanY * 0.55, GP.SpanY * 0.72);
            const double Horiz = FMath::Sqrt(FMath::Max(10000.0, GP.SpanY * GP.SpanY - DZ * DZ));
            const FVector WharfLoc(LiveTip.X, LiveTip.Y - GP.SignY * Horiz, 3.0);
            const float HingeRoll = float(FMath::RadiansToDegrees(FMath::Atan2(DZ, Horiz)) * (-GP.SignY));
            GP.Actor->SetActorLocationAndRotation(WharfLoc, FRotator(0.f, 0.f, HingeRoll), false, nullptr, ETeleportType::TeleportPhysics);
        }
    }

    void BindWorld(UWorld* InWorld)
    {
        World = InWorld;
        if (!InWorld) return;
        ChunkIdx = InWorld->GetMapName().Contains(TEXT("Chunk4")) ? 4
            : (InWorld->GetMapName().Contains(TEXT("Chunk3")) ? 3
            : (InWorld->GetMapName().Contains(TEXT("Chunk2")) ? 2 : 1));
        if (ChunkIdx == 2) Pos = FVector(3620.0, 3550.0, 4.0);
        else if (ChunkIdx == 3) Pos = FVector(6620.0, 600.0, AnalyticalGroundZ(6620.0, 600.0, false));
        else if (ChunkIdx == 4) Pos = FVector(10300.0, -1480.0, 4.0);

        // Force non-colliding sky, weather curtains, footprint pads, plaques & grass ISM actors to NoCollision at runtime
        // so invisible vertical weather planes or hidden hero pads can NEVER block street walking in any district!
        for (TActorIterator<AStaticMeshActor> ItNC(InWorld); ItNC; ++ItNC)
        {
            const bool ShouldDisable = ItNC->ActorHasTag(FName(TEXT("BostonWeather")))
                || ItNC->ActorHasTag(FName(TEXT("BostonSkyDome")))
                || ItNC->ActorHasTag(FName(TEXT("BostonSun3D")))
                || ItNC->ActorHasTag(FName(TEXT("BostonMoon3D")))
                || ItNC->ActorHasTag(FName(TEXT("Boston1840HeroPad")))
                || ItNC->GetActorLabel().Contains(TEXT("Plaques"))
                || ItNC->GetActorLabel().Contains(TEXT("Signs"))
                || ItNC->GetActorLabel().Contains(TEXT("3D_Grass"));
            if (ShouldDisable)
            {
                ItNC->SetActorEnableCollision(false);
                if (auto* SMC = ItNC->GetStaticMeshComponent())
                {
                    SMC->SetCollisionProfileName(FName(TEXT("NoCollision")));
                    SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                }
            }
        }

        Sky.Init(InWorld);
        Sky.SetPreset(ESkyPhase::Golden, ECloudMode::Partly, EWeatherMode::Dry, true);
        CamMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Study/MPC_Boston1840Cam.MPC_Boston1840Cam"));

        FActorSpawnParameters SP;
        SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        // Original Wharf Demo spacious camera (FOV 48, Dist 2950 cm, Height 1020 cm, Pitch -15.5 deg)
        // matching yesterday's exact character-to-screen ratio (~7%) with soft HD-2D tilt-shift & vignette!
        ACameraActor* Cam = InWorld->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Pos + FVector(-2950.0, 0.0, 1020.0), FRotator(-15.5f, 0.f, 0.f), SP);
        if (Cam)
        {
            if (auto* CC = Cam->GetCameraComponent())
            {
                CC->SetFieldOfView(48.0f);
                CC->bConstrainAspectRatio = false;
                CC->PostProcessBlendWeight = 1.0f;
                CC->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = true;
                CC->PostProcessSettings.bOverride_DepthOfFieldFstop = true;
                CC->PostProcessSettings.bOverride_DepthOfFieldSensorWidth = true;
                CC->PostProcessSettings.bOverride_VignetteIntensity = true;
                CC->PostProcessSettings.DepthOfFieldFstop = 2.4f;
                CC->PostProcessSettings.DepthOfFieldSensorWidth = 36.0f;
                CC->PostProcessSettings.DepthOfFieldFocalDistance = 3100.0f;
                CC->PostProcessSettings.VignetteIntensity = 0.48f;
            }
            ExplorerCam = Cam;
            if (APlayerController* PC = InWorld->GetFirstPlayerController())
            {
                if (APawn* P = PC->GetPawn())
                {
                    P->DisableInput(PC);
                    P->SetActorHiddenInGame(true);
                    P->SetActorEnableCollision(false);
                }
                PC->SetViewTarget(Cam);
            }
        }

        CollectBobbingShips(InWorld);
        FadeTrees.Reset();
        for (TActorIterator<AStaticMeshActor> ItT(InWorld); ItT; ++ItT)
        {
            if (!ItT->ActorHasTag(FName(TEXT("Boston1840Tree")))) continue;
            FFadeTree FT;
            FT.Actor = *ItT;
            if (auto* SMC = ItT->GetStaticMeshComponent())
            {
                if (UStaticMesh* SM = SMC->GetStaticMesh())
                {
                    FT.RealBox = SM->GetBoundingBox().TransformBy(ItT->GetActorTransform());
                }
                const int32 NumMats = SMC->GetNumMaterials();
                for (int32 m = 0; m < NumMats; ++m)
                {
                    if (UMaterialInterface* Mat = SMC->GetMaterial(m))
                    {
                        float DummyVal = 1.0f;
                        if (Mat->GetScalarParameterValue(FName(TEXT("TreeOpacity")), DummyVal))
                        {
                            if (UMaterialInstanceDynamic* MID = SMC->CreateAndSetMaterialInstanceDynamic(m))
                            {
                                MID->SetScalarParameterValue(FName(TEXT("TreeOpacity")), 1.0f);
                                FT.MIDs.Add(MID);
                            }
                        }
                    }
                }
            }
            if (!FT.RealBox.IsValid) FT.RealBox = ItT->GetComponentsBoundingBox(true);
            FadeTrees.Add(MoveTemp(FT));
        }
        LoadBuildingCatalog();
        if (MiniMap.IsValid())
        {
            MiniMap->Buildings = &Buildings;
            MiniMap->ChunkIdx = ChunkIdx;
        }
        if (LabelsLayer.IsValid())
        {
            LabelsLayer->World = InWorld;
            LabelsLayer->Buildings = &Buildings;
            LabelsLayer->bEnabled = bShowBuildingLabels;
        }
        SpawnPartyAndNPCs(InWorld);

        if (FSlateApplication::IsInitialized() && !InputProcessor.IsValid())
        {
            InputProcessor = MakeShared<FChunkExplorerInput>(StaticCastSharedRef<SChunkExplorerOverlay>(AsShared()));
            FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor, 0);
        }

        WarpTo(0);
    }

    void ResetPartyTrail()
    {
        PartyTrail.Reset();
        for (int32 i = 0; i < 24; ++i)
        {
            PartyTrail.Add(Pos - FVector(i * 14.0, 0.0, 0.0));
        }
        if (Party.Num() >= 3)
        {
            const bool FlatChunk = (ChunkIdx == 2 || ChunkIdx == 4);
            Party[0].Pos = Pos;
            Party[1].Pos = Pos + FVector(-110.0, -28.0, 0.0);
            Party[1].Pos.Z = AnalyticalGroundZ(Party[1].Pos.X, Party[1].Pos.Y, FlatChunk);
            Party[2].Pos = Pos + FVector(-215.0,  26.0, 0.0);
            Party[2].Pos.Z = AnalyticalGroundZ(Party[2].Pos.X, Party[2].Pos.Y, FlatChunk);
        }
    }

    void WarpTo(int32 Index)
    {
        const auto& Pts = WarpPoints();
        if (!Pts.IsValidIndex(Index)) return;
        WarpIndex = Index;
        Pos = Pts[Index].Pos;
        LocationLabel = Pts[Index].Name;
        SnapToGround(Pos);
        UpdateLocationName();
        ResetPartyTrail();
        CamLookLead = FVector::ZeroVector;
        SyncCamera(1.0f, true);
        for (int32 i = 0; i < Party.Num(); ++i)
        {
            UpdateSpriteActor(Party[i], false, false, FVector::ZeroVector, 0.0, i * 0.9);
        }
    }

    static double AnalyticalGroundZ(double X, double Y, bool IsChunk2 = false)
    {
        if (IsChunk2) return 4.0;
        if (X <= 5600.0) return 4.0;
        if (X <= 15200.0) return 420.0 * ((X - 5600.0) / (15200.0 - 5600.0)) + 4.0;
        const double T = FMath::Min(1.0, (X - 15200.0) / 4500.0);
        return 420.0 + 55.0 * (1.0 - (1.0 - T) * (1.0 - T)) + 4.0;
    }

    static bool OnWharfFootprint(double X, double Y)
    {
        if (X >= -100.0) return true;
        if (X >= -3820.0 && FMath::Abs(Y) <= 300.0) return true;                                  // Long Wharf
        if (X >= -2180.0 && X <= -1720.0 && Y >= 220.0 && Y <= 1890.0) return true;               // T Wharf Neck
        if (X >= -3120.0 && X <= -1380.0 && Y >= 1600.0 && Y <= 2100.0) return true;              // T Wharf
        if (X >= -2170.0 && Y >= 3300.0 && Y <= 3800.0) return true;                              // City Wharf
        if (X >= -3520.0 && Y >= -2620.0 && Y <= -2080.0) return true;                            // Central Wharf
        if (X >= -2920.0 && Y >= -4960.0 && Y <= -4440.0) return true;                            // India Wharf
        return false;
    }

    void AddIgnoredSprites(FCollisionQueryParams& Params) const
    {
        if (ExplorerCam.IsValid()) Params.AddIgnoredActor(ExplorerCam.Get());
        for (const auto& P : Party)
        {
            if (P.Body.IsValid()) Params.AddIgnoredActor(P.Body.Get());
            if (P.Shadow.IsValid()) Params.AddIgnoredActor(P.Shadow.Get());
        }
        for (const auto& N : Townsfolk)
        {
            if (N.Body.IsValid()) Params.AddIgnoredActor(N.Body.Get());
            if (N.Shadow.IsValid()) Params.AddIgnoredActor(N.Shadow.Get());
        }
    }

    double ShipHeaveForDeck(int32 DeckIdx) const
    {
        const auto& Decks = BoardableDecks();
        if (!Decks.IsValidIndex(DeckIdx)) return 0.0;
        const auto& D = Decks[DeckIdx];
        double BestDist2 = 1e12;
        double BestHeave = 0.0;
        for (const auto& BS : Ships)
        {
            const double D2 = FMath::Square(BS.BaseLoc.X - D.CenterX) + FMath::Square(BS.BaseLoc.Y - D.CenterY);
            if (D2 < BestDist2)
            {
                BestDist2 = D2;
                BestHeave = BS.CurHeaveZ;
            }
        }
        return BestHeave;
    }

    // Returns true if (X, Y) is on one of the 5 wide boarding gangplanks or spacious ship decks, writing exact surface Z!
    bool SampleBoardableShipZ(double X, double Y, double& OutZ, int32* OutDeckIdx = nullptr) const
    {
        const auto& Decks = BoardableDecks();
        for (int32 i = 0; i < Decks.Num(); ++i)
        {
            const auto& D = Decks[i];
            const double Heave = ShipHeaveForDeck(i);
            // 1. Wide 240 cm unobstructed gangplank corridor from pier edge onto ship waist deck
            const double YMin = FMath::Min(D.PierY, D.DeckY) - 60.0;
            const double YMax = FMath::Max(D.PierY, D.DeckY) + 60.0;
            if (FMath::Abs(X - D.PlankX) <= 120.0 && Y >= YMin && Y <= YMax)
            {
                double TipZ = D.DeckZ + Heave;
                for (const auto& GP : Gangplanks)
                {
                    if (GP.DeckIdx == i) { TipZ = GP.LiveTipZ; break; }
                }
                const double T = FMath::Clamp((Y - D.PierY) / (D.DeckY - D.PierY), 0.0, 1.0);
                OutZ = FMath::Lerp(4.0, TipZ, T);
                if (OutDeckIdx) *OutDeckIdx = i;
                return true;
            }
            // 2. Spacious oval ship deck (walk smoothly bow-to-stern & port-to-starboard with zero gunwale snags!)
            const double NX = (X - D.CenterX) / D.HalfLen;
            const double NY = (Y - D.CenterY) / D.HalfBeam;
            if (NX * NX + NY * NY <= 1.0)
            {
                // Natural sheer climb up toward raised forecastle & quarterdeck at bow/stern
                const double Sheer = 52.0 * (NX * NX);
                OutZ = D.DeckZ + Sheer + Heave;
                if (OutDeckIdx) *OutDeckIdx = i;
                return true;
            }
        }
        return false;
    }

    // Traces downward onto walkable stairs, Meshy granite portico steps, and stone terraces (up to +52 cm step-up!)
    // Uses a 5-point foot footprint & 0.42f slope threshold so sculpted 3D staircases NEVER drop or snag the player!
    double SampleWalkableGroundZ(double X, double Y, double RefZ) const
    {
        const double BaseZ = AnalyticalGroundZ(X, Y, ChunkIdx == 2 || ChunkIdx == 4);
        UWorld* W = World.Get();
        if (!W || (ChunkIdx == 1 && X < -80.0)) return BaseZ;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(ChunkStairs), true);
        AddIgnoredSprites(Params);
        static const FVector2D Offs[5] = { {0, 0}, {12, 0}, {-12, 0}, {0, 12}, {0, -12} };
        double BestZ = BaseZ;
        const double MaxTop = FMath::Max(BaseZ, RefZ) + 64.0;
        for (const FVector2D& O : Offs)
        {
            const FVector Top(X + O.X, Y + O.Y, MaxTop);
            const FVector Bot(X + O.X, Y + O.Y, BaseZ - 24.0);
            FHitResult Hit;
            if (W->LineTraceSingleByChannel(Hit, Top, Bot, ECC_Visibility, Params))
            {
                if (Hit.ImpactNormal.Z >= 0.42f)
                {
                    const double HitZ = Hit.ImpactPoint.Z + 1.5;
                    if (HitZ >= BaseZ - 6.0 && HitZ <= BaseZ + 360.0 && HitZ <= RefZ + 52.0)
                    {
                        BestZ = FMath::Max(BestZ, HitZ);
                    }
                }
            }
        }
        return BestZ;
    }

    bool CanStandAt(const FVector& FromPos, const FVector& TryPos) const
    {
        UWorld* W = World.Get();
        if (!W) return true;

        // Solid NPC collision everywhere (docks, ship decks & streets!): smoothly glide around NPCs instead of walking through them!
        for (const auto& N : Townsfolk)
        {
            if (N.HiddenByRowCut) continue;
            if (FMath::Abs(N.Pos.Z - FromPos.Z) > 130.0) continue;
            const double CurD2 = FMath::Square(FromPos.X - N.Pos.X) + FMath::Square(FromPos.Y - N.Pos.Y);
            const double TryD2 = FMath::Square(TryPos.X - N.Pos.X) + FMath::Square(TryPos.Y - N.Pos.Y);
            if (TryD2 < 52.0 * 52.0 && TryD2 < CurD2)
            {
                return false;
            }
        }

        // Harbor zone (Chunk #1 only, X < -80): use clean analytical wharves + wide gangplanks + spacious open ship decks!
        if (ChunkIdx == 1 && TryPos.X < -80.0)
        {
            double ShipZ = 0.0;
            if (SampleBoardableShipZ(TryPos.X, TryPos.Y, ShipZ)) return true;
            return OnWharfFootprint(TryPos.X, TryPos.Y);
        }
        // Chunk #2 Frog Pond & Public Garden Lagoon water boundaries (allow walking cleanly across the arched Lagoon Footbridge!)
        if (ChunkIdx == 2)
        {
            if (TryPos.X > 9075.0 && TryPos.X < 11125.0 && TryPos.Y > -225.0 && TryPos.Y < 1625.0) return false;
            if (TryPos.X > 15775.0 && TryPos.X < 17225.0 && TryPos.Y > -2425.0 && TryPos.Y < 2425.0 && FMath::Abs(TryPos.Y) > 135.0) return false;
            if (TryPos.X < -250.0 || TryPos.X > 18600.0 || TryPos.Y < -6600.0 || TryPos.Y > 6000.0) return false;
        }
        else if (ChunkIdx == 3)
        {
            if (TryPos.X < -600.0 || TryPos.X > 17200.0 || TryPos.Y < -5100.0 || TryPos.Y > 5100.0) return false;
        }
        else if (ChunkIdx == 4)
        {
            if (TryPos.X < -600.0 || TryPos.X > 18450.0 || TryPos.Y < -5100.0 || TryPos.Y > 5100.0) return false;
            // Charles River shoreline at X = 14790: allow walking smoothly across Canal Bridge (Y=-120) & Warren/Lowell Bridge (Y=+3540)!
            if (TryPos.X > 14790.0)
            {
                const bool OnCanalBridge  = FMath::Abs(TryPos.Y - (-120.0)) <= 235.0;
                const bool OnWarrenBridge = FMath::Abs(TryPos.Y - 3540.0) <= 235.0;
                if (!OnCanalBridge && !OnWarrenBridge) return false;
            }
        }
        else
        {
            if (TryPos.Y < -7800.0 || TryPos.Y > 6200.0 || TryPos.X > 17400.0) return false;
        }

        const double TryGround = SampleWalkableGroundZ(TryPos.X, TryPos.Y, FromPos.Z);
        if (TryGround - FromPos.Z > 48.0) return false; // Too tall to step up (wall / counter)

        FCollisionQueryParams Params(SCENE_QUERY_STAT(ChunkWalk), true);
        AddIgnoredSprites(Params);

        const FVector Delta = TryPos - FromPos;
        const FVector Dir2D = FVector(Delta.X, Delta.Y, 0.0).GetSafeNormal();

        // Low knee-height curb/apron guard: ONLY fire when neither the target spot NOR 24 cm ahead is a walkable
        // staircase tread! That lets Adam stride smoothly up Tremont Theatre / Court House / King's Chapel / Custom
        // House granite steps while still blocking unwalkable raised sidewalk aprons & stone walls!
        const double AheadGround = SampleWalkableGroundZ(TryPos.X + Dir2D.X * 24.0, TryPos.Y + Dir2D.Y * 24.0, FromPos.Z);
        if (TryGround <= FromPos.Z + 4.0 && AheadGround <= FromPos.Z + 5.0)
        {
            FHitResult LowHit;
            const FVector LowStart(FromPos.X, FromPos.Y, FromPos.Z + 30.0);
            const FVector LowEnd(TryPos.X + Dir2D.X * 6.0, TryPos.Y + Dir2D.Y * 6.0, FromPos.Z + 30.0);
            if (W->SweepSingleByChannel(LowHit, LowStart, LowEnd, FQuat::Identity, ECC_Visibility,
                                        FCollisionShape::MakeSphere(15.f), Params))
            {
                if (!LowHit.bStartPenetrating && LowHit.ImpactNormal.Z < 0.42f)
                {
                    return false;
                }
            }
        }

        // Torso 3D capsule lifted cleanly above knee/step-riser height (bottom sits at +60 cm above tread):
        // climbs every Meshy & granite staircase effortlessly without snagging risers, while keeping cart wheels,
        // market stalls, columns, trees & building walls 100% solid!
        const double SweepBaseZ = FMath::Max(FromPos.Z, TryGround);
        const FCollisionShape TorsoCap = FCollisionShape::MakeCapsule(22.f, 42.f);
        const FVector StartCap(FromPos.X, FromPos.Y, SweepBaseZ + 102.0);
        const FVector EndCap(TryPos.X + Dir2D.X * 8.0, TryPos.Y + Dir2D.Y * 8.0, TryGround + 102.0);
        FHitResult CapHit;
        if (W->SweepSingleByChannel(CapHit, StartCap, EndCap, FQuat::Identity, ECC_Visibility, TorsoCap, Params))
        {
            if (CapHit.bStartPenetrating)
            {
                // Anti-trap guarantee: NEVER trap the player on stairs/corners if the target position is clear
                // OR moves away from the penetration normal!
                if (!W->OverlapAnyTestByChannel(FVector(TryPos.X, TryPos.Y, TryGround + 102.0), FQuat::Identity, ECC_Visibility, TorsoCap, Params))
                {
                    return true;
                }
                const FVector EscapeN(CapHit.Normal.X, CapHit.Normal.Y, 0.0);
                if (FVector::DotProduct(Dir2D, EscapeN) <= 0.10) return false;
            }
            else if (CapHit.ImpactNormal.Z < 0.45f)
            {
                return false;
            }
        }
        return true;
    }

    void SnapToGround(FVector& P) const
    {
        double ShipZ = 0.0;
        if (ChunkIdx == 1 && P.X < -80.0 && SampleBoardableShipZ(P.X, P.Y, ShipZ))
        {
            P.Z = ShipZ;
            return;
        }
        P.Z = SampleWalkableGroundZ(P.X, P.Y, P.Z);
    }

    void LoadBuildingCatalog()
    {
        Buildings.Reset();
        const TCHAR* TsvRel = (ChunkIdx == 4) ? TEXT("Study/Boston1840/chunk4_buildings.tsv")
            : ((ChunkIdx == 3) ? TEXT("Study/Boston1840/chunk3_buildings.tsv")
            : ((ChunkIdx == 2) ? TEXT("Study/Boston1840/chunk2_buildings.tsv") : TEXT("Study/Boston1840/chunk1_buildings.tsv")));
        const FString TsvPath = FPaths::Combine(FPaths::ProjectContentDir(), TsvRel);
        FString Raw;
        if (!FFileHelper::LoadFileToString(Raw, *TsvPath)) return;
        TArray<FString> Lines;
        Raw.ParseIntoArrayLines(Lines, true);
        for (const FString& Line : Lines)
        {
            if (Line.StartsWith(TEXT("#"))) continue;
            TArray<FString> Cols;
            Line.ParseIntoArray(Cols, TEXT("\t"), false);
            if (Cols.Num() < 9) continue;
            FChunkBuildingInfo Info;
            Info.Id = Cols[0];
            Info.Name = Cols[1];
            Info.Street = Cols[2];
            Info.X0 = FCString::Atod(*Cols[3]);
            Info.X1 = FCString::Atod(*Cols[4]);
            Info.Y0 = FCString::Atod(*Cols[5]);
            Info.Y1 = FCString::Atod(*Cols[6]);
            Info.ZBase = FCString::Atod(*Cols[7]);
            Info.ZTop = FCString::Atod(*Cols[8]);
            Buildings.Add(MoveTemp(Info));
        }
    }

    void UpdateLocationName()
    {
        // Always update NearestBuildingLabel from our exact single-source-of-truth building catalog!
        NearestBuildingLabel = (Pos.X < -80.0) ? TEXT("Boston Harbor Docks") : TEXT("Open Street");
        double BestDist = 1800.0;
        for (const auto& B : Buildings)
        {
            const double DX = FMath::Max(0.0, FMath::Max(B.X0 - Pos.X, Pos.X - B.X1));
            const double DY = FMath::Max(0.0, FMath::Max(B.Y0 - Pos.Y, Pos.Y - B.Y1));
            const double D = FMath::Sqrt(DX * DX + DY * DY);
            if (D < BestDist)
            {
                BestDist = D;
                NearestBuildingLabel = FString::Printf(TEXT("[%s] %s"), *B.Id, *B.Name);
            }
        }

        if (ChunkIdx == 4)
        {
            if (Pos.X < 1150.0) LocationLabel = TEXT("Hanover Street & Bowdoin Square");
            else if (Pos.X < 4250.0) LocationLabel = (Pos.Y > 400.0) ? TEXT("Portland Street · Bulfinch Triangle") : TEXT("Merrimac Street · Bulfinch Triangle");
            else if (Pos.X < 7600.0) LocationLabel = (Pos.Y > 400.0) ? TEXT("Leverett Street") : TEXT("Green & Chambers Street");
            else if (Pos.X < 11250.0) LocationLabel = (Pos.Y > 800.0) ? TEXT("Causeway Street · Depot Plaza") : TEXT("Blossom & Allen Street · M.G.H.");
            else if (Pos.X < 14790.0) LocationLabel = (Pos.Y < -2650.0) ? TEXT("Hospital Green · West End") : TEXT("Causeway Waterfront · Charles River");
            else LocationLabel = (Pos.Y > 1500.0) ? TEXT("Lowell R.R. & Warren Bridge") : TEXT("Canal Bridge · Charles River");
            return;
        }
        if (ChunkIdx == 3)
        {
            if (Pos.X < 1150.0) LocationLabel = TEXT("Somerset & Tremont Street");
            else if (Pos.X < 3200.0) LocationLabel = (FMath::Abs(Pos.Y) < 1100.0) ? TEXT("Pemberton Square Courtyard") : TEXT("Pemberton Square");
            else if (Pos.X < 6300.0) LocationLabel = TEXT("Bowdoin Street");
            else if (Pos.X < 10000.0) LocationLabel = (Pos.Y > -800.0 && Pos.Y < 2000.0) ? TEXT("Beacon Hill · State House Plaza") : TEXT("Beacon & Joy Street");
            else if (Pos.X < 13700.0)
            {
                if (Pos.Y > -1100.0 && Pos.Y < 1300.0) LocationLabel = TEXT("Louisburg Square");
                else if (Pos.Y < -2300.0 && Pos.Y > -3400.0) LocationLabel = TEXT("Acorn Street");
                else LocationLabel = TEXT("Mount Vernon & West Cedar");
            }
            else LocationLabel = TEXT("Charles Street · Beacon Hill");
            return;
        }
        if (ChunkIdx == 2)
        {
            if (Pos.X < 1300.0) LocationLabel = TEXT("Washington Street");
            else if (Pos.X < 4300.0) LocationLabel = TEXT("Tremont Street");
            else if (Pos.X < 6400.0) LocationLabel = (Pos.Y > 4500.0) ? TEXT("Granary Burying Ground") : TEXT("Tremont Shop Row");
            else if (Pos.X < 7050.0) LocationLabel = TEXT("Tremont Street Mall");
            else if (Pos.X < 13650.0)
            {
                if (Pos.X > 8750.0 && Pos.X < 11450.0 && Pos.Y > -550.0 && Pos.Y < 1950.0) LocationLabel = TEXT("Boston Common · Frog Pond");
                else LocationLabel = TEXT("Boston Common");
            }
            else if (Pos.X < 14600.0) LocationLabel = TEXT("Charles Street");
            else if (Pos.X > 15650.0 && Pos.X < 17350.0 && FMath::Abs(Pos.Y) < 200.0) LocationLabel = TEXT("Public Garden Footbridge");
            else LocationLabel = TEXT("Public Garden");
            return;
        }
        double TmpShipZ = 0.0;
        int32 DeckIdx = -1;
        if (Pos.X < -80.0 && SampleBoardableShipZ(Pos.X, Pos.Y, TmpShipZ, &DeckIdx) && BoardableDecks().IsValidIndex(DeckIdx))
        {
            LocationLabel = BoardableDecks()[DeckIdx].ShipName;
            return;
        }
        if (Pos.X < -100.0)
        {
            if (Pos.Y > 3000.0) LocationLabel = TEXT("City Wharf");
            else if (Pos.Y > 600.0) LocationLabel = TEXT("T Wharf");
            else if (Pos.Y < -3700.0) LocationLabel = TEXT("India Wharf");
            else if (Pos.Y < -1400.0) LocationLabel = TEXT("Central Wharf");
            else LocationLabel = TEXT("Long Wharf");
        }
        else if (Pos.X < 1150.0)
        {
            LocationLabel = (Pos.Y < -500.0) ? TEXT("India Street") : TEXT("Commercial Street");
        }
        else if (Pos.Y > 1550.0 && Pos.Y < 4750.0 && Pos.X < 8800.0)
        {
            if (Pos.X > 6200.0) LocationLabel = TEXT("Dock Square · Faneuil Hall");
            else if (Pos.Y < 2450.0) LocationLabel = TEXT("South Market Street");
            else LocationLabel = TEXT("North Market Street");
        }
        else if (FMath::Abs(Pos.Y) < 620.0 && Pos.X < 9200.0)
        {
            LocationLabel = TEXT("State Street");
        }
        else if (Pos.X < 4350.0)
        {
            LocationLabel = (Pos.Y >= 0.0) ? TEXT("Merchants Row") : TEXT("Broad Street");
        }
        else if (Pos.X < 6250.0)
        {
            LocationLabel = (Pos.Y >= 0.0) ? TEXT("Exchange Street") : TEXT("Kilby Street");
        }
        else if (Pos.X < 9400.0)
        {
            LocationLabel = (Pos.Y >= 1450.0) ? TEXT("Dock Square") : ((Pos.Y >= 0.0) ? TEXT("Devonshire Street") : TEXT("Congress Street"));
        }
        else if (Pos.X < 10750.0)
        {
            if (FMath::Abs(Pos.Y) < 700.0) LocationLabel = TEXT("Washington St. · Old State House");
            else if (Pos.Y < -4400.0) LocationLabel = TEXT("Washington St. & School St.");
            else LocationLabel = TEXT("Washington Street");
        }
        else if (Pos.X < 14350.0)
        {
            if (Pos.Y > 400.0) LocationLabel = TEXT("Court Street");
            else if (Pos.Y > -2450.0) LocationLabel = TEXT("Court Square");
            else LocationLabel = TEXT("School Street");
        }
        else
        {
            LocationLabel = TEXT("Tremont Street");
        }
    }

    void SyncCamera(float Dt = 0.016f, bool Snap = false, FVector MoveDir = FVector::ZeroVector)
    {
        if (!ExplorerCam.IsValid()) return;

        struct FVista { double X, Y, Radius; float ExtraDist, ExtraHeight, PitchOffset; };
        static const FVista Vistas[] = {
            {10300.0, -3650.0, 1500.0, 260.0f, -15.0f, +2.6f }, // King's Chapel portico & steeple!
            {  580.0, -1250.0, 1100.0, 180.0f, -15.0f, +2.0f }, // 1840s Custom House!
            { 7250.0,     0.0, 1200.0, 200.0f, -15.0f, +2.0f }, // Old State House!
            { 2580.0,  2080.0, 1400.0, 220.0f, -10.0f, +1.8f }, // Quincy Market & Faneuil Hall!
            {-2550.0,     0.0, 1200.0, 180.0f, -20.0f, +1.6f }, // Long Wharf tall ships!
        };
        float ExtraDist = 0.f, ExtraHeight = 0.f, PitchOffset = 0.f;
        for (const auto& V : Vistas)
        {
            const double D = FMath::Sqrt(FMath::Square(Pos.X - V.X) + FMath::Square(Pos.Y - V.Y));
            if (D < V.Radius)
            {
                const float W = FMath::SmoothStep(0.f, 1.f, float(1.0 - D / V.Radius));
                ExtraDist = FMath::Max(ExtraDist, V.ExtraDist * W);
                ExtraHeight = FMath::Min(ExtraHeight, V.ExtraHeight * W);
                PitchOffset = FMath::Max(PitchOffset, V.PitchOffset * W);
            }
        }

        const FVector TargetLead(MoveDir.X * 80.0, MoveDir.Y * 145.0, 0.0);
        CamLookLead = Snap ? FVector::ZeroVector : FMath::VInterpTo(CamLookLead, TargetLead, Dt, 2.8f);

        // Original Wharf Demo spacious camera (FOV 48, Dist 2950 cm, Height 1020 cm, Pitch -15.5 deg)!
        const double Dist = 2950.0 + ExtraDist;
        double TargetHeight = 1020.0 + ExtraHeight;
        float TargetPitch = -15.5f + PitchOffset;

        // Full-Street South Cutaway: cleanly hides ENTIRE procedural street rows the INSTANT you step behind
        // their back wall (multi-row Hero Landmarks stay solid via RealBox.Max.X >= Pos.X - 30 until passed!).
        static const double RowEnterC1[6] = { 1790.0, 4970.0, 6920.0, 10650.0, 12500.0, 14320.0 };
        static const double RowCutC1[7]   = { -99999.0, 1840.0, 5020.0, 6970.0, 10710.0, 12570.0, 14380.0 };
        static const double RowEnterC2[2] = { 1865.0, 4915.0 };
        static const double RowCutC2[3]   = { -99999.0, 1940.0, 4990.0 };
        static const double RowEnterC3[4] = { 1865.0, 4935.0, 8315.0, 11965.0 };
        static const double RowCutC3[5]   = { -99999.0, 1940.0, 5010.0, 8390.0, 12040.0 };
        static const double RowEnterC4[4] = { 1865.0, 4935.0, 8315.0, 11965.0 };
        static const double RowCutC4[5]   = { -99999.0, 1940.0, 5010.0, 8390.0, 12040.0 };
        const double* RowEnterX = (ChunkIdx == 4) ? RowEnterC4 : ((ChunkIdx == 3) ? RowEnterC3 : ((ChunkIdx == 2) ? RowEnterC2 : RowEnterC1));
        const double* RowCutX   = (ChunkIdx == 4) ? RowCutC4   : ((ChunkIdx == 3) ? RowCutC3   : ((ChunkIdx == 2) ? RowCutC2   : RowCutC1));
        const int32 NumRows     = (ChunkIdx == 4 || ChunkIdx == 3) ? 4 : ((ChunkIdx == 2) ? 2 : 6);
        int32 TargetRow = 0;
        for (int32 r = 0; r < NumRows; ++r)
        {
            const double Thresh = RowEnterX[r] + ((CurrentStreetRow > r) ? -65.0 : 25.0);
            if (Pos.X >= Thresh) TargetRow = r + 1;
        }
        if (Snap)
        {
            CurrentStreetRow = TargetRow;
            ActiveStreetCutX = RowCutX[CurrentStreetRow];
            PrevStreetCutX = ActiveStreetCutX;
            StreetCutFade = (CurrentStreetRow > 0) ? 1.0f : 0.0f;
        }
        else if (TargetRow != CurrentStreetRow)
        {
            if (TargetRow > CurrentStreetRow)
            {
                // Advancing North onto a new street: keep already-hidden rows at 100%, smoothly dissolve the newly passed South row!
                PrevStreetCutX = RowCutX[CurrentStreetRow];
                ActiveStreetCutX = RowCutX[TargetRow];
                StreetCutFade = 0.0f;
            }
            else
            {
                // Returning South: smoothly fade the row we're stepping back toward from 1 -> 0!
                PrevStreetCutX = RowCutX[TargetRow];
                ActiveStreetCutX = RowCutX[CurrentStreetRow];
                StreetCutFade = 1.0f;
            }
            CurrentStreetRow = TargetRow;
        }
        const float TargetRowAlpha = (ActiveStreetCutX > RowCutX[CurrentStreetRow] + 10.0) ? 0.0f : ((CurrentStreetRow > 0) ? 1.0f : 0.0f);
        StreetCutFade = Snap ? TargetRowAlpha : FMath::FInterpTo(StreetCutFade, TargetRowAlpha, Dt, 7.5f);
        if (TargetRowAlpha < 0.01f && StreetCutFade < 0.02f)
        {
            ActiveStreetCutX = RowCutX[CurrentStreetRow];
            PrevStreetCutX = ActiveStreetCutX;
            StreetCutFade = (CurrentStreetRow > 0) ? 1.0f : 0.0f;
        }
        const double EffectiveCutX = (StreetCutFade > 0.35f) ? ActiveStreetCutX : PrevStreetCutX;

        // Hide Meshy Hero Landmarks, 3D Trees & NPCs strictly South of EffectiveCutX as a clean unified street layer,
        // PLUS hide waterfront ships blocking the party along the bottom of the brick waterfront road (Pos.X >= -75)!
        TSet<TWeakObjectPtr<AActor>> BlockingMeshy;
        if (UWorld* W = World.Get())
        {
            const FVector EyeCam(Pos.X - Dist + CamLookLead.X, Pos.Y + CamLookLead.Y, Pos.Z + TargetHeight);
            const FVector AdamCenter(Pos.X, Pos.Y, Pos.Z + 125.0);

            // Compute exact un-inflated world bounds for Meshy landmarks & trees (ignoring bounds_scale=1.8!):
            // - A multi-row landmark (Custom House, Quincy Market, Faneuil Hall, Court House) NEVER disappears while
            //   its northern half still extends beside/ahead of the party (RealBox.Max.X >= Pos.X - 30 cm), preventing
            //   walking into an invisible building!
            // - Once the ENTIRE building is South of EffectiveCutX (OR strictly South of the party AND blocking the
            //   camera sightline), it cleanly hides and reveals its dark cross-hatched architectural footprint pad!
            const FVector CamPts[2] = { EyeCam, Snap ? EyeCam : CamCurrentPos };
            for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
            {
                const bool IsHero = It->ActorHasTag(FName(TEXT("Boston1840Hero")));
                const bool IsShip = It->ActorHasTag(FName(TEXT("Boston1840Ship")));
                if (!IsHero && !IsShip) continue;

                FBox RealBox(ForceInit);
                if (auto* SMC = It->GetStaticMeshComponent())
                {
                    if (UStaticMesh* SM = SMC->GetStaticMesh())
                    {
                        RealBox = SM->GetBoundingBox().TransformBy(It->GetActorTransform());
                    }
                }
                if (!RealBox.IsValid) RealBox = It->GetComponentsBoundingBox(true);

                if (IsShip)
                {
                    if (EffectiveCutX > -9000.0 && RealBox.Max.X < EffectiveCutX)
                    {
                        BlockingMeshy.Add(*It);
                    }
                    continue;
                }

                // Multi-row safety: NEVER hide a hero landmark while its northern wall is still beside/ahead of Adam!
                if (IsHero && RealBox.Max.X >= Pos.X - 30.0) continue;

                // Once the party has cleared the Hero's ENTIRE back wall (RealBox.Max.X < Pos.X - 30) AND its street
                // front lies South of EffectiveCutX (RealBox.Min.X < EffectiveCutX), keep it cleanly hidden as part of
                // that passed street row — ZERO popping in/out while walking left/right behind deeper landmarks!
                if (EffectiveCutX > -9000.0 && (RealBox.Max.X < EffectiveCutX + 80.0 || (IsHero && RealBox.Min.X < EffectiveCutX)))
                {
                    BlockingMeshy.Add(*It);
                }
                else if (IsHero && RealBox.Max.X < Pos.X - 30.0)
                {
                    // Fallback sightline check against BOTH EyeCam and live trailing CamCurrentPos
                    const FBox PadBox = RealBox.ExpandBy(FVector(60.0, 120.0, 120.0));
                    bool HitHero = false;
                    for (const auto& Member : Party)
                    {
                        const FVector MPt(Member.Pos.X, Member.Pos.Y, Member.Pos.Z + 115.0);
                        for (const FVector& CP : CamPts)
                        {
                            if (FMath::LineBoxIntersection(PadBox, CP, MPt, MPt - CP))
                            {
                                BlockingMeshy.Add(*It);
                                HitHero = true;
                                break;
                            }
                        }
                        if (HitHero) break;
                    }
                }
            }

            // Smooth UNIFORM whole-tree Bayer fade (ZERO half-sliced hollow stumps, ZERO pop while running!):
            // Checks both EyeCam and live trailing CamCurrentPos against all 3 party members (Adam, Sandra & Joey).
            for (auto& FT : FadeTrees)
            {
                if (!FT.Actor.IsValid()) continue;
                bool ShouldFade = (EffectiveCutX > -9000.0 && FT.RealBox.Max.X < EffectiveCutX);
                const FVector TC = FT.RealBox.GetCenter();
                if (!ShouldFade && TC.X < Pos.X + 45.0)
                {
                    const FBox CanopyBox = FT.RealBox.ExpandBy(FVector(240.0, 300.0, 220.0));
                    for (const auto& Member : Party)
                    {
                        for (const double HZ : { 95.0, 185.0 })
                        {
                            const FVector MPt(Member.Pos.X, Member.Pos.Y, Member.Pos.Z + HZ);
                            for (const FVector& CP : CamPts)
                            {
                                if (CanopyBox.IsInsideOrOn(CP) || FMath::LineBoxIntersection(CanopyBox, CP, MPt, MPt - CP))
                                {
                                    ShouldFade = true;
                                    break;
                                }
                            }
                            if (ShouldFade) break;
                        }
                        if (ShouldFade) break;
                    }
                }
                const float TargetAlpha = ShouldFade ? 0.0f : 1.0f;
                FT.Alpha = Snap ? TargetAlpha : FMath::FInterpTo(FT.Alpha, TargetAlpha, Dt, ShouldFade ? 12.0f : 7.5f);
                if (FT.MIDs.Num() > 0)
                {
                    const bool FullyGone = (FT.Alpha < 0.025f);
                    if (FT.Actor->IsHidden() != FullyGone) FT.Actor->SetActorHiddenInGame(FullyGone);
                    if (!FullyGone)
                    {
                        for (const auto& MID : FT.MIDs)
                        {
                            if (MID.IsValid()) MID->SetScalarParameterValue(FName(TEXT("TreeOpacity")), FT.Alpha);
                        }
                    }
                }
                else
                {
                    if (FT.Actor->IsHidden() != ShouldFade) FT.Actor->SetActorHiddenInGame(ShouldFade);
                }
            }

            // Bulletproof bounding-box corridor check for moored ships whenever Adam is on the waterfront brick road
            // or seawall edge (Pos.X >= -75 cm): checks EVERY party member (Adam, Sandra & Joey) against BOTH target
            // and live camera positions so ships NEVER block the party along the bottom of the brick road, while
            // NEVER popping ships out when exploring out on the harbor piers (Pos.X < -75 cm)!
            if (Pos.X >= -75.0)
            {
                for (const auto& BS : Ships)
                {
                    if (!BS.Actor.IsValid()) continue;
                    FBox ShipBox = BS.Actor->GetComponentsBoundingBox(true);
                    if (!ShipBox.IsValid) continue;
                    ShipBox = ShipBox.ExpandBy(FVector(100.0, 150.0, 150.0));
                    if (ShipBox.Min.X >= Pos.X - 40.0) continue;
                    bool BlocksParty = false;
                    for (const auto& Member : Party)
                    {
                        const FVector MPt(Member.Pos.X, Member.Pos.Y, Member.Pos.Z + 115.0);
                        for (const FVector& CP : CamPts)
                        {
                            if (FMath::LineBoxIntersection(ShipBox, CP, MPt, MPt - CP))
                            {
                                BlocksParty = true;
                                break;
                            }
                        }
                        if (BlocksParty) break;
                    }
                    if (!BlocksParty && FMath::LineBoxIntersection(ShipBox, EyeCam, AdamCenter, AdamCenter - EyeCam))
                    {
                        BlocksParty = true;
                    }
                    if (BlocksParty)
                    {
                        BlockingMeshy.Add(BS.Actor.Get());
                    }
                }
            }

            for (auto It = HiddenOccluders.CreateIterator(); It; ++It)
            {
                if (!It->IsValid()) { It.RemoveCurrent(); continue; }
                if (!BlockingMeshy.Contains(*It))
                {
                    (*It)->SetActorHiddenInGame(false);
                    It.RemoveCurrent();
                }
            }
            for (const auto& B : BlockingMeshy)
            {
                if (B.IsValid() && !HiddenOccluders.Contains(B))
                {
                    B->SetActorHiddenInGame(true);
                    HiddenOccluders.Add(B);
                }
            }

            // Reveal each Hero Landmark's dark cross-hatched architectural footprint pad on the exact frame the
            // landmark is cut away, and keep every 3D civic door addon strictly synced with its landmark!
            for (const auto& Pair : HeroPads)
            {
                if (!Pair.Key.IsValid() || !Pair.Value.IsValid()) continue;
                const bool ShowPad = Pair.Key->IsHidden();
                if (Pair.Value->IsHidden() == ShowPad)
                {
                    Pair.Value->SetActorHiddenInGame(!ShowPad);
                }
            }
            for (const auto& Pair : HeroAddons)
            {
                if (!Pair.Key.IsValid() || !Pair.Value.IsValid()) continue;
                const bool HideAddon = Pair.Key->IsHidden();
                if (Pair.Value->IsHidden() != HideAddon)
                {
                    Pair.Value->SetActorHiddenInGame(HideAddon);
                }
            }

            // Keep every ship's gangplank AND onboard crew strictly synced with their owning ship's visibility
            // so a gangplank or sailor NEVER appears floating over water while its ship is hidden!
            for (const auto& GP : Gangplanks)
            {
                if (!GP.Actor.IsValid() || !Ships.IsValidIndex(GP.ShipIdx) || !Ships[GP.ShipIdx].Actor.IsValid()) continue;
                const bool ShipHidden = Ships[GP.ShipIdx].Actor->IsHidden();
                if (GP.Actor->IsHidden() != ShipHidden)
                {
                    GP.Actor->SetActorHiddenInGame(ShipHidden);
                }
            }
            for (auto& N : Townsfolk)
            {
                bool HideNPC = false;
                if (N.ShipDeckIdx >= 0)
                {
                    for (const auto& GP : Gangplanks)
                    {
                        if (GP.DeckIdx == N.ShipDeckIdx && Ships.IsValidIndex(GP.ShipIdx) && Ships[GP.ShipIdx].Actor.IsValid())
                        {
                            HideNPC = Ships[GP.ShipIdx].Actor->IsHidden();
                            break;
                        }
                    }
                }
                else
                {
                    HideNPC = (EffectiveCutX > -9000.0) && (N.Pos.X < EffectiveCutX);
                }
                if (N.HiddenByRowCut != HideNPC)
                {
                    N.HiddenByRowCut = HideNPC;
                    if (N.Body.IsValid()) N.Body->SetActorHiddenInGame(HideNPC);
                    if (N.Shadow.IsValid()) N.Shadow->SetActorHiddenInGame(HideNPC);
                }
            }
        }
        // Drive smooth Bayer sightline tree-canopy dissolve (M_B1840_TreeCut) continuously during live gameplay!
        CutawayAlpha = 1.0f;

        const FVector TargetCamLoc(Pos.X - Dist + CamLookLead.X, Pos.Y + CamLookLead.Y, Pos.Z + TargetHeight);
        if (Snap)
        {
            CamCurrentPos = TargetCamLoc;
            CamCurrentPitch = TargetPitch;
        }
        else
        {
            CamCurrentPos = FMath::VInterpTo(CamCurrentPos, TargetCamLoc, Dt, 5.2f);
            CamCurrentPitch = FMath::FInterpTo(CamCurrentPitch, TargetPitch, Dt, 3.6f);
        }

        ExplorerCam->SetActorLocationAndRotation(CamCurrentPos, FRotator(CamCurrentPitch, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
        if (auto* CC = ExplorerCam->GetCameraComponent())
        {
            CC->PostProcessSettings.DepthOfFieldFocalDistance = float(FVector::Distance(CamCurrentPos, Pos + FVector(0.0, 0.0, 100.0)));
        }
        if (UWorld* W = World.Get())
        {
            if (CamMPC.IsValid())
            {
                UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC.Get(), TEXT("PlayerPos"),
                    FLinearColor(float(Pos.X), float(Pos.Y), float(Pos.Z), CutawayAlpha));
                const float CutMode = (ChunkIdx == 2 || ChunkIdx == 4) ? 2.0f : 1.0f;
                const float StreetCutOn = (ActiveStreetCutX > -9000.0 && (StreetCutFade > 0.005f || PrevStreetCutX > -9000.0)) ? CutMode : 0.0f;
                UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC.Get(), TEXT("StreetCut"),
                    FLinearColor(float(ActiveStreetCutX), float(PrevStreetCutX), StreetCutFade, StreetCutOn));

                // Smoothly dissolve sails, masts & overhead rigging on any ship as soon as Adam boards its gangplank or deck!
                if (ChunkIdx != 1)
                {
                    UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC.Get(), TEXT("ShipCut"),
                        FLinearColor(0.f, 0.f, 99999.f, 0.f));
                }
                else
                {
                    double TmpShipZ = 0.0;
                    int32 BoardedIdx = -1;
                    const bool OnShip = (Pos.X < -80.0) && SampleBoardableShipZ(Pos.X, Pos.Y, TmpShipZ, &BoardedIdx);
                    if (OnShip && BoardedIdx >= 0) LastBoardedDeck = BoardedIdx;
                    ShipSailCutAlpha = Snap
                        ? (OnShip ? 1.0f : 0.0f)
                        : FMath::FInterpTo(ShipSailCutAlpha, OnShip ? 1.0f : 0.0f, Dt, 7.5f);
                    const auto& Decks = BoardableDecks();
                    if (ShipSailCutAlpha > 0.005f && Decks.IsValidIndex(LastBoardedDeck))
                    {
                        const auto& D = Decks[LastBoardedDeck];
                        const double LiveCutZ = D.DeckZ + D.SailCutOffset + ShipHeaveForDeck(LastBoardedDeck);
                        UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC.Get(), TEXT("ShipCut"),
                            FLinearColor(float(D.CenterX), float(D.CenterY), float(LiveCutZ), ShipSailCutAlpha));
                    }
                    else
                    {
                        UKismetMaterialLibrary::SetVectorParameterValue(W, CamMPC.Get(), TEXT("ShipCut"),
                            FLinearColor(0.f, 0.f, 99999.f, 0.f));
                    }
                }
            }
            if (APlayerController* PC = W->GetFirstPlayerController())
            {
                if (PC->GetViewTarget() != ExplorerCam.Get()) PC->SetViewTarget(ExplorerCam.Get());
            }
        }
        if (MiniMap.IsValid()) MiniMap->PlayerPos = Pos;
        if (LabelsLayer.IsValid())
        {
            LabelsLayer->PlayerPos = Pos;
            LabelsLayer->bEnabled = bShowBuildingLabels;
        }
    }

    bool OnGlobalKeyDown(const FKeyEvent& E)
    {
        const FKey K = E.GetKey();
        HeldKeys.Add(K);
        if (!E.IsRepeat())
        {
            if (K == EKeys::Escape || K == EKeys::Gamepad_Special_Right) { FPlatformMisc::RequestExit(false); return true; }
            if (K == EKeys::One)   { WarpTo(0); return true; }
            if (K == EKeys::Two)   { WarpTo(1); return true; }
            if (K == EKeys::Three) { WarpTo(2); return true; }
            if (K == EKeys::Four)  { WarpTo(3); return true; }
            if (K == EKeys::Five)  { WarpTo(4); return true; }
            if (K == EKeys::Six)   { WarpTo(5); return true; }
            if (K == EKeys::Seven) { WarpTo(6); return true; }
            if (K == EKeys::L || K == EKeys::Gamepad_Special_Left)
            {
                bShowBuildingLabels = !bShowBuildingLabels;
                if (LabelsLayer.IsValid()) LabelsLayer->bEnabled = bShowBuildingLabels;
                return true;
            }
            if (K == EKeys::T || K == EKeys::Gamepad_FaceButton_Top) { Sky.CyclePhase(Clock); return true; }
            if (K == EKeys::C) { Sky.CycleClouds(Clock); return true; }
            if (K == EKeys::V || K == EKeys::Gamepad_FaceButton_Left) { Sky.CycleWeather(Clock); return true; }
            if (K == EKeys::Y) { Sky.ToggleCycle(Clock); return true; }
            if (K == EKeys::Tab || K == EKeys::Gamepad_LeftThumbstick)
            {
                if (UWorld* W = World.Get())
                {
                    const FName NextMap = (ChunkIdx == 1) ? FName(TEXT("/Game/Study/Boston1840_Chunk2"))
                        : ((ChunkIdx == 2) ? FName(TEXT("/Game/Study/Boston1840_Chunk3"))
                        : ((ChunkIdx == 3) ? FName(TEXT("/Game/Study/Boston1840_Chunk4"))
                                           : FName(TEXT("/Game/Study/Boston1840_Chunk1"))));
                    UGameplayStatics::OpenLevel(W, NextMap);
                }
                return true;
            }
            if (K == EKeys::Gamepad_FaceButton_Right) { WarpTo((WarpIndex + 1) % WarpPoints().Num()); return true; }
        }
        return true;
    }

    bool OnGlobalKeyUp(const FKeyEvent& E) { HeldKeys.Remove(E.GetKey()); return true; }

    bool OnGlobalAnalog(const FAnalogInputEvent& E)
    {
        const FKey K = E.GetKey();
        if (!K.IsGamepadKey()) return false;
        const float V = E.GetAnalogValue();
        if (K == EKeys::Gamepad_LeftX) PadLeftStick.X = V;
        else if (K == EKeys::Gamepad_LeftY) PadLeftStick.Y = V;
        else if (K == EKeys::Gamepad_RightTriggerAxis) PadRightTrigger = V;
        return true;
    }

    FVector SampleTrailAtDist(double BackDist) const
    {
        if (PartyTrail.Num() == 0) return Pos;
        double Acc = 0.0;
        for (int32 i = 0; i < PartyTrail.Num() - 1; ++i)
        {
            const double Seg = FVector2D::Distance(FVector2D(PartyTrail[i].X, PartyTrail[i].Y),
                                                   FVector2D(PartyTrail[i + 1].X, PartyTrail[i + 1].Y));
            if (Acc + Seg >= BackDist && Seg > 0.001)
            {
                const double T = (BackDist - Acc) / Seg;
                return FMath::Lerp(PartyTrail[i], PartyTrail[i + 1], T);
            }
            Acc += Seg;
        }
        return PartyTrail.Last();
    }

    void Tick(const FGeometry& G, const double InTime, const float InDt) override
    {
        SCompoundWidget::Tick(G, InTime, InDt);
        UWorld* W = World.Get();
        if (!W) return;
        const float Dt = FMath::Clamp(InDt, 0.002f, 0.05f);
        Clock += Dt;

        if (FSlateApplication::IsInitialized() && !FSlateApplication::Get().IsActive())
        {
            HeldKeys.Reset();
            PadLeftStick = FVector2D::ZeroVector;
        }

        // 1. Update continuously bobbing moored tall ships (calm swell or storm heave!)
        TickShips();

        // 2. Player movement (Adam leading the party!)
        float FwdIn = 0.f, RightIn = 0.f;
        if (HeldKeys.Contains(EKeys::W) || HeldKeys.Contains(EKeys::Up) || HeldKeys.Contains(EKeys::Gamepad_DPad_Up))       FwdIn += 1.f;
        if (HeldKeys.Contains(EKeys::S) || HeldKeys.Contains(EKeys::Down) || HeldKeys.Contains(EKeys::Gamepad_DPad_Down))   FwdIn -= 1.f;
        if (HeldKeys.Contains(EKeys::D) || HeldKeys.Contains(EKeys::Right) || HeldKeys.Contains(EKeys::Gamepad_DPad_Right)) RightIn += 1.f;
        if (HeldKeys.Contains(EKeys::A) || HeldKeys.Contains(EKeys::Left) || HeldKeys.Contains(EKeys::Gamepad_DPad_Left))   RightIn -= 1.f;

        constexpr float Dead = 0.18f;
        if (PadLeftStick.Size() > Dead)
        {
            const FVector2D Norm = PadLeftStick.GetSafeNormal() * FMath::Clamp((PadLeftStick.Size() - Dead) / (1.f - Dead), 0.f, 1.f);
            RightIn += Norm.X;
            FwdIn += Norm.Y;
        }

        const bool Sprint = HeldKeys.Contains(EKeys::LeftShift) || HeldKeys.Contains(EKeys::RightShift)
            || HeldKeys.Contains(EKeys::Gamepad_LeftShoulder) || HeldKeys.Contains(EKeys::Gamepad_RightTrigger)
            || PadRightTrigger > 0.25f;

        const float Speed = Sprint ? 680.f : 285.f;
        bool Moving = false;
        FVector MoveDir = FVector::ZeroVector;
        double DistMoved = 0.0;
        if (FMath::Abs(FwdIn) > 0.01f || FMath::Abs(RightIn) > 0.01f)
        {
            MoveDir = FVector(FwdIn, RightIn, 0.0).GetSafeNormal();
            Moving = true;
            const FVector PrevPos = Pos;
            const FVector StepVec = MoveDir * Speed * Dt;
            auto ClampBounds = [this](FVector P)
            {
                if (ChunkIdx == 2)
                {
                    P.X = FMath::Clamp(P.X, -250.0, 18600.0);
                    P.Y = FMath::Clamp(P.Y, -6600.0, 6000.0);
                }
                else if (ChunkIdx == 3)
                {
                    P.X = FMath::Clamp(P.X, -600.0, 17200.0);
                    P.Y = FMath::Clamp(P.Y, -5100.0, 5100.0);
                }
                else if (ChunkIdx == 4)
                {
                    P.X = FMath::Clamp(P.X, -600.0, 18450.0);
                    P.Y = FMath::Clamp(P.Y, -5100.0, 5100.0);
                }
                else
                {
                    P.X = FMath::Clamp(P.X, -3850.0, 17400.0);
                    P.Y = FMath::Clamp(P.Y, -7800.0, 6200.0);
                }
                return P;
            };
            const FVector TryFull = ClampBounds(Pos + StepVec);
            const FVector TryX = ClampBounds(Pos + FVector(StepVec.X, 0.0, 0.0));
            const FVector TryY = ClampBounds(Pos + FVector(0.0, StepVec.Y, 0.0));
            if (CanStandAt(Pos, TryFull)) Pos = TryFull;
            else if (FMath::Abs(StepVec.X) > 0.01 && CanStandAt(Pos, TryX)) Pos = TryX;
            else if (FMath::Abs(StepVec.Y) > 0.01 && CanStandAt(Pos, TryY)) Pos = TryY;
            DistMoved = FVector2D::Distance(FVector2D(PrevPos.X, PrevPos.Y), FVector2D(Pos.X, Pos.Y));
            UpdateLocationName();
        }
        SnapToGround(Pos);

        // Record trail breadcrumbs whenever Adam advances >= 12 cm
        if (PartyTrail.Num() == 0 || FVector2D::Distance(FVector2D(Pos.X, Pos.Y), FVector2D(PartyTrail[0].X, PartyTrail[0].Y)) >= 12.0)
        {
            PartyTrail.Insert(Pos, 0);
            if (PartyTrail.Num() > 48) PartyTrail.SetNum(48);
        }

        // 3. Update Adam + Sandra + Joey caterpillar party train!
        if (Party.Num() >= 1)
        {
            Party[0].Pos = Pos;
            UpdateSpriteActor(Party[0], Moving && DistMoved > 0.05, Sprint, MoveDir, DistMoved, 0.0);
        }
        static const double FollowOffsets[2] = { 108.0, 206.0 };
        for (int32 i = 1; i < Party.Num(); ++i)
        {
            auto& Kid = Party[i];
            const FVector Target = SampleTrailAtDist(FollowOffsets[i - 1]);
            const FVector Delta = Target - Kid.Pos;
            const double Gap = FVector2D(Delta.X, Delta.Y).Size();
            bool KidMoving = false;
            bool KidRun = Sprint || (Gap > 80.0);
            FVector KidDir = FVector::ZeroVector;
            double KidMoved = 0.0;
            if (Gap > 14.0)
            {
                KidMoving = true;
                KidDir = FVector(Delta.X, Delta.Y, 0.0).GetSafeNormal();
                const double KidSpd = FMath::Min(Gap / FMath::Max(double(Dt), 0.008), KidRun ? 660.0 : 280.0);
                const FVector OldK = Kid.Pos;
                Kid.Pos.X += KidDir.X * KidSpd * Dt;
                Kid.Pos.Y += KidDir.Y * KidSpd * Dt;
                KidMoved = FVector2D::Distance(FVector2D(OldK.X, OldK.Y), FVector2D(Kid.Pos.X, Kid.Pos.Y));
            }
            SnapToGround(Kid.Pos);
            UpdateSpriteActor(Kid, KidMoving, KidRun, KidDir, KidMoved, i * 1.17);
        }

        // 4. Update all animated 1840s Boston townsfolk, dockhands & onboard ship crew!
        for (int32 i = 0; i < Townsfolk.Num(); ++i)
        {
            auto& N = Townsfolk[i];
            if (N.PatrolSpeed <= 1.0)
            {
                if (N.ShipDeckIdx >= 0) SnapToGround(N.Pos);
                UpdateSpriteActor(N, false, false, FVector::ZeroVector, 0.0, i * 0.73);
                continue;
            }
            if (N.PauseTimer > 0.0)
            {
                N.PauseTimer -= Dt;
                if (N.ShipDeckIdx >= 0) SnapToGround(N.Pos);
                UpdateSpriteActor(N, false, false, FVector::ZeroVector, 0.0, i * 0.73);
                continue;
            }
            const FVector Goal = N.ToB ? N.PatrolB : N.PatrolA;
            const FVector Delta = Goal - N.Pos;
            const double Rem = FVector2D(Delta.X, Delta.Y).Size();
            if (Rem < 24.0)
            {
                N.ToB = !N.ToB;
                N.PauseTimer = 1.2 + (i % 4) * 0.6;
                if (N.ShipDeckIdx >= 0) SnapToGround(N.Pos);
                UpdateSpriteActor(N, false, false, FVector::ZeroVector, 0.0, i * 0.73);
            }
            else
            {
                const FVector Dir = FVector(Delta.X, Delta.Y, 0.0).GetSafeNormal();
                const double Step = FMath::Min(Rem, N.PatrolSpeed * Dt);
                N.Pos.X += Dir.X * Step;
                N.Pos.Y += Dir.Y * Step;
                if (N.ShipDeckIdx >= 0 || ChunkIdx != 1) SnapToGround(N.Pos);
                else N.Pos.Z = AnalyticalGroundZ(N.Pos.X, N.Pos.Y);
                UpdateSpriteActor(N, true, false, Dir, Step, i * 0.73);
            }
        }

        // 5. Camera + Weather + Skylight + 3D Sun & Moon!
        SyncCamera(Dt, false, MoveDir);
        Sky.CameraYawRad = 0.f;
        Sky.Tick(W, Clock, Dt, Pos.Y, false);
        Sky.SetWeatherOrigin(FVector(Pos.X, Pos.Y, Pos.Z));
    }
};

inline bool FChunkExplorerInput::HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) { if (auto O = Owner.Pin()) return O->OnGlobalKeyDown(E); return false; }
inline bool FChunkExplorerInput::HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& E) { if (auto O = Owner.Pin()) return O->OnGlobalKeyUp(E); return false; }
inline bool FChunkExplorerInput::HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& E) { if (auto O = Owner.Pin()) return O->OnGlobalAnalog(E); return false; }
inline bool FChunkExplorerInput::HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent&) { return false; }
inline bool FChunkExplorerInput::HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent&) { return false; }
inline bool FChunkExplorerInput::HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent&) { return false; }
inline bool FChunkExplorerInput::HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent&, const FPointerEvent*) { return false; }
}
