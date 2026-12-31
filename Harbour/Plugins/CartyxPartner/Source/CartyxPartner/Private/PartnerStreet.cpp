#include "PartnerStreet.h"
#include "PartnerMotion.inl"
#include "GameSaves.h"
#include "Misc/Crc.h"
#include "EngineUtils.h"
#include "Engine/TargetPoint.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"

namespace Crew
{
// Exact moored Meshy galleon geometry shared with Tools/berth.py:
//   BERTH_X = 866.0, BERTH_Y = -1121.0, HEADING = -0.227 rad, BERTH_SCALE = 11.8, WL = -68.5
//   Yaw = -103.006 deg -> cos = -0.2250504, sin = -0.9743471
static void BerthShipLocal(FVector2D P,double& Lx,double& Ly)
{
    constexpr double BX=866.0,BY=-1121.0,S=11.8;
    constexpr double C=-0.2250504,Sn=-0.9743471;
    const double Dx=(P.X-BX)/S,Dy=(P.Y-BY)/S;
    Lx=C*Dx+Sn*Dy;
    Ly=-Sn*Dx+C*Dy;
}
static bool OnBerthGangplank(FVector2D P)
{
    return P.X>128. && P.X<=596. && FMath::Abs(P.Y+1200.8)<=42.;
}
static bool OnBerthShipDeck(FVector2D P)
{
    if (P.X<=520. || P.Y>-560. || P.Y<-1900.) return false;
    double Lx,Ly;
    BerthShipLocal(P,Lx,Ly);
    if (Lx>=2. && Lx<=22. && Ly>=-24. && Ly<=-14.) return true;  // Port gangplank entry into waist
    if (Lx>=-6. && Lx<=38. && Ly>=-16.5 && Ly<=12.0) return true; // Main waist deck
    if (Lx>=-36. && Lx<-6. && Ly>=-13.5 && Ly<=10.5) return true; // Forecastle bow deck
    if (Lx>38. && Lx<=58. && Ly>=-13.0 && Ly<=10.0) return true;  // Raised stern quarterdeck
    return false;
}
static double BerthDeckZ(FVector2D P)
{
    if (P.Y>=-550. || P.Y<=-1950. || P.X<=188.) return 0.;
    // Exact piecewise measured Meshy hull interior deck floor (BERTH_WATERLINE = -71.5, SCALE = 11.8):
    //   Waist floor (Lx in [2, 30]) = -54.5 (Z = +100.6 cm), stairs up to forecastle (-41.5 -> -38.0)
    //   and up to aft waist step (-47.2) -> stern quarterdeck (-33.5 -> -28.0)!
    if (OnBerthShipDeck(P))
    {
        double Lx,Ly;
        BerthShipLocal(P,Lx,Ly);
        double Lz=-54.5;
        if (Lx< -10.)
            Lz=FMath::Lerp(-41.5,-38.0,FMath::Clamp((-10.-Lx)/28.,0.,1.));
        else if (Lx<2.)
            Lz=FMath::Lerp(-54.5,-41.5,FMath::Clamp((2.-Lx)/12.,0.,1.));
        else if (Lx<=30.)
            Lz=-54.5;
        else if (Lx<=41.)
            Lz=FMath::Lerp(-54.5,-47.2,FMath::Clamp((Lx-30.)/4.,0.,1.));
        else if (Lx<=50.)
            Lz=FMath::Lerp(-47.2,-33.0,FMath::Clamp((Lx-41.)/7.,0.,1.));
        else
            Lz=FMath::Lerp(-33.0,-28.2,FMath::Clamp((Lx-50.)/8.,0.,1.));
        return -100.0+11.8*(Lz-(-71.5));
    }
    if (OnBerthGangplank(P))
        return 7.0+97.0*FMath::Clamp((P.X-188.)/393.,0.,1.);
    return 0.;
}
static int FaceMove(FVector2D Move)
{
    return (FMath::RoundToInt(FMath::Atan2(Move.Y,-Move.X)*4./UE_DOUBLE_PI)+8)%8;
}
void FWalker::Update(FVector2D Where,int Direction,bool Moving,bool Running,double Time)
{
    if (!Body.IsValid()||!Material.IsValid()) return;
    const bool Local=Costume>=0;
    if (LastFrame<0 || Direction!=Facing)
    {
        if (!Local && Strips[Direction].IsValid()) Facing=Direction;
        if (!Local||LastFrame<0) Material->SetTextureParameterValue(TEXT("Strip"),Strips[Local?0:Facing].Get());
        if (Local) Facing=Direction;
    }
    if (Moving)
    {
        const double Cycle=HasGaits()?FGait::Cycle(Running,StrideScale*Height/272.f):
            Local?(Costume==14||Costume==9?166.:190.):FGait::Cycle(Running,Height/272.f);
        Phase=FMath::Frac(Phase+FVector2D::Distance(Where,Pos)/Cycle);
    }
    int Frame;
    if (!Local) Frame=Moving?FGait::Frame(Phase,Running):int(Time*5.5)%8;
    else
    {
        int Step=int(Phase*4)&3;
        bool Flip=Facing>=5;
        if (ReviewPose()||Pose>=0) Frame=Pose;
        else if (HasGaits())
        {
            int View=FMath::Min(Facing,8-Facing);
            Frame=Moving?(Running?16:4)+(View==0?0:View>=3?8:4)+Step:FMath::Min(3,View);
        }
        else if (Costume==12)
        {
            if (!Moving) Frame=Carrying?1:20;
            else Frame=Step+(!Carrying?4:Facing==4?12:Facing==0?8:0);
        }
        else
        {
            Frame=Moving?4+Step:(int(Time*2.1)&3);
        }
        if (Flipped!=Flip)
        {
            Material->SetScalarParameterValue(TEXT("Width"),Flip?-Width:Width);
            Flipped=Flip;
        }
    }
    if (Frame!=LastFrame) Material->SetScalarParameterValue(TEXT("Frame"),Frame);
    // A held breath is one world-art pixel per step. Leave the boot
    // position unchanged and return to the base pose before a stride.
    int Rise=HasGaits()&&!Moving?FMath::RoundToInt(1.+FMath::Sin(Time*2.13)):0;
    float Span=Height*(1+Rise/178.f);
    if (Rise!=Breath)
    {
        Material->SetScalarParameterValue(TEXT("Height"),Span);
        Body->SetActorScale3D(FVector(Span*.01,Width*.01,.01));
    }
    if (Where!=Pos || LastFrame<0 || Rise!=Breath)
    {
        Breath=Rise;
        if (CanBoard) HeightAtFeet=BerthDeckZ(Where);
        Body->SetActorLocation(FVector(Where.X+DepthOffset,Where.Y,Span*46./136.+1.1+HeightAtFeet));
        if (Costume==12 || CanBoard)
        {
            const bool AtShip=(Where.Y<-550. && Where.Y>-1950. && Where.X>188.);
            const float RideAmt=AtShip?FMath::Clamp(float((Where.X-188.)/393.),0.f,1.f):0.f;
            Material->SetScalarParameterValue(TEXT("Ride"),RideAmt);
            Shadow->SetActorHiddenInGame(AtShip);
        }
        Shadow->SetActorLocation(FVector(Where,3.2));
    }
    LastFrame=Frame;
    Pos=Where;
}

void FStreet::RefreshDock()
{
    if (!DockPreview||!Started) return;
    for (const auto& Entry:People)
    {
        auto& W=*Entry;
        const int Pair=W.ReviewResident()&&OriginalResidents?4:W.ReviewPose()&&OriginalHead?2:0;
        const int Slot=Pair+(FineDetail?1:0);
        if (W.Strips[Slot].IsValid()) W.Material->SetTextureParameterValue(TEXT("Strip"),W.Strips[Slot].Get());
        if (W.ReviewResident())
        {
            const float Cells=OriginalResidents?1.f:4.f;
            W.Material->SetScalarParameterValue(TEXT("Columns"),Cells);
            W.Material->SetScalarParameterValue(TEXT("Rows"),Cells);
            W.Pose=OriginalResidents?0:4*ResidentDye+ResidentFace;
            W.Update(W.Pos,W.Facing,false,false,Clock);
        }
    }
}

bool FStreet::ChangeOutfit()
{
    if (!Started||!Sheet->P.Look.Boston||!People[0]->Material.IsValid()) return false;
    auto& W=*People[0];
    auto& Garb=Sheet->P.Look.Garb;
    int Previous=Garb;
    int Next=(Sheet->Outfit()+1)%3;
    Garb=-1;
    if (Sheet->Outfit()!=Next) Garb=Next;
    FArt Art;
    if (!Art.Compose(*Sheet,0,true)) {Garb=Previous;return false;}
    W.Strips[0].Reset(Art.Sprite.Texture.Get());
    W.Material->SetTextureParameterValue(TEXT("Strip"),W.Strips[0].Get());
    return true;
}

void FStreet::Stop(UWorld* World)
{
    for (const auto& Entry : People)
    {
        if (Entry->Body.IsValid()) Entry->Body->Destroy();
        if (Entry->Shadow.IsValid()) Entry->Shadow->Destroy();
    }
    People.Reset();
    Trail.Reset();
    Cancel();
    Chat = {};
    Started = false;
    SaveFailed = false;
    Clock = 0;
    Transfers = 0;
    Exchanges = 0;
    FreightSide = 0;
    Sheet = nullptr;
}

bool FStreet::Start(UWorld* World,FSheet& Source)
{
    if (Started) return true;
    for (const auto& Entry:People)
    {
        if (Entry->Body.IsValid()) Entry->Body->Destroy();
        if (Entry->Shadow.IsValid()) Entry->Shadow->Destroy();
    }
    People.Reset();
    Sheet=&Source;
    TActorIterator<ACameraActor> It(World); if (It) Camera=*It;
    if (!Camera.IsValid()||!World->GetFirstPlayerController()) return false;
    Camera->GetRootComponent()->SetMobility(EComponentMobility::Movable);
    World->GetFirstPlayerController()->SetViewTarget(Camera.Get());
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Study/M_ChapterTraveler.M_ChapterTraveler"));
    auto* Shade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Study/M_BootShadow.M_BootShadow"));
    auto* Sailor=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Study/M_ChapterDeckhand.M_ChapterDeckhand"));
    if (!Sailor || !Paint || !Plane || !Shade) return false;
    // Cold shader caches otherwise show opaque placeholder rectangles on
    // the first visit. Finish only the two masked materials, once on entry.
    Paint->EnsureIsComplete();
    Sailor->EnsureIsComplete();
    auto Spawn=[&](float Width,float Height,UMaterialInterface* Mat,bool Flat)
    {
        auto* A=World->SpawnActor<AStaticMeshActor>();
        auto* C=A->GetStaticMeshComponent();
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Plane);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetMaterial(0,Mat);
        C->SetCastShadow(!Flat);
        if (!Flat) A->SetActorRotation(FRotator(90,0,0));
        A->SetActorScale3D(FVector(Height*.01,Width*.01,.01));
        return A;
    };
    FArt Art;
    // Two casts share the same tested destinations. Stable for the save,
    // including reloads, changing equipment, and entering a room.
    int Shift=FCrc::StrCrc32(*Source.P.Name)&1;
    int Override;
    if(FParse::Value(FCommandLine::Get(),TEXT("HarborShift="),Override))
        Shift=FMath::Clamp(Override,0,1);
    CastShift=Shift;
    UE_LOG(LogTemp,Display,TEXT("Long Wharf cast %d"),Shift);
    auto Add=[&](const FSheet& Look,FVector2D At,float Scale,int Facing,bool Mobile,int Costume=-1,float Deck=0,double Speed=0)
    {
        auto& W=*People.Add_GetRef(MakeUnique<FWalker>());
        // Keep overlapping masked character quads out of the same depth plane.
        W.DepthOffset=People.Num()*.37f;
        W.Facing=Facing;
        W.Phase=FMath::Frac(People.Num()*.37);
        W.Costume=Costume;
        W.OnDeck=Deck!=0;
        W.CanBoard=!DockPreview && People.Num()<=4;
        W.Delay=People.Num()*1.723;
        W.HeightAtFeet=Deck;
        W.Speed=Speed;
        if (W.ReviewPose())
        {
            // Keep both sample densities ready for immediate comparison.
            TArray<int> Crowns;
            auto LoadPair=[&](const FString& Key,int Slot,int Frames)
            {
                FPicture Detail;
                if (!FNeighbors::DockLooks(*Key,Frames,Art.Sprite,Detail,Crowns)) return false;
                W.Strips[Slot].Reset(Art.Sprite.Texture.Get());
                W.Strips[Slot+1].Reset(Detail.Texture.Get());
                return true;
            };
            const FString BodyType=Costume==FWalker::ReviewWoman||Costume==FWalker::ReviewSeller?TEXT("female"):TEXT("male");
            const FString SetKey=W.ReviewResident()?TEXT("trade-")+BodyType:BodyType;
            const int Frames=W.ReviewResident()?16:4;
            if (!LoadPair(TEXT("previous-")+SetKey,2,Frames)||!LoadPair(SetKey,0,Frames)) return false;
            Crowns.Reset();
            if (W.ReviewResident()&&!LoadPair(TEXT("npc-")+BodyType,4,1)) return false;
            W.Pose=W.ReviewResident()?0:FitBuild;
        }
        else if (Costume>=0)
        {
            if (Costume==22)
            {
                W.StrideScale=Look.StrideScale();
                if (!Art.Compose(Look,0,true)) return false;
            }
            else
            {
                FPicture Low;
                if(!FNeighbors::Cast(Art.Sprite,People.Num()-1,Shift,DockPreview?&Low:nullptr))return false;
                if (CastStudy())
                    if (const float* Size=Source.Data.CastScale.Find(FString::Printf(TEXT("%d-%d"),Shift,People.Num()-1)))
                        Scale*=*Size;
                if(DockPreview) W.Strips[0].Reset(Low.Texture.Get());
            }
            W.Strips[DockPreview?1:0].Reset(Art.Sprite.Texture.Get());
        }
        else for (int I=0;I<8;++I)
        {
            if (I!=Facing && !Mobile) continue;
            if (!Art.Compose(Look,I,true)) return false;
            W.Strips[I].Reset(Art.Sprite.Texture.Get());
        }
        W.Material=UMaterialInstanceDynamic::Create((Deck||Costume==12||W.CanBoard)?Sailor:Paint,World);
        if (W.CanBoard) W.Material->SetScalarParameterValue(TEXT("Ride"),0.f);
        W.Material->SetScalarParameterValue(TEXT("Columns"),W.ReviewResident()?1.f:Costume>=0?4.f:8.f);
        W.Material->SetScalarParameterValue(TEXT("Rows"),Costume<0?3.f:W.ReviewPose()?Art.Sprite.Texture->GetSizeY()/136.f:Art.Sprite.Texture->GetSizeY()/272.f);
        W.Height=Scale*2.72f*(Costume>=0&&Costume!=22?100:Look.P.Look.Height);
        W.Width=Costume>=0?W.Height:Scale*2.72f*Look.P.Look.Build;
        W.Material->SetScalarParameterValue(TEXT("Width"),W.Width);
        W.Material->SetScalarParameterValue(TEXT("Height"),W.Height);
        W.Body=Spawn(W.Width,W.Height,W.Material.Get(),false);
        W.Shadow=Spawn(98*Scale,86*Scale,Shade,true);
        W.Update(At,Facing,false,false,0);
        if (Deck||Costume==12||W.CanBoard)
        {
            W.Body->GetStaticMeshComponent()->SetBoundsScale(W.CanBoard?3.f:2.f);
            W.Shadow->SetActorHiddenInGame(Deck!=0);
        }
        return true;
    };
    Player={Source.P.North,Source.P.East};
    if (!FMath::IsFinite(Player.X)||!FMath::IsFinite(Player.Y)) Player={-35,-138};
    FSheet N=Source;
    N.New();
    if (DockPreview)
    {
        // Use the party slots so resident scripts retain their normal indices.
        // All four stand at the same depth under the ordinary wharf lighting.
        Player={35,-125};
        if (!Add(N,{35,-181},.95f,1,false,FWalker::ReviewWoman) ||
            !Add(N,{35,-69},1.f,7,false,FWalker::ReviewMan) ||
            !Add(N,{35,-325},.95f,1,false,FWalker::ReviewSeller) ||
            !Add(N,{35,56},1.f,7,false,FWalker::ReviewCooper)) return false;
    }
    else if (!Add(Source,Player,Source.Kind().Scale,0,true,Source.P.Look.Boston?22:-1) ||
        !Add(N,{30,1327},1.06f,7,true,FWalker::Guide) ||
        // Leave room for the reader by the warrant at Y=562.
        !Add(N,{43,656},.65f,1,false,20) || !Add(N,{38,747},.77f,7,false,21)) return false;
    // Host indices 5, 7 and 9 follow their doors into the interior sets.
    struct FTown {double X,Y; int Outfit; float Scale; double Speed=0;};
    static constexpr FTown Locals[]={
        {42,-2214,8,1.02f,112},{91,3449,2,.98f},{109,4934,1,1.f},
        {367,6602,3,.99f},{761,9356,8,1.05f,112},{523,10702,4,.99f},
        {127,14938,6,1.03f},{32,-3468,0,.97f},{167,12328,5,.96f},
        {181,13810,7,1.f},{104,8210,9,.96f,119},{-8,-1140,12,1.03f,132},
        {57,2479,15,.99f},{-146,5782,5,1.f},{186,7480,10,.97f},
        {-46,10110,11,1.02f,157},{-115,12559,1,1.02f},{-28,14513,9,1.f,104},
        {-36,-824,13,.99f,145},{26,-2598,15,1.04f},{-16,1860,14,.98f,122},
        {67,3047,10,1.01f},{126,148,16,.98f},
        {28,411,8,1.02f,155},{-32,4752,14,.97f,134},
        {43,7815,11,1.f,141}};
    for (const auto& T:Locals)
        if (!Add(N,{T.X,T.Y},T.Scale,0,false,T.Outfit,0,T.Speed)) return false;
    for (TActorIterator<AStaticMeshActor> ItBox(World);ItBox;++ItBox)
    {
        if (ItBox->ActorHasTag(TEXT("DeckFreight"))) ShipBox=*ItBox;
        if (ItBox->ActorHasTag(TEXT("PierFreight"))) PierBox=*ItBox;
    }
    if (!PierBox.IsValid()||!ShipBox.IsValid()) return false;
    Freight(0);
    int OnDeck=0;
    for (int I=0;I<4;++I)
    for (TActorIterator<ATargetPoint> ItDeck(World);ItDeck;++ItDeck) if (ItDeck->ActorHasTag(FName(*FString::Printf(TEXT("Deckhand%d"),I))))
    {
        FVector Spot=ItDeck->GetActorLocation();
        if (!Add(N,{Spot.X,Spot.Y},1.f,0,false,16+I,Spot.Z,113+I*5)) return false;
        ++OnDeck;
    }
    UE_LOG(LogTemp,Display,TEXT("Boston roster %d figures, %d sailors on deck, Quay/Boston shift %d"),People.Num(),OnDeck,CastShift);
    if (OnDeck!=4) return false;
    DirectResidents();
    Sky.Init(World);
    Started=true;
    Jump(Player);
    if (DockPreview) RefreshDock();
    return true;
}

