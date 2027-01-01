#include "PartnerArt.h"
#include "PartnerMotion.inl"
#include "ImageUtils.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"

namespace Crew
{
bool Decode(const FString& Path,FImage& Image)
{
    FString File=Resource(Path);
    if (CastStudy()&&Path.StartsWith(TEXT("Quay/Boston/")))
    {
        const FString Preview=StudyFile(FPaths::GetCleanFilename(Path));
        if (FPaths::FileExists(Preview)) File=Preview;
    }
    if (!FImageUtils::LoadImage(*File,Image)) return false;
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
bool FPicture::LoadTitleTrio(const FString& Path,int Columns)
{
    FImage Image;
    if (!Decode(Path,Image)||Columns<=0||Image.SizeX%Columns!=0||Image.SizeY<=0) return false;
    const int CellW=Image.SizeX/Columns,CellH=Image.SizeY;
    auto Ink=Image.AsBGRA8();
    // Pack gentle 3D lighting normals for Figure.hlsl (alpha 0 = cutout, 136+NX*16+NY = lit opaque).
    for (int Y=0;Y<CellH;++Y)
    for (int X=0;X<Image.SizeX;++X)
    {
        auto& C=Ink[Y*Image.SizeX+X];
        if (C.A<128) {C.A=0; continue;}
        const float LocalU=float(X%CellW)/float(CellW);
        const float LocalV=float(Y)/float(CellH);
        // Three characters across the cell (Adam left, Sandra center, Joey right):
        // gently round horizontal normal within each figure and angle softly upward to catch moonlight.
        const float SubU=FMath::Frac(LocalU*3.f)-0.5f;
        const int NX=FMath::Clamp(FMath::RoundToInt(SubU*5.5f),-4,4);
        const int NY=FMath::Clamp(FMath::RoundToInt((0.52f-LocalV)*5.5f),-1,4);
        C.A=uint8(136+NX*16+NY);
    }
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
        Hands.Reset();
        for (const auto& N:Doc->GetArrayField(TEXT("hands"))) Hands.Add(int32(N->AsNumber()));
        for (const auto& N:Doc->GetArrayField(TEXT("pieces"))) Pieces.Add(int32(N->AsNumber()));
        for (const auto& N:Doc->GetArrayField(TEXT("head_offsets"))) Offsets.Add(int32(N->AsNumber()));
        if (Hands.Num()!=8*30*2 || Pieces.Num()!=8*30*6 || Offsets.Num()!=8*30*2 || Doc->GetIntegerField(TEXT("cell"))!=136) return false;
    }
    File=Path;
    return true;
}
bool FAtlas::Pixel(const TArray<int32>& Layout,int32 Part,int32 Row,int32 X,int32 Y,FColor& Out,uint8& Normal) const
{
    if (Part<0 || !Layout.IsValidIndex(Part*6+5)) return false;
    const int32* R=Layout.GetData()+Part*6;
    X-=R[4]; Y-=R[5];
    if (X<0||Y<0||X>=R[2]||Y>=R[3]) return false;
    int32 I=(Y+R[1])*Indices.SizeX+X+R[0];
    if (!Indices.AsBGRA8().IsValidIndex(I)) return false;
    const int32 Color=Indices.AsBGRA8()[I].R;
    if (!Color || Color>=Palette.SizeX || Row<0 || Row>=Palette.SizeY) return false;
    Normal=Indices.AsBGRA8()[I].A;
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

void WalkPoses(FImage& Strip,const FAtlas& Body,const FSheet& Sheet,int Facing,float SX,float SY,bool World);

// The source sheets use a local palette for each part. Alpha in the palette
// encodes the material and overlap rules, not the final opacity.
bool FArt::Compose(const FSheet& Sheet,int32 Facing,bool World)
{
    const auto& L=Sheet.P.Look;
    if (L.Boston) return Tailor(Sheet,Facing,World);
    const auto& Meta=Sheet.Heads();
    const FString Root=TEXT("People")/L.Sex;
    if (!Head.Load(Root/TEXT("heads"),false) || !Body.Load(Root/L.Frame/Sheet.P.CharacterClass,true)) return false;
    const int32 Face=Meta.Parts.Find(TEXT("faces/")+Sheet.P.Species+TEXT("_")+L.Face);
    const int32 Hair=Meta.Parts.Find(TEXT("hair/")+L.Hair);
    const int32 Beard=Meta.Parts.Find(TEXT("beards/")+L.Beard);
    if (Face<0) return false;
    auto Dye=[](const FString& Code){return FLinearColor::FromSRGBColor(FColor::FromHex(Code));};
    const auto Skin=Dye(L.Skin),Locks=Dye(L.HairColor),Eyes=Dye(L.EyeColor),Cloth=Dye(L.Cloth);
    const auto Custom=[&](const FString& Code){return Code.IsEmpty()?FLinearColor::Transparent:Dye(Code);};
    const auto Upper=Custom(L.UpperDye),Pants=Custom(L.PantsDye),Cloak=Custom(L.CloakDye),Belt=Custom(L.BeltDye);
    const float SX=Sheet.Kind().Shape[0],SY=Sheet.Kind().Shape[1];
    constexpr int32 Cell=136;
    FImage Strip(Cell*8,Cell*3,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FMemory::Memzero(Strip.RawData.GetData(),Strip.RawData.Num());
    for (int32 Frame=0;Frame<16;++Frame)
    {
        // 8 idle, 8 running, 8 jumping and 6 striking frames per direction.
        const int32 Pose=Facing*30+Frame;
        const int32 RowOffset=Frame<8?0:2*Cell;
        const int32 DX=FMath::RoundToInt(Body.Offsets[Pose*2]*SX);
        const int32 DY=FMath::RoundToInt(Body.Offsets[Pose*2+1]*SY+65*(1-SY));
        for (int32 Y=0;Y<Cell;++Y)
        for (int32 X=0;X<Cell;++X)
        {
            FColor C(0,0,0,0),Top;
            uint8 Normal=136;
            bool Solid=Body.Pixel(Body.Pieces,Pose,Facing,FMath::FloorToInt(68+(X+.5f-68)/SX),FMath::FloorToInt(114+(Y+.5f-114)/SY),C,Normal);
            const uint8 Flags=C.A;
            C.A&=63;
            auto Layer=[&](int32 Row){return Row>=0 && Head.Pixel(Meta.Pieces,Row*8+Facing,Row,X-DX,Y-DY,Top,Normal);};
            bool Exposed=false,OnBody=true;
            if (!(Flags&128) && Layer(Face))
            {
                Exposed=(Top.A&128)!=0;
                C=Top; C.A&=127; Solid=true;OnBody=false;
            }
            if (!(Flags&64) && Layer(Beard)) { C=Top; Solid=true; OnBody=false; }
            if (!(Flags&64) && !Exposed && Layer(Hair)) { C=Top; C.A=4; Solid=true; OnBody=false; }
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
            // Classic only tags skin and cloth. Register the remaining
            // pieces to the moving torso before deriving the walk strip.
            if(OnBody&&(C.A==0||C.A==2))
            {
                const float U=FMath::Abs((X-68-DX)/SX),Drop=(Y-65-DY)/SY;
                if(Drop>=-2&&Drop<34)
                {
                    const auto& Target=U>13||Drop<5?Cloak:Drop<15?Upper:Drop<19?Belt:Pants;
                    if(Target.A) Ink=Tint(FMath::Min(Drop<19?.20f:.16f,V),
                        Target,.115f,{.80f,.76f,.90f});
                }
            }
            Ink.A=1;
            FColor& Pixel=Strip.AsBGRA8()[(Y+RowOffset)*Strip.SizeX+X+Cell*(Frame%8)];
            Pixel=Ink.ToFColorSRGB();
            if (World) Pixel.A=Normal;
        }
    }
    WalkPoses(Strip,Body,Sheet,Facing,SX,SY,World);
    if (!World && FParse::Param(FCommandLine::Get(),TEXT("PartnerTest")))
        FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent")/FString::Printf(TEXT("Poses%d.png"),Facing)),Strip);
    Sprite.Upload(Strip);
    return true;
}
}

namespace Crew
{
// Atlas frames are already registered on the sole line in build-harbor.mjs.
// Keep the PNG alpha useful for the review page. Pack the lighting normals
// only at upload, after generating any comparison texture.
bool FNeighbors::Cast(FPicture& Picture,int Index,int Shift,FPicture* Low)
{
    FString Path;
    switch (Index)
    {
        case 1: Path=TEXT("guide"); break;
        case 2: Path=TEXT("joey"); break;
        case 3: Path=TEXT("sandra"); break;
        default: Path=FString::Printf(TEXT("cast-%d-%d"),Shift,Index); break;
    }
    FImage Fine;
    const int Rows=Index<4?Motion::CompanionRows:Motion::Cast[Shift][Index-4].Rows;
    if (!Decode(TEXT("Quay/Boston/")+Path+TEXT(".png"),Fine)||Fine.SizeX!=1088||
        Fine.SizeY!=272*Rows)
    {
        UE_LOG(LogTemp,Error,TEXT("Invalid Boston cast sheet %s"),*Path);
        return false;
    }
    auto Ink=Fine.AsBGRA8();
    for(int Y=0;Y<Fine.SizeY;++Y)
    for(int X=0;X<Fine.SizeX;++X)
    {
        auto& C=Ink[Y*Fine.SizeX+X];
        if(C.A<128){C.A=0;continue;}
        float U=(X%272)*.5f,V=(Y%272)*.5f;
        int NX=FMath::Clamp(FMath::RoundToInt((U-68.f)*5/(V<49?11.f:16.f)),-6,6);
        int NY=FMath::Clamp(FMath::RoundToInt(((V<49?38.f:62.f)-V)*.34f),-2,6);
        C.A=136+NX*16+NY;
    }
    if(Low)
    {
        FImage Coarse(Fine.SizeX/2,Fine.SizeY/2,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        auto Out=Coarse.AsBGRA8();
        for(int Y=0;Y<Coarse.SizeY;++Y)
        for(int X=0;X<Coarse.SizeX;++X)
            Out[Y*Coarse.SizeX+X]=Ink[2*(Y*Fine.SizeX+X)];
        Low->Upload(Coarse);
    }
    Picture.Upload(Fine);
    return true;
}

// Register each drawing at the supporting foot. The source isn't tightly
// grid-aligned, particularly the hats and the canted loads on the wharf.
struct FPoseRegion {int Center,Top,Foot,Left=0,Right=MAX_int32,Start=0;};
static void PaintPose(FImage& Strip,int Frame,const FImage& Sheet,FPoseRegion R,int HueShift,int Height=89,int Density=1)
{
    const float Step=float(R.Foot-R.Top)/(Height*Density);
    const int Cell=136*Density;
    for (int Y=(114-Height)*Density;Y<114*Density;++Y)
    for (int X=26*Density;X<110*Density;++X)
    {
        const int U=FMath::RoundToInt(R.Center+(X-68*Density)*Step);
        const int V=FMath::RoundToInt(R.Foot+(Y-114*Density)*Step);
        FLinearColor Ink(0,0,0,0);
        int Count=0;
        // Box filter in linear space. Preserve the ink contour at the cutout.
        for (int J=0;J<4;++J) for (int I=0;I<4;++I)
        {
            int SX=U+int((I+.5f)*Step/4),SY=V+int((J+.5f)*Step/4);
            if (SX<R.Left||SX>=R.Right||SX>=Sheet.SizeX||SY<R.Start||SY>=Sheet.SizeY) continue;
            auto C=Sheet.AsBGRA8()[SY*Sheet.SizeX+SX];
            if (C.A>=160) {Ink+=FLinearColor::FromSRGBColor(C);++Count;}
        }
        if (Count<7) continue;
        Ink/=float(Count);
        if (HueShift && Y>46*Density)
        {
            auto Dye=Ink.LinearRGBToHSV();
            // Preserve skin, brass, unbleached linen and leather.
            if (Dye.G>.16f && (Dye.R>58.f || Dye.R<6.f))
            {
                Dye.R=FMath::Fmod(Dye.R+HueShift+360.f,360.f);
                Ink=Dye.HSVToLinearRGB();
            }
        }
        auto& Pixel=Strip.AsBGRA8()[(Y+Cell*(Frame/4))*Strip.SizeX+Cell*(Frame%4)+X];
        Pixel=Ink.ToFColorSRGB();
        const float ULocal=float(X)/Density,VLocal=float(Y)/Density;
        float Radius=VLocal<49?11.f:16.f;
        int NX=FMath::Clamp(FMath::RoundToInt((ULocal-68)*5/Radius),-6,6);
        int NY=FMath::Clamp(FMath::RoundToInt((VLocal<49?38-VLocal:62-VLocal)*.34f),-2,6);
        Pixel.A=136+NX*16+NY;
    }
}

// Single facing review poses. Player columns select builds. Resident
// columns select faces, and each row is a different workwear palette.
// Sample both densities directly from the same source at the same foot anchor.
bool FNeighbors::DockLooks(const TCHAR* Key,int Count,FPicture& Matched,FPicture& Detailed,TArray<int>& Crowns)
{
    const int Columns=FMath::Min(4,Count),Rows=(Count+3)/4;
    FImage Standard(136*Columns,136*Rows,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FImage Fine(272*Columns,272*Rows,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FMemory::Memzero(Standard.RawData.GetData(),Standard.RawData.Num());
    FMemory::Memzero(Fine.RawData.GetData(),Fine.RawData.Num());
    for (int I=0;I<Count;++I)
    {
        const FString Path=FPaths::ProjectSavedDir()/TEXT("DockFit")/FString::Printf(TEXT("%s-%d.png"),Key,I);
        FImage Src;
        if (!FImageUtils::LoadImage(*Path,Src)||Src.SizeX!=584||Src.SizeY!=816) return false;
        Src.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        constexpr int Sole=784;
        // Use the same sampling bounds for both head sizes. Measuring the
        // smaller crown again would enlarge and resample the entire outfit.
        if (!Crowns.IsValidIndex(I))
        {
            int Top=0;
            for (;Top<Sole;++Top)
            {
                int Opaque=0;
                for (int X=0;X<Src.SizeX;++X) Opaque+=Src.AsBGRA8()[Top*Src.SizeX+X].A>=160;
                if (Opaque>=8) break;
            }
            if (Top>=Sole) return false;
            Crowns.Add(Top);
        }
        const FPoseRegion Area{Src.SizeX/2,Crowns[I],Sole};
        PaintPose(Standard,I,Src,Area,0);
        PaintPose(Fine,I,Src,Area,0,89,2);
    }
    Matched.Upload(Standard);
    Detailed.Upload(Fine);
    return true;
}

}
