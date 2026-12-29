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
    TArray<int32> Offsets,Pieces;
    bool Load(const FString& Path,bool Outfit);
    bool Pixel(const TArray<int32>& Layout,int32 Part,int32 Row,int32 X,int32 Y,FColor& Out) const;
};
struct FArt
{
    FPicture Dock,Guide,Sprite;
    FAtlas Body,Head;
    bool Compose(const FSheet& Sheet,int32 Facing);
};
}
