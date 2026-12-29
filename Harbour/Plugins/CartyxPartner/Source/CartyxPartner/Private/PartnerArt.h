#pragma once
#include "PartnerSheet.h"
#include "ImageCore.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateImageBrush.h"

namespace Crew
{
bool Decode(const FString& Path,FImage& Image);
struct FPicture
{
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;
    void Upload(const FImage& Image);
    bool Load(const FString& Path);
};
struct FAtlas
{
    FString File;
    FImage Indices,Palette;
    TArray<int32> Offsets,Pieces,Hands;
    bool Load(const FString& Path,bool Outfit);
    bool Pixel(const TArray<int32>& Layout,int32 Part,int32 Row,int32 X,int32 Y,FColor& Out,uint8& Normal) const;
};
// One complete left/right cycle, in world centimetres. Preview and play share this clock.
struct FGait
{
    static constexpr double Walk=248.,Run=644.;
    static double Cycle(bool Running,float Scale) {return (Running?320.:152.)*FMath::Clamp(Scale,.80f,1.12f);}
    static int Frame(double Phase,bool Running) {return (Running?16:8)+(int(Phase*8)&7);}
};
struct FNeighbors
{
    FImage Atlas,CrewSheet,WharfWalk,TownWalk,DeckWork;
    FImage Children[2],Runs[2],Freight,SailorSteps,Trades[3];
    bool Load();
    static bool DockLooks(const TCHAR* Key,int Count,FPicture& Standard,FPicture& Detailed,TArray<int>& Crowns);
    void Dress(FPicture& Picture,int Cell,int HueShift,bool Roams,int& WorkRow,int Density=1) const;
};
struct FArt
{
    FPicture Dock,Guide,Sprite;
    FAtlas Body,Head;
    FImage Heads,Kit,Sprint;
    FPicture Portraits;
    int CachedKit=-1,CachedHeads=-1;
    bool Tailor(const FSheet& Sheet,int Facing,bool World);
    bool Compose(const FSheet& Sheet,int32 Facing,bool World=false);
};
}