// These coordinates are shared with Tools/workrooms.py. A room is a real
// part of the level, so the normal save position also restores its interior.
static constexpr double Rooms[]={0.,-15400.,-19900.,-24400.};
static int WhichRoom(double Y)
{
    for (int I=1;I<=3;++I) if (FMath::Abs(Y-Rooms[I])<1020.) return I;
    return 0;
}
int FStreet::Room() const {return WhichRoom(Player.Y);}
static const TCHAR* HouseNames[]={TEXT(""),TEXT("Sail loft"),TEXT("Crown and Anchor"),TEXT("Printing office")};
static const FVector2D Outside[]={{0,0},{-65,3450},{143,6602},{265,10702}};
static const FVector2D Shopkeep[]={{0,0},{91,3449},{367,6602},{523,10702}};
FStop FStreet::Host() const
{
    const int I=Room();
    const TCHAR* PeopleHere[]={TEXT(""),TEXT("Sailmaker"),TEXT("Innkeeper"),TEXT("Printer")};
    return {PeopleHere[I],{I==2?72.:120.,Rooms[I]+110.},343};
}
void FStreet::Leave()
{
    if (!Room()) return;
    Cancel();
    Jump(Outside[Room()]);
    Save();
}
bool FStreet::Walkable(FVector2D P)
{
    const double X=P.X,Y=P.Y;
    if (int I=WhichRoom(Y))
    {
        double Local=Y-Rooms[I];
        if (X< -397||X>135||FMath::Abs(Local)>781) return false;
        if (FMath::Abs(Local)>699&&X< -50&&X> -301) return false;
        if (I==2 && FMath::Abs(Local)>399 && X> -61) return false;
        if (I==1 && FMath::Abs(Local)>477 && X>47) return false;
        if (I==3 && Local< -181 && X>69) return false;
        return true;
    }
    if (Y< -4010 || Y>16168) return false;
    if (Y<4416)
    {
        // Allow walking cleanly across the Long Wharf gangplank and onto the moored galleon's decks!
        if (OnBerthGangplank(P) || OnBerthShipDeck(P)) return true;
        if (X< -155||X>128) return false;
        // Test the foot position, not the transparent margins of the billboard.
        // All dimensions below are half extents in cm before adding clearance.
        auto Block=[&](double CX,double CY,double HX,double HY)
        {
            const double DX=FMath::Max(0.,FMath::Abs(X-CX)-HX);
            const double DY=FMath::Max(0.,FMath::Abs(Y-CY)-HY);
            return DX*DX+DY*DY<38.*38.;
        };
        // Original loose cargo actors from build.py and quay_layout.py.
        if (Block(62,-893,45,41)||Block(80,-784,51,47)||Block(78,-685,42,38)||
            Block(134,259,29,24)) return false;
        // Noticeboard, Customs steps, booths, cargo boom and stacked load by Market Row.
        if (Block(149,-416,14,126)||Block(149,824,67,94)||Block(158,562,38,56)||
            Block(177,1492,53,150)||Block(187,-1812,53,150)||Block(192,2220,57,52)||
            Block(8,4211,51,47)||Block(110,4211,34,34)) return false;
        for (int At:{-3900,-2780,-1505,1780,2730,3860})
            if (Block(145,At,35,35)||Block(131,At+100,44,39)||Block(114,At+185,27,27)) return false;
        for (int At:{-3380,-2310,-1270,1990,3120,4190}) if (Block(156,At,19,19)) return false;
        for (int At:{-635,315}) if (Block(161,At,13,13)) return false;
        for (int At:{-635,906}) if (Block(-192,At,18,18)) return false;
        for (int Section:{-2920,0,2920})
            for (int At=-960;At<=960;At+=240) if (Block(-202,Section+At,22,22)) return false;
        return true;
    }
    if (X< -570 || X> (Y<5910?372:Y<7190?727:Y<8040?435:Y<9070?871:Y<10143?1051:Y<11270?793:Y<12030?523:Y<12950?430:Y<14509?723:487)) return false;
    // Solid footprints are expanded by the radius of the character's feet.
    static const int R[][4]={
        {412,14718,91,110},{412,15841,91,109},{412,16287,91,112},{579,11344,76,94},{481,11770,67,67},
        {156,4702,156,196},{267,5376,156,196},{448,6109,156,196},{499,7028,156,196},
        {-465,5847,137,173},{-429,11543,130,173},{115,15420,132,160},{340,7931,83,208},
        {682,6916,75,228},{28,9620,163,169},{665,11031,88,140},{773,10577,66,142},
        {383,9610,49,609},{735,8094,71,71},{748,8964,72,73},{748,10256,72,73}};
    for (const auto& B:R)
        if (FMath::Abs(Y-B[1])<B[3]&&FMath::Abs(X-B[0])<B[2] && !(B[1]==9610&&B[0]==383&&FMath::Abs(Y-9610)<315)) return false;
    for (int At:{12962,13315,14190,14563}) if (FMath::Abs(Y-At)<69&&FMath::Abs(X-511)<69) return false;
    return true;
}
double FStreet::PersonalSpace(const FWalker& A,const FWalker& B)
{
    return FMath::Clamp((A.Width+B.Width)*.133,56.,82.);
}
bool FStreet::ClearGround(FVector2D P,int Index) const
{
    if (!Walkable(P)) return false;
    if (FreightSide==0 && Index!=15 && FMath::Abs(P.X-45)<70 && FMath::Abs(P.Y+1010)<72) return false;
    return true;
}
bool FStreet::CanStand(FVector2D P,int Index) const
{
    if (!ClearGround(P,Index)) return false;
    // The player's followers reuse the leader's recorded path. Other people,
    // including the family before recruitment, are solid in both directions.
    for (int I=Index?0:Joined()+1;I<People.Num();++I)
    {
        const auto& Other=*People[I];
        if (I==Index || Other.OnDeck) continue;
        FVector2D D=P-Other.Pos;
        if (FMath::Abs(D.Y)>90.) continue;
        double Radius=PersonalSpace(Other,*People[Index]);
        if (FMath::Square(D.X*1.12)+FMath::Square(D.Y)<Radius*Radius) return false;
    }
    return true;
}

