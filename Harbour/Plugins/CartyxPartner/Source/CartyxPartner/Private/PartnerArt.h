#pragma once
#include "PartnerSheet.h"
#include "ImageCore.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateImageBrush.h"

namespace Crew
{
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
    bool Load();
    void Dress(FPicture& Picture,int Cell,int HueShift,bool Roams) const;
};
struct FArt
{
    FPicture Dock,Guide,Sprite;
    FAtlas Body,Head;
    bool Compose(const FSheet& Sheet,int32 Facing,bool World=false);
};
}
