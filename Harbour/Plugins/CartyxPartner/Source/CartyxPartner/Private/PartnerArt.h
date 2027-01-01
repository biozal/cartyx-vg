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
    bool LoadTitleTrio(const FString& Path,int Columns=8);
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
    static bool Cast(FPicture& Picture,int Index,int Shift,FPicture* Low=nullptr);
    static bool DockLooks(const TCHAR* Key,int Count,FPicture& Standard,FPicture& Detailed,TArray<int>& Crowns);
};
// The class art is independent of complexion. The optional material
// map stores lighting only where skin is visible through this outfit.
struct FClassGarment
{
    FImage Art,Exposure;
    TArray<uint8> Materials;
    bool Load(const FString& Cut);
};
struct FArt
{
    static constexpr int FaceCount=15,HairStart=FaceCount,BeardStart=HairStart+25,MaxBeardChoices=48,IconRows=(BeardStart+MaxBeardChoices+3)/4;
    static constexpr int PlayerWorldRows=17,PlayerWalkOdd=28,PlayerRunOdd=40,PlayerSit=52,PlayerPreviewRows=6;
    static constexpr int TitleCrewCount=7;
    FPicture Dock,Companion[3],Sprite;
    FPicture TitleWordmark,TitleCrew[TitleCrewCount];
    FPicture Ep3CastleBackdrop,Ep3Bats;
    bool HasEp1TitleArt=false,HasEp3TitleArt=false;
    FAtlas Body,Head;
    FClassGarment ClassKit;
    FImage Heads,Kit,MidKit,SitKit,HairLayer,RearHair,Lining,RearFill,Horns,RearHorns,Bare,FrontBare,FrontHair,FrontBeards,Whiskers,ExtraWhiskers;
    FImage StudyRear,StudyBody,StudyTrims;
    int CachedTrims=-1;
    FString CachedStudy;
    FString CachedClass;
    bool Accessories=false;
    int CachedHair=-1,CachedWhiskers=-1,CachedExtra=-1;
    FPicture Portraits;
    int CachedKit=-1,CachedHeads=-1;
    static bool CheckHeadFits(FSheet Sheet);
    static bool CheckWardrobe(FSheet Sheet);
    bool Tailor(const FSheet& Sheet,int Facing,bool World,FImage* Proof=nullptr);
    bool Compose(const FSheet& Sheet,int32 Facing,bool World=false);
};
}
