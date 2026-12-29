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
    FVector2D Pos;
    float Height=272,DepthOffset=0;
    int Facing=0, LastFrame=-1;
    void Update(FVector2D Where,int Direction,bool Moving,double Time);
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
    static bool Walkable(FVector2D P);
};
}
