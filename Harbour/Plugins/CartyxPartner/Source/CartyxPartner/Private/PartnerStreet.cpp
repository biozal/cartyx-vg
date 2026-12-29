#include "PartnerStreet.h"
#include "EngineUtils.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"

namespace Crew
{
static int FaceMove(FVector2D Move)
{
    return (FMath::RoundToInt(FMath::Atan2(Move.Y,-Move.X)*4./UE_DOUBLE_PI)+8)%8;
}
void FWalker::Update(FVector2D Where,int Direction,bool Moving,double Time)
{
    if (!Body.IsValid()||!Material.IsValid()) return;
    if (Direction!=Facing || LastFrame<0)
    {
        if (Strips[Direction].IsValid()) Facing=Direction;
        Material->SetTextureParameterValue(TEXT("Strip"),Strips[Facing].Get());
    }
    int Frame=(int(Time*(Moving?11.:5.5))%8)+(Moving?8:0);
    if (Frame!=LastFrame) Material->SetScalarParameterValue(TEXT("Frame"),Frame);
    if (Where!=Pos || LastFrame<0)
    {
        Body->SetActorLocation(FVector(Where.X+DepthOffset,Where.Y,Height*46./136.+1.1));
        Shadow->SetActorLocation(FVector(Where,3.2));
    }
    LastFrame=Frame;
    Pos=Where;
}

bool FStreet::Start(UWorld* World,FSheet& Source)
{
    Sheet=&Source;
    TActorIterator<ACameraActor> It(World); if (It) Camera=*It;
    if (!Camera.IsValid()||!World->GetFirstPlayerController()) return false;
    Camera->GetRootComponent()->SetMobility(EComponentMobility::Movable);
    World->GetFirstPlayerController()->SetViewTarget(Camera.Get());
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Study/M_ChapterTraveler.M_ChapterTraveler"));
    auto* Shade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Study/M_BootShadow.M_BootShadow"));
    if (!Paint || !Plane || !Shade) return false;
    auto Spawn=[&](float Width,float Height,UMaterialInterface* Mat,bool Flat)
    {
        auto* A=World->SpawnActor<AStaticMeshActor>();
        auto* C=A->GetStaticMeshComponent();
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Plane);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetMaterial(0,Mat);
        C->SetCastShadow(false);
        if (!Flat) A->SetActorRotation(FRotator(90,0,0));
        A->SetActorScale3D(FVector(Height*.01,Width*.01,.01));
        return A;
    };
    FArt Art;
    auto Add=[&](const FSheet& Look,FVector2D At,float Scale,int Facing,bool Mobile)
    {
        auto& W=*People.Add_GetRef(MakeUnique<FWalker>());
        // Keep overlapping masked character quads out of the same depth plane.
        W.DepthOffset=People.Num()*.37f;
        W.Facing=Facing;
        for (int I=0;I<8;++I)
        {
            if (I!=Facing && !Mobile) continue;
            if (!Art.Compose(Look,I)) return false;
            W.Strips[I].Reset(Art.Sprite.Texture.Get());
        }
        W.Material=UMaterialInstanceDynamic::Create(Paint,World);
        W.Height=Scale*2.72f*Look.P.Look.Height;
        const float Width=Scale*2.72f*Look.P.Look.Build;
        W.Material->SetScalarParameterValue(TEXT("Width"),Width);
        W.Material->SetScalarParameterValue(TEXT("Height"),W.Height);
        W.Body=Spawn(Width,W.Height,W.Material.Get(),false);
        W.Shadow=Spawn(124*Scale,115*Scale,Shade,true);
        W.Update(At,Facing,false,0);
        return true;
    };
    Player={Source.P.North,Source.P.East};
    if (!Walkable(Player)) Player={-35,-138};
    if (!Add(Source,Player,Source.Kind().Scale,0,true)) return false;
    FSheet N=Source;
    auto Resident=[&](FVector2D Place,bool Male,const TCHAR* Job,const TCHAR* Hair,const TCHAR* Color,int Dye,int Skin,int Face,float Size,int Facing,bool Mobile=false)
    {
        N.New();
        N.SetSex(Male?TEXT("male"):TEXT("female"));
        N.P.CharacterClass=Job;
        auto& L=N.P.Look;
        L.Frame=Male && Size>=1 ? TEXT("large"):TEXT("small");
        L.Face=N.Faces()[Face];
        L.Hair=Hair;
        L.HairColor=Color;
        L.Cloth=N.Data.Cloth[Dye];
        L.Skin=N.Kind().Skin[Skin];
        if (Male && Size>=1) L.Beard=TEXT("full");
        return Add(N,Place,Size,Facing,Mobile);
    };
    if (!Resident({30,1327},true,TEXT("ranger"),TEXT("windswept"),TEXT("342d2a"),11,4,3,1.05f,7,true)||
        !Resident({43,584},true,TEXT("monk"),TEXT("messy"),TEXT("764431"),7,3,5,.63f,1,true)||
        !Resident({63,725},false,TEXT("bard"),TEXT("braids"),TEXT("633e29"),3,4,5,.75f,7,true)||
        !Resident({42,-2214},true,TEXT("fighter"),TEXT("sidepart"),TEXT("b9bcc6"),2,5,1,1,1)||
        !Resident({91,3449},false,TEXT("monk"),TEXT("bun"),TEXT("a8683a"),6,6,4,.98f,7)||
        !Resident({109,4934},true,TEXT("barbarian"),TEXT("short"),TEXT("322222"),7,7,1,1,0)||
        !Resident({367,6602},false,TEXT("bard"),TEXT("curly"),TEXT("a8683a"),2,3,0,.98f,7)||
        !Resident({761,9356},true,TEXT("paladin"),TEXT("short"),TEXT("a8683a"),2,3,0,1.03f,1)||
        !Resident({523,10702},false,TEXT("wizard"),TEXT("bob"),TEXT("483025"),8,5,8,.98f,0)||
        !Resident({127,14938},true,TEXT("rogue"),TEXT("long"),TEXT("674538"),9,6,1,1,7)||
        !Resident({32,-3468},true,TEXT("monk"),TEXT("shaggy"),TEXT("c18856"),10,2,4,.97f,1)||
        !Resident({167,12328},false,TEXT("druid"),TEXT("long"),TEXT("a7a3a3"),5,4,8,.99f,0)||
        !Resident({181,13810},true,TEXT("cleric"),TEXT("tonsure"),TEXT("aaa8aa"),0,3,2,1,7)||
        !Resident({130,8622},true,TEXT("fighter"),TEXT("short"),TEXT("844933"),2,3,2,.99f,6,true)) return false;
    Started=true;
    Jump(Player);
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
        if (X< -155||X>128) return false;
        if (X>16 && ((Y> -1030 && Y< -793) || (Y>268 && Y<401))) return false;
        if (X>64 && ((Y> -560 && Y< -294) || (Y>446&&Y<602) || (Y>709&&Y<939))) return false;
        if (X>72 && ((Y>1304&&Y<1680) || (Y> -2020&&Y< -1610))) return false;
        for (int At:{-3900,-2780,-1505,1780,2730,3860}) if (X>42&&Y>At-61&&Y<At+246) return false;
        for (int At:{-3380,-2310,-1270,1990,3120,4190,-635,313}) if (X>99&&FMath::Abs(Y-At)<55) return false;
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
void FStreet::Jump(FVector2D Place)
{
    Focus=Player=Place;
    static constexpr int Hosts[]={0,5,7,9};
    for (int I=1;I<=3;++I)
        People[Hosts[I]]->Update(Room()==I?Host().Pos:Shopkeep[I],0,false,Clock);
    Trail.Reset();
    // Seed the queue on the accessible side of the player after a checkpoint.
    for (int J=0;J<58;++J)
    {
        FVector2D P=Place+FVector2D(0,(Place.Y< -3500 && !Room()?1:-1)*J*9);
        if (!Walkable(P)) P=Trail.IsEmpty()?Place:Trail.Last();
        Trail.Add(P);
    }
    Step({},false,0);
}
void FStreet::Step(FVector2D Axis,bool Sprint,double Dt)
{
    if (!Started || !Camera.IsValid()) return;
    Dt=FMath::Min(.066,Dt);
    Clock+=Dt;
    if (Dialog()||Map) Axis=FVector2D::ZeroVector;
    FVector2D Move=Axis.GetSafeNormal()*Dt*(Sprint?568.:322.);
    FVector2D Prev=Player;
    const int Count=FMath::Max(1,FMath::CeilToInt(Move.Size()/7));
    for (int I=0;I<Count;++I)
    {
        FVector2D Next=Player;
        Next.X+=Move.X/Count;
        if (Walkable(Next)) Player=Next;
        Next=Player;
        Next.Y+=Move.Y/Count;
        if (Walkable(Next)) Player=Next;
        while (FVector2D::Distance(Player,Trail[0])>=9.)
            Trail.Insert(Trail[0]+(Player-Trail[0]).GetSafeNormal()*9.,0);
        if (Trail.Num()>58) Trail.SetNum(58,EAllowShrinking::No);
    }
    const bool Walk=Prev!=Player;
    int Joined=Sheet->P.ChapterStep>=2?3:Sheet->P.ChapterStep==1?1:0;
    for (int I=0;I<People.Num();++I)
    {
        auto& W=*People[I];
        FVector2D At=W.Pos;
        if (I==0) At=Player;
        else if (I<=Joined) At=Trail[I*14];
        else if (I==14) At=FVector2D(-220,8478+FMath::Sin(Clock*.39)*533.);
        const FVector2D Delta=At-W.Pos;
        const bool Moving=(I<=Joined&&Walk)||(I==14);
        W.Update(At,Moving&&!Delta.IsNearlyZero()?FaceMove(Delta):W.Facing,Moving,Clock+I*.69);
    }
    Focus+=(Player-Focus)*(1.-FMath::Exp(-9.*Dt));
    if (int I=Room())
    {
        Camera->GetCameraComponent()->SetFieldOfView(45.f);
        Camera->SetActorLocationAndRotation({-2300+Focus.X*.21,Rooms[I]+(Focus.Y-Rooms[I])*.42,1182.},
                                             FRotator(-21.75,0.,0.));
        return;
    }
    const float Land=FMath::SmoothStep(3010.f,5360.f,float(Focus.Y));
    float Square=1-FMath::SmoothStep(393.f,1585.f,float(FMath::Abs(Focus.Y-9610)));
    float Church=1-FMath::SmoothStep(315.f,1375.f,float(FMath::Abs(Focus.Y-13747)));
    Camera->GetCameraComponent()->SetFieldOfView(47.5f+Land*2.5f+Square*2.5f+Church*5.f);
    Camera->SetActorLocationAndRotation({-2940+Focus.X*.75-Land*118.,Focus.Y,1230+Land*183.},
                                         FRotator(-13.48-4.51*Land+Square*1.6+Church*3.51,0.,0.));
}
FString FStreet::District() const
{
    if (Room()) return HouseNames[Room()];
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
    Sheet->P.North=Player.X;
    Sheet->P.East=Player.Y;
    SaveFailed=!Sheet->Save();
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
        if (Line+1<Lines.Num()) {++Line;return;}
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
    auto Say=[this](FString Who,FString What){Lines.Add({Who,What});};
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
            Say(Host().Label,Aside[Room()]);return;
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
                Say(TEXT("The guide"),TEXT("You answered the notice? Let me see your hands."));
                Say(P.Name,TEXT("Good enough to carry a crate. Is that all you need?"));
                Say(TEXT("The guide"),TEXT("I was hoping they’d be steady. There’s a man pasting up a warrant outside Customs. Read it before you decide to come with me."));
                break;
            case 1:
                Say(TEXT("House Adams"),TEXT("Three rewards. Payable separately. A man in a black wool cloak. A girl with a brass comb. A boy with a burn on his sleeve."));
                Say(TEXT("Boy"),TEXT("You were supposed to be here before they lit the lamps."));
                Say(TEXT("The guide"),TEXT("How do you know who I am?"));
                Say(TEXT("Boy"),TEXT("They put you in the middle."));
                Say(TEXT("Girl"),TEXT("See the one in the captain’s coat? He came to our house. Don’t take us on that ship."));
                Say(TEXT("The guide"),TEXT("Their mother wants them safe in Atlanta. There’s a train from Nashville. First we have to get past the watch."));
                Say(TEXT("Girl"),TEXT("The sailmaker knows Mama. Or we can slip across in the empty cargo boat while you keep the watch busy."));
                Choosing=true;
                break;
            case 2:
                if (P.ByBoat)
                {
                    Say(P.Name,TEXT("You’ve charged the same cargo twice. Show me which line in that book is mine."));
                    Say(TEXT("Wharf watch"),TEXT("Stand there. Keep your finger on the page. I’ll fetch the clerk."));
                    Say(TEXT("The guide"),TEXT("That bought us a crossing. The boatman put us ashore by the fish stalls. Look for the Crown and Anchor."));
                }
                else
                {
                    Say(TEXT("Sailmaker"),TEXT("Up the stairs, quick. There’s a bolt of uncut sailcloth hanging over the far door. It opens onto Market Row."));
                    Say(TEXT("Girl"),TEXT("There’s a man watching your shop now. Tell your son to come home the long way."));
                    Say(TEXT("Sailmaker"),TEXT("I will. Wait for the next bell, then ask for the innkeeper at the Crown and Anchor."));
                }
                break;
            case 3:
                Say(TEXT("Innkeeper"),P.ByBoat?TEXT("The clerk is still adding up your bill. I’ve never seen him work so hard."):TEXT("The sailmaker’s boy came through the kitchen. His mother sends her thanks."));
                Say(TEXT("Innkeeper"),TEXT("House Adams has closed the road to wagons without a freight pass. The printer beyond the Town House owes me a favor."));
                Say(TEXT("The guide"),TEXT("I’ll keep the children close. Walk past the well and look for a red sign."));
                break;
            case 4:
                Say(TEXT("Printer"),TEXT("Two bolts of cloth, one chest of nails. Good. That much is true. Whose name goes at the bottom?"));
                Say(TEXT("The guide"),TEXT("If they trace the load, they’ll come looking for whoever signs."));
                Say(TEXT("Printer"),TEXT("I can use the guild’s mark. Every trader in that book will have questions to answer. Or I can set your name in type."));
                Choosing=true;
                break;
            case 5:
                Say(TEXT("Coachman"),P.UsedOwnName?P.Name+TEXT(". Someone at that gate is going to remember you. Put the papers on the seat."):TEXT("The guild’s mark. That’ll get us through the gates. I’ll send the traders a warning."));
                Say(TEXT("Girl"),TEXT("That fishmonger’s going back to the harbor. Can he tell Mama we made it?"));
                Say(TEXT("The guide"),TEXT("Here. Write it on the back of this."));
                Say(TEXT("Girl"),TEXT("She’ll believe him."));
                Say(TEXT("The guide"),TEXT("Let her see your handwriting anyway."));
                Say(TEXT("Long Wharf"),TEXT("Her brother adds a crooked little boat below her name. She starts to straighten its mast, then folds the paper. The wagon is ready."));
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
    for (int I=0;I<Stops.Num();++I) if (Stops[I].Label==Target.Label) Say(Target.Label,Local[I]);
}
}
