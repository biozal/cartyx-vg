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
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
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

// True 1840s Boston Chunk #1 Minimap (Long Wharf + T Wharf + City/Central/India Wharves,
// Quincy Market / Faneuil Hall, State St. -> Old State House -> Washington St. -> School St. -> King's Chapel!)
class SChunkMiniMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SChunkMiniMap) {}
    SLATE_END_ARGS()

    FVector PlayerPos = FVector::ZeroVector;

    void Construct(const FArguments&) {}
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(210.f, 210.f); }

    int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&,
                  FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const FVector2D Sz = G.GetLocalSize();
        const FVector2D Center = Sz * 0.5f;
        const float Radius = FMath::Min(Sz.X, Sz.Y) * 0.46f;
        const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");

        constexpr float Scale = 0.0115f; // pixels per cm
        auto ToMap = [&](double WX, double WY) -> FVector2D
        {
            return Center + FVector2D(float(WY - PlayerPos.Y) * Scale, -float(WX - PlayerPos.X) * Scale);
        };
        auto InDisc = [&](FVector2D P) -> bool
        {
            return FVector2D::DistSquared(P, Center) <= (Radius - 6.f) * (Radius - 6.f);
        };
        auto ClampDisc = [&](FVector2D P) -> FVector2D
        {
            FVector2D V = P - Center;
            const float L = V.Size();
            if (L > Radius - 6.f && L > 0.001f) V *= (Radius - 6.f) / L;
            return Center + V;
        };

        TArray<FVector2D> Ring;
        constexpr int Segs = 36;
        Ring.Reserve(Segs + 1);
        for (int i = 0; i <= Segs; ++i)
        {
            const float A = float(i) * (2.f * PI / Segs);
            Ring.Add(Center + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Radius);
        }
        FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2D(Radius * 1.92f, Radius * 1.92f),
            FSlateLayoutTransform(Center - FVector2D(Radius * 0.96f, Radius * 0.96f))),
            White, ESlateDrawEffect::None, FLinearColor(0.04f, 0.07f, 0.13f, 0.82f));

        struct FSeg { double X0, Y0, X1, Y1; bool Wharf; };
        static const FSeg SegsList[] = {
            // True 1840s Wharves (Long Wharf + T Wharf Neck + T Wharf + City + Central + India)
            {-3800,     0,    0,     0, true},  // Long Wharf
            {-1950,     0,-1950,  1850, true},  // T Wharf Neck
            {-3100,  1850,-1400,  1850, true},  // T Wharf
            {-2150,  3550,    0,  3550, true},  // City Wharf
            {-3500, -2350,    0, -2350, true},  // Central Wharf
            {-2900, -4700,    0, -4700, true},  // India Wharf
            // True 1840s Boston Streets
            {    0,     0, 7350,     0, false}, // State St. -> Old State House
            {  480, -5200,  480,  4800, false}, // Commercial / India St.
            { 2450, -5200, 2450,  4800, false}, // Merchants Row / Broad St.
            { 4350, -5200, 4350,  4800, false}, // Kilby / Exchange St.
            { 6150, -5200, 6150,  3600, false}, // Congress / Devonshire St. / Dock Sq.
            { 7350, -5200, 7350,  4200, false}, // Washington St.
            {10250, -5400,10250,  2400, false}, // Tremont St.
            {  480,  2000, 4700,  2000, false}, // South Market St.
            {  480,  3800, 4700,  3800, false}, // North Market St.
            {  480, -2350, 7350, -2350, false}, // Milk St.
            { 2450, -1250, 7350, -1250, false}, // Water St.
            { 7350,  1150,10250,  1150, false}, // Court St.
            { 7350, -3650,10450, -3650, false}, // School St. -> King's Chapel
        };
        for (const auto& S : SegsList)
        {
            const FVector2D A = ToMap(S.X0, S.Y0);
            const FVector2D B = ToMap(S.X1, S.Y1);
            TArray<FVector2D> Pts;
            for (int k = 0; k <= 8; ++k)
            {
                const FVector2D P = FMath::Lerp(A, B, float(k) / 8.f);
                if (InDisc(P)) Pts.Add(P);
                else if (Pts.Num() >= 2)
                {
                    FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None,
                        S.Wharf ? FLinearColor(0.68f, 0.54f, 0.36f, 0.92f) : FLinearColor(0.76f, 0.78f, 0.84f, 0.90f),
                        true, S.Wharf ? 5.5f : 4.0f);
                    Pts.Reset();
                }
                else Pts.Reset();
            }
            if (Pts.Num() >= 2)
            {
                FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None,
                    S.Wharf ? FLinearColor(0.68f, 0.54f, 0.36f, 0.92f) : FLinearColor(0.76f, 0.78f, 0.84f, 0.90f),
                    true, S.Wharf ? 5.5f : 4.0f);
            }
        }

        struct FPin { double X, Y; FLinearColor Col; float Sz; };
        static const FPin Pins[] = {
            {10650, -3650, FLinearColor(0.25f, 0.96f, 0.78f, 1.f), 10.f }, // King's Chapel
            { 1680, -1250, FLinearColor(0.95f, 0.82f, 0.42f, 1.f),  7.f }, // Custom House
            { 7750,     0, FLinearColor(0.95f, 0.82f, 0.42f, 1.f),  7.f }, // Old State House
            { 2580,  2900, FLinearColor(0.95f, 0.82f, 0.42f, 1.f),  7.f }, // Quincy Market
            { 4680,  2900, FLinearColor(0.95f, 0.82f, 0.42f, 1.f),  7.f }, // Faneuil Hall
        };
        for (const auto& Pin : Pins)
        {
            const FVector2D P = ClampDisc(ToMap(Pin.X, Pin.Y));
            FSlateDrawElement::MakeBox(Out, Layer + 3,
                G.ToPaintGeometry(FVector2D(Pin.Sz, Pin.Sz), FSlateLayoutTransform(P - FVector2D(Pin.Sz * 0.5f))),
                White, ESlateDrawEffect::None, Pin.Col);
        }

        FSlateDrawElement::MakeBox(Out, Layer + 4,
            G.ToPaintGeometry(FVector2D(9.f, 9.f), FSlateLayoutTransform(Center - FVector2D(4.5f, 4.5f))),
            White, ESlateDrawEffect::None, FLinearColor(1.0f, 0.92f, 0.35f, 1.f));
        FSlateDrawElement::MakeLines(Out, Layer + 5, G.ToPaintGeometry(), Ring,
            ESlateDrawEffect::None, FLinearColor(0.84f, 0.78f, 0.62f, 0.92f), true, 2.5f);

        return Layer + 6;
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
        float Height = 204.f;
        float Width = 204.f;
        FVector Pos = FVector::ZeroVector;
        double WalkPhase = 0.0;
        int32 Facing = 0;
        int32 LastFrame = -1;
        bool Flipped = false;
        // Patrol route for townsfolk & onboard ship crew NPCs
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

    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<ACameraActor> ExplorerCam;
    TWeakObjectPtr<UMaterialParameterCollection> CamMPC;
    TSet<TWeakObjectPtr<AActor>> HiddenOccluders;
    TArray<FSpriteActor> Party;    // [0] Adam, [1] Sandra, [2] Joey
    TArray<FSpriteActor> Townsfolk; // 24 townsfolk + 8 onboard ship crew!
    TArray<FPicture> TailoredNPCs; // 12 distinct 4-direction 8-frame 1840s Boston citizen sheets (South/Side/North!)
    TArray<FVector> PartyTrail;    // Breadcrumb trail so Sandra & Joey follow Adam smoothly around corners!
    TArray<FBobbingShip> Ships;    // Moored tall ships bobbing continuously in calm & storm waves!
    TArray<FHingedGangplank> Gangplanks; // Hinged gangplanks pivoting at wharf edge & riding smoothly with each ship!
    TSharedPtr<SChunkMiniMap> MiniMap;
    TSharedPtr<FChunkExplorerInput> InputProcessor;
    FSkyState Sky;

    FVector Pos = FVector(-2550.0, 0.0, 8.0);
    FVector CamCurrentPos = FVector(-5500.0, 0.0, 1020.0);
    FVector CamLookLead = FVector::ZeroVector;
    float CamCurrentPitch = -15.5f;
    float CutawayAlpha = 0.0f;
    float ShipSailCutAlpha = 0.0f;
    int32 LastBoardedDeck = -1;
    float HeroHeight = 216.0f;
    FVector2D PadLeftStick = FVector2D::ZeroVector;
    float PadRightTrigger = 0.f;
    int32 WarpIndex = 0;
    TSet<FKey> HeldKeys;
    double Clock = 0.0;
    FString LocationLabel = TEXT("Long Wharf — Arrival Berth");

    static const TArray<FWarpPoint>& WarpPoints()
    {
        static const TArray<FWarpPoint> Pts = {
            { TEXT("1. Long Wharf & Arrival Packet Ship"),   FVector(-2550.0,     0.0,   8.0) },
            { TEXT("2. T Wharf & Harbor Slips"),             FVector(-2100.0,  1850.0,   8.0) },
            { TEXT("3. Custom House & Commercial St."),      FVector(  580.0, -1250.0,   8.0) },
            { TEXT("4. Quincy Market & Faneuil Hall"),       FVector( 2450.0,  2120.0,  68.0) },
            { TEXT("5. State Street -> Old State House"),    FVector( 6350.0,     0.0, 238.0) },
            { TEXT("6. School Street & Old Corner Shop"),    FVector( 8550.0, -3650.0, 335.0) },
            { TEXT("7. King's Chapel & Burying Ground"),     FVector(10300.0, -3650.0, 412.0) },
        };
        return Pts;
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

        ChildSlot
        [
            SNew(SOverlay)
            + SOverlay::Slot()
            .HAlign(HAlign_Left)
            .VAlign(VAlign_Top)
            .Padding(FMargin(18.f, 16.f))
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(0.03f, 0.06f, 0.12f, 0.80f))
                .Padding(FMargin(14.f, 10.f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(STextBlock)
                        .Font(TitleFont)
                        .ColorAndOpacity(FLinearColor(0.96f, 0.90f, 0.72f, 1.f))
                        .Text(FText::FromString(TEXT("CARTYX  |  1840s Boston — Chunk #1 (Real Map · Party & Weather)")))
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
                    [
                        SNew(STextBlock)
                        .Font(SubFont)
                        .ColorAndOpacity(FLinearColor(0.84f, 0.91f, 1.0f, 1.f))
                        .Text_Lambda([this]()
                        {
                            return FText::FromString(FString::Printf(
                                TEXT("%s   |   %s   |   (%.0fm, %.0fm)"),
                                *LocationLabel, *Sky.Summary(), Pos.X * 0.01, Pos.Y * 0.01));
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 5.f, 0.f, 0.f))
                    [
                        SNew(STextBlock)
                        .Font(HintFont)
                        .ColorAndOpacity(FLinearColor(0.72f, 0.84f, 0.96f, 0.95f))
                        .Text(FText::FromString(TEXT("L-Stick / WASD / Arrows: Walk   ·   R2 / L1 / Shift: Run   ·   1-7 / B: Landmarks   ·   T / Y: Time/Cycle   ·   V / X: Weather (Rain/Storm/Snow)   ·   C: Clouds   ·   Esc: Quit")))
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

        if (S.HasFull4Dir)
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

        if (S.Flipped != Flip)
        {
            S.Mat->SetScalarParameterValue(TEXT("Width"), Flip ? -S.Width : S.Width);
            S.Flipped = Flip;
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

        // 24 Bustling 1840s Boston Residents, Sailors, Dockhands & Parishioners across real Chunk #1 streets!
        struct FNPCSpec { int32 CastIdx; float Scale; double AX, AY, BX, BY, Speed; };
        static const FNPCSpec Specs[] = {
            // Clear unobstructed wharves: sailors & dockworkers walking along Long Wharf, T Wharf, Central & India Wharf
            {  4, 1.01f, -3300,   140,  -450,   140, 145.0 },
            {  5, 0.98f,  -850,  -150, -3100,  -150, 138.0 },
            {  6, 1.02f, -1950,   420, -1950,  1750, 132.0 }, // T Wharf Neck
            {  7, 0.97f, -2900,  1850, -1600,  1850, 125.0 }, // T Wharf
            {  8, 1.00f, -2900, -2350,  -350, -2350, 140.0 }, // Central Wharf
            {  9, 0.99f, -2400, -4700,  -350, -4700, 136.0 }, // India Wharf
            { 10, 1.01f, -1800,  3550,  -350,  3550, 130.0 }, // City Wharf
            // Commercial St. & Custom House
            { 11, 0.96f,   520, -2100,   520,  1500, 148.0 },
            { 12, 1.03f,   640,  -950,   640, -1550,   0.0 }, // Custom House watch
            { 13, 0.98f,   540,  2200,   540,  4200, 135.0 },
            // Quincy Market & Faneuil Hall busy market promenade
            { 14, 0.97f,  1400,  2040,  3800,  2040, 142.0 }, // South Market St.
            { 15, 1.00f,  3600,  2060,  1500,  2060, 128.0 },
            { 16, 0.95f,  1500,  3760,  3800,  3760, 138.0 }, // North Market St.
            { 17, 1.02f,  5550,  2350,  5550,  3450, 124.0 }, // Dock Square
            // State Street uphill banking & merchant traffic
            { 18, 1.00f,  1200,  -220,  6800,  -220, 152.0 },
            { 19, 0.96f,  6600,   240,  1400,   240, 144.0 },
            { 20, 1.01f,  2450, -2100,  2450,  1650, 138.0 }, // Merchants Row / Broad St.
            { 21, 0.98f,  4350, -2200,  4350,  1600, 134.0 }, // Kilby / Exchange St.
            // Washington St., Old State House & Court St.
            { 22, 1.02f,  7320, -4400,  7320,  2600, 150.0 },
            { 23, 0.97f,  7480,  1900,  7480, -3400, 142.0 },
            { 24, 0.99f,  7650,  1150, 10050,  1150, 136.0 }, // Court St.
            // School Street & King's Chapel parishioners
            { 25, 0.96f,  7550, -3540, 10150, -3540, 138.0 }, // School St.
            { 26, 1.00f, 10250, -4900, 10250, -1800, 132.0 }, // Tremont St.
            { 27, 0.98f, 10380, -3420, 10380, -3880,   0.0 }, // Parishioner by King's Chapel
        };
        // Onboard Crew NPCs: 1-2 animated sailors/officers patrolling the spacious deck of EVERY boardable ship!
        struct FShipCrewSpec { int32 DeckIdx; int32 CastIdx; double OffAX, OffAY, OffBX, OffBY, Speed; };
        static const FShipCrewSpec ShipCrew[] = {
            { 0, 16, -620,   40,  580,   40, 118.0 }, // Long Wharf Arrival Packet deckhand
            { 0, 17,  380, -120,  380, -120,   0.0 }, // Long Wharf Arrival Packet watch officer
            { 1, 18, -560,  -40,  540,  -40, 112.0 }, // T Wharf Galleon sailor
            { 2, 19, -360,    0,  360,    0, 106.0 }, // City Wharf Fishing Boat fisherman
            { 3, 16, -680,   60,  640,   60, 120.0 }, // Central Wharf Lionhead Galleon sailor
            { 3, 20,  460, -110,  460, -110,   0.0 }, // Central Wharf Lionhead Galleon bosun
            { 4, 17, -680,   50,  640,   50, 118.0 }, // India Wharf Midnight Galleon sailor
            { 4, 18,  480, -100,  480, -100,   0.0 }, // India Wharf Midnight Galleon captain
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
            // Any NPC walking North/South (X-axis toward/away from camera) MUST use a true 4-direction 8-frame sheet!
            // Pure East/West (Y-axis profile) strollers & stationary residents keep the handcrafted colonial cast sheets.
            const bool WalksNorthSouth = (Sp.Speed > 1.0) && (FMath::Abs(Sp.BX - Sp.AX) > FMath::Abs(Sp.BY - Sp.AY));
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
                NPC.PatrolA = A;
                NPC.PatrolB = B;
                NPC.PatrolSpeed = Sp.Speed;
                NPC.ToB = (i % 2 == 0);
                NPC.Pos = FMath::Lerp(A, B, float((i * 37) % 100) / 100.f);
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
            // Every onboard ship crew walks bow-to-stern (X-axis North/South on screen) -> use true 4-direction sailor sheets!
            bool Ready = false;
            if (TailoredNPCs.Num() > 0)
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
                Sailor.PatrolA = A;
                Sailor.PatrolB = B;
                Sailor.PatrolSpeed = C.Speed;
                Sailor.ToB = (i % 2 == 0);
                Sailor.ShipDeckIdx = C.DeckIdx;
                Sailor.Pos = FMath::Lerp(A, B, 0.35f);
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
            Party[0].Pos = Pos;
            Party[1].Pos = Pos + FVector(-110.0, -28.0, 0.0);
            Party[1].Pos.Z = AnalyticalGroundZ(Party[1].Pos.X, Party[1].Pos.Y);
            Party[2].Pos = Pos + FVector(-215.0,  26.0, 0.0);
            Party[2].Pos.Z = AnalyticalGroundZ(Party[2].Pos.X, Party[2].Pos.Y);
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
        ResetPartyTrail();
        CamLookLead = FVector::ZeroVector;
        SyncCamera(1.0f, true);
        for (int32 i = 0; i < Party.Num(); ++i)
        {
            UpdateSpriteActor(Party[i], false, false, FVector::ZeroVector, 0.0, i * 0.9);
        }
    }

    static double AnalyticalGroundZ(double X, double)
    {
        if (X <= 1000.0) return 4.0;
        if (X <= 10600.0) return 420.0 * ((X - 1000.0) / (10600.0 - 1000.0)) + 4.0;
        const double T = FMath::Min(1.0, (X - 10600.0) / 3400.0);
        return 420.0 + 560.0 * (T * T) + 4.0;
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

    bool CanStandAt(const FVector& FromPos, const FVector& TryPos) const
    {
        UWorld* W = World.Get();
        if (!W) return true;

        // Harbor zone (X < -80): use clean analytical wharves + wide gangplanks + spacious open ship decks!
        // Never snag on Meshy gunwale railings, rope coils, or crates when boarding/unboarding or walking aboard ships!
        if (TryPos.X < -80.0)
        {
            double ShipZ = 0.0;
            if (SampleBoardableShipZ(TryPos.X, TryPos.Y, ShipZ)) return true;
            return OnWharfFootprint(TryPos.X, TryPos.Y);
        }

        const double TryGround = AnalyticalGroundZ(TryPos.X, TryPos.Y);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(ChunkWalk), true);
        AddIgnoredSprites(Params);

        // Full-body 3D capsule sweep (radius 28 cm, Z + 30..130 cm) catches cart wheels, wagon shafts,
        // barrels, market stalls, lampposts, tree trunks, and building walls cleanly without floor snagging!
        const FVector Delta = TryPos - FromPos;
        const FVector Dir2D = FVector(Delta.X, Delta.Y, 0.0).GetSafeNormal();
        const FVector StartCap(FromPos.X, FromPos.Y, AnalyticalGroundZ(FromPos.X, FromPos.Y) + 80.0);
        const FVector EndCap(TryPos.X + Dir2D.X * 10.0, TryPos.Y + Dir2D.Y * 10.0, TryGround + 80.0);
        FHitResult CapHit;
        if (W->SweepSingleByChannel(CapHit, StartCap, EndCap, FQuat::Identity, ECC_Visibility,
                                    FCollisionShape::MakeCapsule(28.f, 50.f), Params))
        {
            if (CapHit.bStartPenetrating)
            {
                const FVector EscapeN(CapHit.Normal.X, CapHit.Normal.Y, 0.0);
                if (FVector::DotProduct(Dir2D, EscapeN) <= 0.15) return false;
            }
            else if (CapHit.ImpactNormal.Z < 0.55f)
            {
                return false;
            }
        }
        return true;
    }

    void SnapToGround(FVector& P) const
    {
        double ShipZ = 0.0;
        if (P.X < -80.0 && SampleBoardableShipZ(P.X, P.Y, ShipZ))
        {
            P.Z = ShipZ;
            return;
        }
        P.Z = AnalyticalGroundZ(P.X, P.Y);
    }

    void UpdateLocationName()
    {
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
        else if (Pos.X < 1200.0)
        {
            if (Pos.Y < -600.0) LocationLabel = (FMath::Abs(Pos.Y + 1250.0) < 650.0) ? TEXT("Custom House · India St.") : TEXT("India Street");
            else LocationLabel = TEXT("Commercial Street");
        }
        else if (Pos.Y > 1550.0 && Pos.Y < 4200.0 && Pos.X < 6200.0)
        {
            if (Pos.X > 5100.0) LocationLabel = TEXT("Dock Square");
            else if (Pos.X > 3900.0) LocationLabel = TEXT("Faneuil Hall");
            else if (Pos.Y < 2500.0) LocationLabel = TEXT("South Market St. · Quincy Market");
            else LocationLabel = TEXT("North Market St. · Quincy Market");
        }
        else if (FMath::Abs(Pos.Y) < 620.0 && Pos.X < 7100.0)
        {
            LocationLabel = TEXT("State Street");
        }
        else if (Pos.X < 3600.0)
        {
            LocationLabel = (Pos.Y >= 0.0) ? TEXT("Merchants Row") : TEXT("Broad Street");
        }
        else if (Pos.X < 5400.0)
        {
            LocationLabel = (Pos.Y >= 0.0) ? TEXT("Exchange Street") : TEXT("Kilby Street / Milk St.");
        }
        else if (Pos.X < 6900.0)
        {
            LocationLabel = (Pos.Y >= 0.0) ? TEXT("Devonshire Street") : TEXT("Congress Street");
        }
        else if (Pos.X < 8100.0)
        {
            if (FMath::Abs(Pos.Y) < 850.0) LocationLabel = TEXT("Old State House · Washington St.");
            else if (FMath::Abs(Pos.Y + 3650.0) < 750.0) LocationLabel = TEXT("Washington St. & School St.");
            else LocationLabel = TEXT("Washington Street");
        }
        else if (Pos.X < 9900.0)
        {
            if (Pos.Y > 400.0) LocationLabel = TEXT("Court Street · Court House");
            else LocationLabel = TEXT("School Street");
        }
        else
        {
            if (FMath::Abs(Pos.Y + 3650.0) < 900.0) LocationLabel = TEXT("King's Chapel · Tremont St.");
            else if (Pos.Y > -2900.0 && Pos.Y < -1400.0) LocationLabel = TEXT("King's Chapel Burying Ground");
            else LocationLabel = TEXT("Tremont Street");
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

        // Occlusion-gated cutaway + foreground Tree/Landmark/Ship auto-hide:
        // IMPORTANT: NEVER pop moored ships out while Adam is walking on the harbor docks (Pos.X < 60)!
        // Only hide a ship if Adam is inland behind the seawall and a ship mast directly blocks Adam's center!
        bool Occluded = false;
        TSet<TWeakObjectPtr<AActor>> BlockingMeshy;
        if (UWorld* W = World.Get())
        {
            FCollisionQueryParams Params(SCENE_QUERY_STAT(ChunkCamClear), true);
            AddIgnoredSprites(Params);
            const FVector EyeCam(Pos.X - Dist + CamLookLead.X, Pos.Y + CamLookLead.Y, Pos.Z + TargetHeight);
            const FVector AdamCenter(Pos.X, Pos.Y, Pos.Z + 125.0);

            // Bulletproof bounding-box corridor check for moored ships whenever Adam is on the waterfront brick road
            // or seawall edge (Pos.X >= -75 cm): checks EVERY party member (Adam, Sandra & Joey) against BOTH target
            // and live camera positions so ships NEVER block the party along the bottom of the brick road, while
            // NEVER popping ships out when exploring out on the harbor piers (Pos.X < -75 cm)!
            if (Pos.X >= -75.0)
            {
                const FVector CamPts[2] = { EyeCam, Snap ? EyeCam : CamCurrentPos };
                for (const auto& BS : Ships)
                {
                    if (!BS.Actor.IsValid()) continue;
                    FBox ShipBox = BS.Actor->GetComponentsBoundingBox(true);
                    if (!ShipBox.IsValid) continue;
                    ShipBox = ShipBox.ExpandBy(FVector(120.0, 280.0, 180.0));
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
                        Occluded = true;
                    }
                }
            }

            const FVector Probes[3] = {
                FVector(Pos.X, Pos.Y, Pos.Z + 60.0),
                FVector(Pos.X, Pos.Y, Pos.Z + 125.0),
                FVector(Pos.X, Pos.Y, Pos.Z + 185.0),
            };
            for (const FVector& P : Probes)
            {
                TArray<FHitResult> Hits;
                if (W->LineTraceMultiByChannel(Hits, P, EyeCam, ECC_Visibility, Params))
                {
                    for (const FHitResult& Hit : Hits)
                    {
                        if (Hit.ImpactPoint.X >= Pos.X - 110.0) continue;
                        AActor* A = Hit.GetActor();
                        const bool IsShip = A && A->Tags.Contains(FName(TEXT("Boston1840Ship")));
                        // Never trigger occlusion or pop ships out while exploring out on the harbor piers!
                        if (IsShip && Pos.X < -75.0) continue;
                        Occluded = true;
                        if (A && (IsShip
                            || A->Tags.Contains(FName(TEXT("Boston1840Hero")))
                            || A->Tags.Contains(FName(TEXT("Boston1840Tree")))))
                        {
                            BlockingMeshy.Add(A);
                        }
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
            if (Occluded && BlockingMeshy.Num() == 0)
            {
                TargetHeight += 280.0;
                const double Horiz = FMath::Max(500.0, Pos.X - EyeCam.X);
                const double Vert = (Pos.Z + TargetHeight) - (Pos.Z + 100.0);
                TargetPitch = -FMath::RadiansToDegrees(FMath::Atan2(Vert, Horiz));
            }
        }
        CutawayAlpha = Snap ? (Occluded ? 1.0f : 0.0f) : FMath::FInterpTo(CutawayAlpha, Occluded ? 1.0f : 0.0f, Dt, 8.5f);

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

                // Smoothly dissolve sails, masts & overhead rigging on any ship as soon as Adam boards its gangplank or deck!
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
            if (APlayerController* PC = W->GetFirstPlayerController())
            {
                if (PC->GetViewTarget() != ExplorerCam.Get()) PC->SetViewTarget(ExplorerCam.Get());
            }
        }
        if (MiniMap.IsValid()) MiniMap->PlayerPos = Pos;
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
            if (K == EKeys::T || K == EKeys::Gamepad_FaceButton_Top) { Sky.CyclePhase(Clock); return true; }
            if (K == EKeys::C) { Sky.CycleClouds(Clock); return true; }
            if (K == EKeys::V || K == EKeys::Gamepad_FaceButton_Left) { Sky.CycleWeather(Clock); return true; }
            if (K == EKeys::Y) { Sky.ToggleCycle(Clock); return true; }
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
            auto ClampBounds = [](FVector P)
            {
                P.X = FMath::Clamp(P.X, -3850.0, 11400.0);
                P.Y = FMath::Clamp(P.Y, -6200.0, 5200.0);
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
                if (N.ShipDeckIdx >= 0) SnapToGround(N.Pos);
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