FVector2D FStreet::ClearPlace(FVector2D Place) const
{
    if (CanStand(Place)) return Place;
    // Old saves can be inside newly solid cargo, or a worker may be standing
    // where the player stopped. Keep the closest free point in this room.
    for (int R=10;R<=420;R+=10)
        for (int I=0;I<24;++I)
        {
            const double A=I*UE_DOUBLE_PI/12.;
            FVector2D Test=Place+FVector2D(-FMath::Cos(A),FMath::Sin(A))*R;
            if (WhichRoom(Test.Y)==WhichRoom(Place.Y)&&CanStand(Test)) return Test;
        }
    return {-35,-138};
}

void FStreet::Jump(FVector2D Place)
{
    Chat={};
    Focus=Player=Place;
    static constexpr int Hosts[]={0,5,7,9};
    for (int I=1;I<=3;++I)
        People[Hosts[I]]->Update(Room()==I?Host().Pos:Shopkeep[I],0,false,false,Clock);
    Focus=Player=ClearPlace(Place);
    Trail.Reset();
    Trail.Add(Player);
    // Seed behind a checkpoint in a direction with room for the party.
    int Best=0;
    FVector2D Direction(0,-1);
    for (int I:{0,1,-1,4,2,-2,3,-3})
    {
        const double A=I*UE_DOUBLE_PI/4.;
        FVector2D Ray(FMath::Sin(A),-FMath::Cos(A));
        int Steps=0;
        while (Steps<57 && CanStand(Player+Ray*((Steps+1)*9.))) ++Steps;
        if (Steps>Best) {Best=Steps; Direction=Ray;}
        if (Best>=43) break;
    }
    for (int J=1;J<58;++J) Trail.Add(Player+Direction*(FMath::Min(Best,J)*9.));
    Step({},false,0);
}
int FStreet::DialogueTile(int Actor) const
{
    const int Beat=int((Clock-LineStart)*8.);
    // Allow time to read a held line. Rest at the end of each phrase.
    const int Variant=(Actor+Line+Sheet->P.ChapterStep+Beat/32)%4;
    return Motion::Dialogue[Actor-1][int(LineActor()==Actor)][Variant][FMath::Min(23,Beat%32)];
}
void FStreet::Step(FVector2D Axis,bool Sprint,double Dt)
{
    if (!Started || !Camera.IsValid()) return;
    Dt=FMath::Min(.066,Dt);
    Clock+=Dt;
    if (DockPreview||Dialog()||Map) Axis=FVector2D::ZeroVector;
    FVector2D Move=Axis.GetClampedToMaxSize(1.)*Dt*(Sprint?FGait::Run:FGait::Walk);
    FVector2D Prev=Player;
    const int Count=FMath::Max(1,FMath::CeilToInt(Move.Size()/7));
    for (int I=0;I<Count;++I)
    {
        FVector2D Next=Player;
        Next.X+=Move.X/Count;
        if (CanStand(Next)) Player=Next;
        Next=Player;
        Next.Y+=Move.Y/Count;
        if (CanStand(Next)) Player=Next;
        while (FVector2D::Distance(Player,Trail[0])>=9.)
            Trail.Insert(Trail[0]+(Player-Trail[0]).GetSafeNormal()*9.,0);
        if (Trail.Num()>58) Trail.SetNum(58,EAllowShrinking::No);
    }
    const double Fraction=FMath::Clamp(FVector2D::Distance(Player,Trail[0])/9.,0.,1.);
    const int Party=Joined();
    for (int I=0;I<4;++I)
    {
        auto& W=*People[I];
        if (DockPreview)
        {
            if (!W.ReviewResident()) W.Pose=FitBuild;
            W.Update(W.Pos,W.Facing,false,false,Clock+I*.69);
            continue;
        }
        FVector2D At=W.Pos;
        if (I==0) At=Player;
        else if (I<=Party) At=FMath::Lerp(Trail[I*14],Trail[I*14-1],Fraction);
        const FVector2D Delta=At-W.Pos;
        const bool Moving=I<=Party && Prev!=Player && !Delta.IsNearlyZero() && Delta.SizeSquared()<6400.;
        int Face=Moving?FaceMove(Delta):W.Facing;
        W.Pose=-1;
        const int Speaking=LineActor();
        if (Speaking>=0 && (I<=Party||I==Speaking||FVector2D::Distance(Player,At)<325.))
        {
            // The traveler keeps their created appearance. Companions use
            // complete registered drawings, including the collar and hands.
            const int Target=Speaking!=I?Speaking:I==0?1:0;
            Face=People[Target]->Pos.Y<At.Y?6:2;
            if (I>0) W.Pose=28+DialogueTile(I);
        }
        else if (I>Party && I>0 && !Dialog())
        {
            const int Beat=int((Clock+W.Delay)/2.1)%6;
            static constexpr int Wait[][6]={{},{7,6,0,2,1,0},{4,7,0,1,2,1},{6,7,4,7,6,0}};
            Face=Wait[I][Beat];
        }
        W.Update(At,Face,Moving,Sprint,Clock+I*.69);
    }
    MoveResidents(Dt);
    Focus+=(Player-Focus)*(1.-FMath::Exp(-9.*Dt));
    if (DockPreview&&InspectFit)
    {
        Camera->GetCameraComponent()->SetFieldOfView(13.5f);
        Camera->SetActorLocationAndRotation({-2940+Focus.X*.75,Focus.Y,1230.},FRotator(-20.75,0.,0.));
        Sky.Tick(Camera->GetWorld(),Clock,float(Dt),Focus.Y,false);
        return;
    }
    if (int I=Room())
    {
        Camera->GetCameraComponent()->SetFieldOfView(45.f);
        Camera->SetActorLocationAndRotation({-2300+Focus.X*.21,Rooms[I]+(Focus.Y-Rooms[I])*.42,1182.},
                                             FRotator(-21.75,0.,0.));
        Sky.Tick(Camera->GetWorld(),Clock,float(Dt),Focus.Y,true);
        return;
    }
    const float Land=FMath::SmoothStep(3010.f,5360.f,float(Focus.Y));
    const float Aboard=FMath::SmoothStep(180.f,620.f,float(Focus.X))*(1.f-FMath::SmoothStep(-600.f,-300.f,float(Focus.Y)));
    float Square=1-FMath::SmoothStep(393.f,1585.f,float(FMath::Abs(Focus.Y-9610)));
    float Church=1-FMath::SmoothStep(315.f,1375.f,float(FMath::Abs(Focus.Y-13747)));
    Camera->GetCameraComponent()->SetFieldOfView(47.5f+Land*2.5f+Square*2.5f+Church*5.f+Aboard*4.f);
    Camera->SetActorLocationAndRotation({-2940+Focus.X*.75-Land*118.-Aboard*180.,Focus.Y,1230+Land*183.+Aboard*165.},
                                         FRotator(-13.48-4.51*Land+Square*1.6+Church*3.51-Aboard*1.2,0.,0.));
    Sky.Tick(Camera->GetWorld(),Clock,float(Dt),Focus.Y,false);
}
FString FStreet::District() const
{
    if (Room()) return HouseNames[Room()];
    if (Player.X>420. && Player.Y< -550. && Player.Y> -1950.) return TEXT("Aboard Ship");
    if (Player.Y< -1390) return TEXT("The Landing");
    if (Player.Y<2580) return TEXT("Long Wharf");
    if (Player.Y<4380) return TEXT("The Sail Loft");
    if (Player.Y<8000) return TEXT("Market Row");
    if (Player.Y<11945) return TEXT("King Street");
    if (Player.Y<14550) return TEXT("Meeting House");
    return TEXT("Coach Yard");
}

