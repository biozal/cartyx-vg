#include "PartnerArt.h"
#include "ImageUtils.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"

namespace Crew
{
static bool Decode(const FString& Path,FImage& Image)
{
    if (!FImageUtils::LoadImage(*Resource(Path),Image)) return false;
    Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    return true;
}
void FPicture::Upload(const FImage& Image)
{
    Texture.Reset(UTexture2D::CreateTransient(Image.SizeX,Image.SizeY,PF_B8G8R8A8,NAME_None,Image.RawData));
    Texture->Filter=TF_Nearest;
    Texture->NeverStream=true;
    Texture->SRGB=true;
    Texture->UpdateResource();
    Brush.SetResourceObject(Texture.Get());
    Brush.DrawAs=ESlateBrushDrawType::Image;
    Brush.ImageSize=FVector2f(Image.SizeX,Image.SizeY);
}
bool FPicture::Load(const FString& Path)
{
    FImage Image;
    if (!Decode(Path,Image)) return false;
    Upload(Image);
    return true;
}
bool FAtlas::Load(const FString& Path,bool Outfit)
{
    if (File==Path) return true;
    File.Empty();
    if (!Decode(Path+TEXT(".png"),Indices) || !Decode(Path+TEXT("_palette.png"),Palette)) return false;
    if (Outfit)
    {
        FString Text;
        TSharedPtr<FJsonObject> Doc;
        if (!FFileHelper::LoadFileToString(Text,*Resource(Path+TEXT(".json"))) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Doc)) return false;
        Pieces.Reset();
        Offsets.Reset();
        for (const auto& N:Doc->GetArrayField(TEXT("pieces"))) Pieces.Add(int32(N->AsNumber()));
        for (const auto& N:Doc->GetArrayField(TEXT("head_offsets"))) Offsets.Add(int32(N->AsNumber()));
        if (Pieces.Num()!=8*30*6 || Offsets.Num()!=8*30*2 || Doc->GetIntegerField(TEXT("cell"))!=136) return false;
    }
    File=Path;
    return true;
}
bool FAtlas::Pixel(const TArray<int32>& Layout,int32 Part,int32 Row,int32 X,int32 Y,FColor& Out) const
{
    if (Part<0 || !Layout.IsValidIndex(Part*6+5)) return false;
    const int32* R=Layout.GetData()+Part*6;
    X-=R[4]; Y-=R[5];
    if (X<0||Y<0||X>=R[2]||Y>=R[3]) return false;
    int32 I=(Y+R[1])*Indices.SizeX+X+R[0];
    if (!Indices.AsBGRA8().IsValidIndex(I)) return false;
    const int32 Color=Indices.AsBGRA8()[I].R;
    if (!Color || Color>=Palette.SizeX || Row<0 || Row>=Palette.SizeY) return false;
    Out=Palette.AsBGRA8()[Row*Palette.SizeX+Color];
    return true;
}

static float Luma(FLinearColor C){return .30f*C.R+.59f*C.G+.11f*C.B;}
static FLinearColor Tint(float Light,FLinearColor Dye,float Base,FLinearColor Shadow)
{
    const float Shade=Light/Base, T=FMath::Min(Shade,1.f), V=Luma(Dye);
    return Dye*FMath::Lerp(Shadow,FLinearColor::White,T)*T+
        FMath::Lerp(Dye,FLinearColor(V,V,V),.30f)*(.9f*FMath::Clamp(Shade-1,0.f,.5f));
}

// The source sheets use a local palette for each part. Alpha in the palette
// encodes the material and overlap rules, not the final opacity.
bool FArt::Compose(const FSheet& Sheet,int32 Facing)
{
    const auto& L=Sheet.P.Look;
    const auto& Meta=Sheet.Heads();
    const FString Root=TEXT("People")/L.Sex;
    if (!Head.Load(Root/TEXT("heads"),false) || !Body.Load(Root/L.Frame/Sheet.P.CharacterClass,true)) return false;
    const int32 Face=Meta.Parts.Find(TEXT("faces/")+Sheet.P.Species+TEXT("_")+L.Face);
    const int32 Hair=Meta.Parts.Find(TEXT("hair/")+L.Hair);
    const int32 Beard=Meta.Parts.Find(TEXT("beards/")+L.Beard);
    if (Face<0) return false;
    auto Dye=[](const FString& Code){return FLinearColor::FromSRGBColor(FColor::FromHex(Code));};
    const auto Skin=Dye(L.Skin),Locks=Dye(L.HairColor),Eyes=Dye(L.EyeColor),Cloth=Dye(L.Cloth);
    const float SX=Sheet.Kind().Shape[0],SY=Sheet.Kind().Shape[1];
    constexpr int32 Cell=136;
    FImage Strip(Cell*8,Cell*2,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FMemory::Memzero(Strip.RawData.GetData(),Strip.RawData.Num());
    for (int32 Frame=0;Frame<16;++Frame)
    {
        // 8 idle, 8 running, 8 jumping and 6 striking frames per direction.
        const int32 Pose=Facing*30+Frame;
        const int32 DX=FMath::RoundToInt(Body.Offsets[Pose*2]*SX);
        const int32 DY=FMath::RoundToInt(Body.Offsets[Pose*2+1]*SY+65*(1-SY));
        for (int32 Y=0;Y<Cell;++Y)
        for (int32 X=0;X<Cell;++X)
        {
            FColor C(0,0,0,0),Top;
            bool Solid=Body.Pixel(Body.Pieces,Pose,Facing,FMath::FloorToInt(68+(X+.5f-68)/SX),FMath::FloorToInt(114+(Y+.5f-114)/SY),C);
            const uint8 Flags=C.A;
            C.A&=63;
            auto Layer=[&](int32 Row){return Row>=0 && Head.Pixel(Meta.Pieces,Row*8+Facing,Row,X-DX,Y-DY,Top);};
            bool Exposed=false;
            if (!(Flags&128) && Layer(Face))
            {
                Exposed=(Top.A&128)!=0;
                C=Top; C.A&=127; Solid=true;
            }
            if (!(Flags&64) && Layer(Beard)) { C=Top; Solid=true; }
            if (!(Flags&64) && !Exposed && Layer(Hair)) { C=Top; C.A=4; Solid=true; }
            if (!Solid) continue;
            auto Ink=FLinearColor::FromSRGBColor(C);
            const float V=Luma(Ink);
            switch (C.A)
            {
                case 1: case 3: Ink=Tint(V,Skin,C.A==1?.56f:.33f,{.92f,.72f,.74f}); break;
                case 2: Ink=Tint(V,Cloth,.115f,{.80f,.76f,.90f}); break;
                case 4: Ink=Tint(V,Locks,.66f,{.80f,.78f,.95f}); break;
                case 5: Ink=Eyes*FMath::Min(.55f+V*1.6f,1.5f); break;
                case 6: Ink=Skin*FLinearColor(.4f,.4f,.5f)*FMath::Min(.5f+V,1.2f); break;
            }
            Ink.A=1;
            Strip.AsBGRA8()[(Y+Cell*(Frame/8))*Strip.SizeX+X+Cell*(Frame%8)]=Ink.ToFColorSRGB();
        }
    }
    Sprite.Upload(Strip);
    return true;
}
}
