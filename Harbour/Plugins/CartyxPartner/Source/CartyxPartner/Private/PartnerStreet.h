#pragma once
#include "PartnerArt.h"
#include "Camera/CameraActor.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Crew
{
struct FWalker
{
    TWeakObjectPtr<AStaticMeshActor> Body,Shadow;
    TWeakObjectPtr<UMaterialInstanceDynamic> Material;
    TStrongObjectPtr<UTexture2D> Strips[8];
    FVector2D Pos=FVector2D::ZeroVector;
    double Phase=0;
    int Costume=-1;
    float Width=272;
    double StartY=0,EndY=0,Pace=0,Rest=0,Delay=0;
    int Heading=1;
    bool OnDeck=false;
    bool Roaming() const {return Pace>0;}
    float Height=272,DepthOffset=0;
    int Facing=0, LastFrame=-1;
    void Update(FVector2D Where,int Direction,bool Moving,bool Running,double Time);
};
struct FLine
{
    FString Speaker,Text;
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
    TArray<FLine> Lines;
    int32 Line=0, Pending=-1;
    bool Choosing=false,Map=false,SaveFailed=false,Started=false;
    double Clock=0;
    FVector2D Player,Focus;
    FSheet* Sheet=nullptr;
    bool Start(UWorld* World,FSheet& Source);
    void Step(FVector2D Axis,bool Sprint,double Dt);
    void Jump(FVector2D Place);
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
    bool CanStand(FVector2D P,int Index=0) const;
    FVector2D ClearPlace(FVector2D Place) const;
    void MoveResidents(double Dt);
};
}