FStop FStreet::Goal() const
{
    if (int I=Room())
    {
        if (Sheet->P.ChapterStep==I+1 && (I!=1 || !Sheet->P.ByBoat))
            return {TEXT("Speak to the ")+Host().Label.ToLower(),Host().Pos,Host().Radius};
        return {TEXT("Return to the street"),{-370,Rooms[I]},183};
    }
    switch (Sheet->P.ChapterStep)
    {
        case 0:return {TEXT("Find the man in the black cloak"),{30,1327}};
        case 1:return {TEXT("Read the new warrant by Customs"),{61,562}};
        case 2:return Sheet->P.ByBoat?FStop{TEXT("Distract the watch at the landing"),{42,-2214}}:
            FStop{TEXT("Ask the sailmaker for shelter"),{91,3449}};
        case 3:return {TEXT("Meet the innkeeper at the Anchor"),{367,6602},335};
        case 4:return {TEXT("Find the printer on King Street"),{523,10702},321};
        case 5:return {TEXT("Deliver the pass to the coachman"),{127,14938},304};
        default:return {TEXT("Explore Boston"),Player};
    }
}
static const TArray<FStop> Stops={
    {TEXT("Notices"),{143,-416}},{TEXT("Chandler"),{32,-3468}},{TEXT("Wharf watch"),{42,-2214}},
    {TEXT("Customs"),{94,836}},{TEXT("Sailmaker"),{91,3449}},{TEXT("Fishmonger"),{109,4934}},
    {TEXT("Innkeeper"),{367,6602}},{TEXT("Town House"),{761,9356}},{TEXT("Well"),{28,9620}},
    {TEXT("Printing office"),{523,10702}},{TEXT("Apothecary"),{167,12328}},{TEXT("Minister"),{181,13810}},
    {TEXT("Coachman"),{127,14938}},{TEXT("Derrick"),{170,2220}}};
