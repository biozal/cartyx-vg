#pragma once
#include "PartnerArt.h"
#include "PartnerSky.h"
#include "Camera/CameraActor.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Crew
{
// An actor owns its own repeating script. Coordinates are foot positions,
// including the height of a moving deck. Interaction anchors never move.
enum class EAct { Walk, Run, Work, Look, Talk, Lift, Lower };
enum class ESeatState : uint8 { Standing, Approaching, SittingDown, Seated, StandingUp };
enum class ESeatKind : uint8 { Chair, Bench, Pew };
enum class ESeatStyle : uint8 { ThreeQuarter, Side, Front, Rear };
struct FSeat
{
    FString Label;
    int Room=0;
    FVector2D Pos=FVector2D::ZeroVector;
    FVector2D Approach=FVector2D::ZeroVector;
    int Facing=2;
    ESeatKind Kind=ESeatKind::Chair;
    ESeatStyle Style=ESeatStyle::ThreeQuarter;
    int Occupant=-1;
};
struct FCue
{
    EAct Act;
    FVector Destination;
    double Seconds;
    int Other=0;
    const TCHAR* Line=nullptr;
    const TCHAR* Reply=nullptr;
};
struct FWalker
{
    TWeakObjectPtr<AStaticMeshActor> Body,Shadow;
    TWeakObjectPtr<UMaterialInstanceDynamic> Material;
    TStrongObjectPtr<UTexture2D> Strips[8];
    FVector2D Pos=FVector2D::ZeroVector;
    double Phase=0;
    int Costume=-1;
    int ResidentIndex=-1;
    static constexpr int ReviewWoman=23,ReviewMan=24,ReviewSeller=25,ReviewCooper=26,Guide=27;
    bool ReviewPose() const {return Costume>=ReviewWoman&&Costume<=ReviewCooper;}
    bool ReviewResident() const {return Costume==ReviewSeller||Costume==ReviewCooper;}
    float Width=272;
    TArray<FCue> Script;
    TArray<FVector2D> Detour;
    double NextSearch=0;
    double Elapsed=0,Blocked=0,Delay=0,Speed=0,HeightAtFeet=0;
    int Cue=0,Pose=-1,Visits=0;
    bool OnDeck=false,CanBoard=false,Carrying=false,Flipped=false;
    bool Roaming() const {return Speed>0;}
    bool HasGaits() const {return Costume>=20;}
    bool CanSit() const {return Costume==22||Costume==Guide||Costume==20||Costume==21;}
    ESeatState SeatState=ESeatState::Standing;
    int SeatIndex=-1;
    double SeatTimer=0;
    FVector2D SeatStartPos=FVector2D::ZeroVector;
    TArray<FVector2D> SeatPath;
    float Height=272,DepthOffset=0,StrideScale=1;
    int Facing=0, LastFrame=-1, Breath=0;
    float LastCamYaw=-999.f;
    void Update(FVector2D Where,int Direction,bool Moving,bool Running,double Time,int CastShift=0,float CamYawDeg=0.f);
    int SitBaseFrame() const;
};
struct FLine
{
    FString Speaker,Text;
    int Actor=-1; // Distinguish narrators, the player and companions with the same name.
};
struct FStop
{
    FString Label;
    FVector2D Pos;
    float Radius=255;
    bool Near(FVector2D Player) const {return FVector2D::Distance(Pos,Player)<=Radius;}
};
struct FStreet
{
    TWeakObjectPtr<ACameraActor> Camera;
    TArray<TUniquePtr<FWalker>> People;
    TArray<FVector2D> Trail;
    TArray<FSeat> Seats;
    bool ChurchSceneActive=false,ChurchSceneDone=false;
    double ChurchSceneTime=0;
    TArray<FLine> Lines;
    int32 Line=0, Pending=-1;
    bool Choosing=false,Map=false,SaveFailed=false,Started=false;
    bool DockPreview=false,FineDetail=true,InspectFit=false,OriginalResidents=false,OriginalHead=false;
    int FitBuild=1,ResidentFace=0,ResidentDye=0;
    void RefreshDock();
    void ToggleDensity() {FineDetail=!FineDetail;RefreshDock();}
    void ToggleResidents() {OriginalResidents=!OriginalResidents;RefreshDock();}
    void ToggleHead() {OriginalHead=!OriginalHead;RefreshDock();}
    void NextResidentFace() {OriginalResidents=false;ResidentFace=(ResidentFace+1)%4;RefreshDock();}
    void NextResidentDye() {OriginalResidents=false;ResidentDye=(ResidentDye+1)%4;RefreshDock();}
    double Clock=0,LineStart=0;
    int CastShift=0,GuardPreview=0;
    int LineActor() const {return Dialog()?Lines[Line].Actor:-1;}
    int DialogueTile(int Actor) const;
    FSkyState Sky;
    FVector2D Player,Focus;
    // 360-degree orbit + pitch + zoom + smart auto-follow camera for turning Boston streets
    float CamYaw=0.f,TargetCamYaw=0.f;
    float CamPitchOffset=0.f,TargetCamPitchOffset=0.f;
    float CamZoom=1.f,TargetCamZoom=1.f;
    double ManualCamUntil=-100.;
    bool AutoCamera=false;
    void OrbitCamera(float DeltaYawDeg,float DeltaPitchDeg);
    void ZoomCamera(float DeltaZoom);
    void ResetCamera();
    FSheet* Sheet=nullptr;
    bool Start(UWorld* World,FSheet& Source);
    void Stop(UWorld* World);
    void Step(FVector2D Axis,bool Sprint,double Dt);
    void Jump(FVector2D Place);
    bool ChangeOutfit();
    void Act(int Choice=0);
    void Cancel();
    bool Save();
    int Room() const;
    void Leave();
    void Inspect();
    FStop Host() const;
    bool Dialog() const {return Lines.IsValidIndex(Line);}
    FStop Goal() const;
    FStop Nearby() const;
    FString District() const;
    int Joined() const {return Sheet->P.ChapterStep>=2?3:Sheet->P.ChapterStep==1?1:0;}
    static bool Walkable(FVector2D P);
    static double PersonalSpace(const FWalker& A,const FWalker& B);
    bool ClearGround(FVector2D P,int Index) const;
    bool WalkResident(int Index,double Dt,FVector2D& Next,int& Facing);
    bool CanStand(FVector2D P,int Index=0) const;
    FVector2D ClearPlace(FVector2D Place) const;
    void DirectResidents();
    void MoveResidents(double Dt);
    void InitSeats();
    int NearestFreeSeat(FVector2D At,int InRoom,float MaxDist=210.f) const;
    bool BeginSit(int ActorIdx,int SeatIdx,const TArray<FVector2D>& Waypoints={});
    void BeginStand(int ActorIdx);
    void ClearAllSeats();
    void StartChurchPewScene();
    void StepSeatedActor(int ActorIdx,double Dt);
    TWeakObjectPtr<AStaticMeshActor> PierBox,ShipBox;
    int FreightSide=0,Transfers=0,Exchanges=0;
    void Freight(int Side);
    struct FConversation
    {
        int A=0,B=0;
        const TCHAR *Question=nullptr,*Answer=nullptr;
        double Begin=-20;
    } Chat;
    bool Talking(int I) const {return Clock-Chat.Begin<4.75&&(I==Chat.A||I==Chat.B);}
    int Speaker() const {return Clock-Chat.Begin<2.32?Chat.A:Chat.B;}
};
}