FStop FStreet::Nearby() const
{
    if (int I=Room())
    {
        if (Player.X< -296 && FMath::Abs(Player.Y-Rooms[I])<195) return {TEXT("Return to the street"),Player};
        if (Player.Y<Rooms[I]-429.) return {I==1?TEXT("Inspect the folded sail"):I==2?TEXT("Listen by the table"):TEXT("Read the discarded proof"),Player};
        if (Host().Near(Player)) return Goal().Label.StartsWith(TEXT("Speak"))?Goal():Host();
        return {TEXT(""),Player};
    }
    if (Sheet->P.ChapterStep<6&&Goal().Near(Player)) return Goal();
    FStop Result={TEXT(""),Player};
    double Best=UE_BIG_NUMBER;
    for (const auto& S:Stops)
    {
        double D=FVector2D::Distance(S.Pos,Player);
        if (D<Best&&D<S.Radius) { Result=S; Best=D; }
    }
    return Result;
}
bool FStreet::Save()
{
    if (DockPreview) return true;
    Sheet->P.North=Player.X;
    Sheet->P.East=Player.Y;
    Sheet->P.LocationName=District();
    if (Sheet->P.MapId.IsEmpty()) Sheet->P.MapId=TEXT("BostonChapter");
    SaveFailed=!FSaveStore::SaveSlot(*Sheet,District());
    return !SaveFailed;
}
void FStreet::Cancel()
{
    Map=false;
    Lines.Reset();
    Pending=-1;
    Choosing=false;
    Line=0;
}
void FStreet::Inspect()
{
    int I=Room()-1;
    auto& P=Sheet->P;
    P.ClueDice.SetNumZeroed(3);
    if (!P.ClueDice[I]) {P.ClueDice[I]=FMath::RandRange(1,20);Save();}
    static const TCHAR* Skills[]={TEXT("Investigation"),TEXT("Perception"),TEXT("History")};
    static const int AbilitiesUsed[]={3,4,3};
    static const TCHAR* Success[]={
        TEXT("The seam hides a shipping receipt. The same seed grain was sold in Louisville and billed again to House Smith in Ohio."),
        TEXT("A constable repeats his instructions. ‘Tell them the mages stole the seed. No one will count sacks after a hungry winter.’"),
        TEXT("The royal seal belongs to the prison office. Why did a prison order crates of crystal from a glassworks in Ohio?")};
    static const TCHAR* Failure[]={
        TEXT("There is paper in the seam, but the stitches are too fine to pick out without ruining the sail."),
        TEXT("The bell rings just as one of the men lowers his voice. All you catch is a place name. Louisville."),
        TEXT("The seal is familiar. A thumbprint in the wet ink has blurred the letters around its edge.")};
    const int Ability=Sheet->Mod(AbilitiesUsed[I]);
    const int Prof=P.Expertise.Contains(Skills[I])?4:Sheet->AllSkills().Contains(Skills[I])?2:0;
    const int Total=P.ClueDice[I]+Ability+Prof;
    FString Roll=FString::Printf(TEXT("d20   %d    %s %+d    Training %+d    =    %d   /   DC 12"),
        P.ClueDice[I],*Abilities[AbilitiesUsed[I]],Ability,Prof,Total);
    Lines.Add({FString(Skills[I])+(Total>=12?TEXT("    ·    Success"):TEXT("    ·    Miss")),Roll});
    Lines.Add({HouseNames[I+1],Total>=12?Success[I]:Failure[I]});
}
void FStreet::Act(int Choice)
{
    auto& P=Sheet->P;
    if (Map) {Map=false; return;}
    if (Dialog())
    {
        if (Line+1<Lines.Num()) {++Line;LineStart=Clock;return;}
        if (Choosing && Choice==0) return;
        if (Pending>=0)
        {
            P.ChapterStep=Pending;
            if (Pending==2) P.ByBoat=Choice==2;
            if (Pending==5) P.UsedOwnName=Choice==1;
            if (Pending==3&&P.ByBoat) Jump({-129,4647});
            Save();
        }
        Cancel();
        return;
    }
    LineStart=Clock;
    auto Say=[this](FString Who,FString What,int Actor=-1){Lines.Add({Who,What,Actor});};
    const auto Target=Nearby();
    if (Target.Label.IsEmpty()) return;
    if (Room())
    {
        if (Target.Label==TEXT("Return to the street")) {Leave();return;}
        if (Target.Pos==Player && Target.Label!=Host().Label) {Inspect();return;}
        if (Target.Label!=Goal().Label)
        {
            const TCHAR* Aside[]={TEXT(""),TEXT("Check the seam on the folded sail to your left. They’ve been sewing their bills into the cloth."),
                TEXT("I wouldn’t interrupt those two at the left table. You might learn something if you listen."),
                TEXT("There’s a proof left on the press at the far left. Tell me if you recognize the seal.")};
            Say(Host().Label,Aside[Room()],3+2*Room());return;
        }
    }
    else
    {
        for (int I=1;I<=3;++I)
            if (Target.Pos==Shopkeep[I])
            {
                Jump({-123,Rooms[I]-271.});
                Save();return;
            }
    }
    if (Target.Label==Goal().Label)
    {
        Pending=P.ChapterStep+1;
        switch(P.ChapterStep)
        {
            case 0:
                Say(TEXT("The guide"),TEXT("You answered the notice? Let me see your hands."),1);
                Say(P.Name,TEXT("Good enough to carry a crate. Is that all you need?"),0);
                Say(TEXT("The guide"),TEXT("I was hoping they’d be steady. There’s a man pasting up a warrant outside Customs. Read it before you decide to come with me."),1);
                break;
            case 1:
                Say(TEXT("House Adams"),TEXT("Three rewards. Payable separately. A man in a black wool cloak. A girl with a brass comb. A boy with a burn on his sleeve."));
                Say(TEXT("Joey"),TEXT("You were supposed to be here before they lit the lamps."),2);
                Say(TEXT("The guide"),TEXT("How do you know who I am?"),1);
                Say(TEXT("Joey"),TEXT("They put you in the middle."),2);
                Say(TEXT("Sandra"),TEXT("See the one in the captain’s coat? He came to our house. Don’t take us on that ship."),3);
                Say(TEXT("The guide"),TEXT("Their mother wants them safe in Atlanta. There’s a train from Nashville. First we have to get past the watch."),1);
                Say(TEXT("Sandra"),TEXT("The sailmaker knows Mama. Or we can slip across in the empty cargo boat while you keep the watch busy."),3);
                Choosing=true;
                break;
            case 2:
                if (P.ByBoat)
                {
                    Say(P.Name,TEXT("You’ve charged the same cargo twice. Show me which line in that book is mine."),0);
                    Say(TEXT("Wharf watch"),TEXT("Stand there. Keep your finger on the page. I’ll fetch the clerk."),4);
                    Say(TEXT("The guide"),TEXT("That bought us a crossing. The boatman put us ashore by the fish stalls. Look for the Crown and Anchor."),1);
                }
                else
                {
                    Say(TEXT("Sailmaker"),TEXT("Up the stairs, quick. There’s a bolt of uncut sailcloth hanging over the far door. It opens onto Market Row."),5);
                    Say(TEXT("Sandra"),TEXT("There’s a man watching your shop now. Tell your son to come home the long way."),3);
                    Say(TEXT("Sailmaker"),TEXT("I will. Wait for the next bell, then ask for the innkeeper at the Crown and Anchor."),5);
                }
                break;
            case 3:
                Say(TEXT("Innkeeper"),P.ByBoat?TEXT("The clerk is still adding up your bill. I’ve never seen him work so hard."):TEXT("The sailmaker’s boy came through the kitchen. His mother sends her thanks."),7);
                Say(TEXT("Innkeeper"),TEXT("House Adams has closed the road to wagons without a freight pass. The printer beyond the Town House owes me a favor."),7);
                Say(TEXT("The guide"),TEXT("I’ll keep the children close. Walk past the well and look for a red sign."),1);
                break;
            case 4:
                Say(TEXT("Printer"),TEXT("Two bolts of cloth, one chest of nails. Good. That much is true. Whose name goes at the bottom?"),9);
                Say(TEXT("The guide"),TEXT("If they trace the load, they’ll come looking for whoever signs."),1);
                Say(TEXT("Printer"),TEXT("I can use the guild’s mark. Every trader in that book will have questions to answer. Or I can set your name in type."),9);
                Choosing=true;
                break;
            case 5:
                Say(TEXT("Coachman"),P.UsedOwnName?P.Name+TEXT(". Someone at that gate is going to remember you. Put the papers on the seat."):TEXT("The guild’s mark. That’ll get us through the gates. I’ll send the traders a warning."),10);
                Say(TEXT("Sandra"),TEXT("That fishmonger’s going back to the harbor. Can he tell Mama we made it?"),3);
                Say(TEXT("The guide"),TEXT("Here. Write it on the back of this."),1);
                Say(TEXT("Sandra"),TEXT("She’ll believe him."),3);
                Say(TEXT("The guide"),TEXT("Let her see your handwriting anyway."),1);
                Say(TEXT("Long Wharf"),TEXT("Joey adds a crooked little boat below Sandra’s name. She starts to straighten its mast, then folds the paper. The wagon is ready."));
                break;
        }
        return;
    }
    static const TCHAR* Local[]={
        TEXT("Freight hand wanted. Boston to Nashville, Tennessee. One partner to load, guard and deliver trade goods. Meet the man in the black cloak before the lamps are lit."),
        TEXT("Cordage, tallow and lamp oil. You’d think we’d sell more candles since the curfew. People are afraid of being seen awake."),
        TEXT("Wages or cargo? If you’re collecting wages, come back tomorrow. If it’s cargo, come back with a receipt."),
        TEXT("A notice bears the seal of House Adams. Any child showing signs of magic is to be brought before an examiner."),
        TEXT("I sew a blue thread into every sail I make. My son can spot my work a mile out to sea."),
        TEXT("I take the empty baskets back to the wharf at first light. Sometimes a letter finds its way home in one of them."),
        TEXT("A bed upstairs is a shilling. For a place by the kitchen fire, tell me what’s happening upriver."),
        TEXT("Petitions concerning the grain trade have been postponed. The assembly will hear testimony from House Smith in the morning."),
        TEXT("Someone has cut little notches in the windlass, one for each ship that came home this winter."),
        TEXT("They send a new list of forbidden names every week. I keep the old type in a drawer."),
        TEXT("Feverfew for the headache. Ginger for a long ride. If it’s the Empire you’re sick of, I’m out of remedies."),
        TEXT("They took our school register. Yesterday three mothers came to ask whether I’d put their children’s names in it."),
        TEXT("Southbound freight leaves after the next bell. The gate guards want a stamped pass for every wagon."),
        TEXT("The rope is wet. A fresh length of hemp runs down to a crate marked for Nashville.")};
    static constexpr int Speakers[]={-1,11,4,-1,5,6,7,8,-1,9,12,13,10,-1};
    for (int I=0;I<Stops.Num();++I) if (Stops[I].Label==Target.Label) Say(Target.Label,Local[I],Speakers[I]);
}
}
