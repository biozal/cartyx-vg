#include "PartnerArt.h"
#include "ImageUtils.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"

namespace Crew
{
bool Decode(const FString& Path,FImage& Image)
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
bool FNeighbors::Load()
{
    auto Sheet=[](const TCHAR* File,FImage& Image,int W,int H)
    {
        return Decode(File,Image)&&Image.SizeX==W&&Image.SizeY==H;
    };
    return Sheet(TEXT("BostonNeighbors.png"),Atlas,1448,1086) &&
        Sheet(TEXT("WharfCrew.png"),CrewSheet,1774,887) &&
        Sheet(TEXT("WharfWalk.png"),WharfWalk,1448,1086) &&
        Sheet(TEXT("TownWalk.png"),TownWalk,1448,1086) &&
        Sheet(TEXT("DeckWork.png"),DeckWork,1254,1254) &&
        Decode(TEXT("Joey.png"),Children[0]) && Decode(TEXT("Sandra.png"),Children[1]) &&
        Decode(TEXT("JoeyRun.png"),Runs[0]) && Decode(TEXT("SandraRun.png"),Runs[1]) &&
        Decode(TEXT("Freight.png"),Freight) && Decode(TEXT("SailorSteps.png"),SailorSteps) &&
        Decode(TEXT("Trades0.png"),Trades[0]) && Decode(TEXT("Trades1.png"),Trades[1]) &&
        Decode(TEXT("Trades2.png"),Trades[2]);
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

// Keep each row in register. Do not stretch a crouch into a standing pose.
static void GridPose(FImage& Card,int Frame,const FImage& Art,int Row,int Col,int Rows,int Hue,bool Fixed=false)
{
    int L=Col*Art.SizeX/4,R=(Col+1)*Art.SizeX/4;
    int T=Row*Art.SizeY/Rows,B=(Row+1)*Art.SizeY/Rows;
    // The crate crosses the nominal grid line during the lift.
    if (Art.SizeX==1230&&Art.SizeY==1278)
    {
        static constexpr int Cuts[]={0,307,626,952,1278};
        T=Cuts[Row];B=Cuts[Row+1];
    }
    if (Rows==3&&Row>0)
    {
        const int Cut=Art.SizeX==1199?845:860;
        if (Row==1) B=Cut; else T=Cut;
    }
    int First=B,Last=T;
    for (int Y=T;Y<B;++Y)
    {
        int N=0;
        for (int X=L;X<R;++X) N+=Art.AsBGRA8()[Y*Art.SizeX+X].A>=160;
        if (N>8) {First=FMath::Min(Y,First);Last=Y+1;}
    }
    if (Last<=First) return;
    if (Fixed) First=Last-FMath::RoundToInt((B-T)*.97);
    PaintPose(Card,Frame,Art,{(L+R)/2,First,Last,L,R,T},Hue,Fixed||(Row==0&&Rows==4)?89:Col%2?90:87,Card.SizeX/(136*4));
}

void FNeighbors::Dress(FPicture& Picture,int Cell,int HueShift,bool Roams,int& WorkRow,int Density) const
{
    static constexpr int Centers[]={201,549,900,1240,203,549,901,1250,194,547,895,1243,230,656,1103,1535};
    static constexpr int Top[]={3,364,725,4},Bottom[]={357,718,1086,437};
    static constexpr FPoseRegion Tasks[][4]={
        {{166,3,313},{480,4,313},{793,4,313},{1104,4,313}},
        {{168,316,626},{481,316,626},{794,316,626},{1108,316,626}},
        {{167,627,939},{481,627,939},{794,627,939},{1106,627,939}},
        {{144,941,1254},{457,941,1254},{771,941,1254},{1084,941,1254}}};
    static constexpr FPoseRegion Steps[][4]={
        {{195,4,338},{539,4,342},{900,4,338},{1254,4,339}},
        {{175,371,701},{522,371,707},{888,371,702},{1230,371,705}},
        {{185,729,1076},{546,729,1079},{901,729,1075},{1254,729,1078}},
        {{211,7,345},{556,7,351},{918,7,345},{1263,7,349}},
        {{207,367,712},{554,367,714},{914,367,712},{1264,367,714}},
        {{211,729,1073},{560,729,1075},{920,729,1073},{1268,729,1075}}};
    int Job=Cell<=8?Cell:Cell==10?9:Cell==15?10:-1;
    WorkRow=Job>=0?(Roams?2:1):Cell>=16&&Cell<20?0:-1;
    const int Rows=Cell>=20?7:Cell==12?6:FMath::Max(WorkRow+1,Roams?2:1);
    const int Side=136*Density;
    FImage Card(Side*4,Side*Rows,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FMemory::Memzero(Card.RawData.GetData(),Card.RawData.Num());
    if (Cell>=20)
    {
        for (int I=0;I<16;++I) GridPose(Card,I,Children[Cell-20],I/4,I%4,4,0);
        for (int I=0;I<12;++I) GridPose(Card,16+I,Runs[Cell-20],I/4,I%4,3,0);
    }
    else if (Cell>=16)
    {
        for (int I=0;I<4;++I)
        {
            PaintPose(Card,I,DeckWork,Tasks[Cell-16][I],HueShift,89,Density);
            if (Roams) GridPose(Card,4+I,SailorSteps,Cell-16,I,4,HueShift);
        }
    }
    else
    {
        PaintPose(Card,0,Cell>=12?CrewSheet:Atlas,{Centers[Cell],Top[Cell/4],Bottom[Cell/4]},HueShift,89,Density);
        // Pixel holds for a quiet breath and a blink. Keep feet anchored,
        // move shoulders by one pixel and close the eyelids independently.
        static constexpr int Eyes[][3]={
            {66,73,39},{70,76,39},{69,74,40},{67,73,39},
            {65,72,40},{68,74,40},{67,73,38},{66,72,38},
            {70,75,38},{68,74,41},{67,73,38},{66,72,40},
            {65,69,35},{57,62,40},{68,74,40},{65,70,36}};
        auto Ink=Card.AsBGRA8();
        for (int I=1;I<4;++I)
        for (int Y=22*Density;Y<114*Density;++Y)
        for (int X=26*Density;X<110*Density;++X)
        {
            int V=Y+Density*int((I&1)&&Y<69*Density);
            FColor C=Ink[V*Card.SizeX+X];
            const int EyeY=Eyes[Cell][2];
            if (I>=2 && C.A && FMath::Abs(V/Density-EyeY)<=1 &&
                (FMath::Abs(X/Density-Eyes[Cell][0])<=1||FMath::Abs(X/Density-Eyes[Cell][1])<=1))
            {
                FColor Cheek=Ink[(EyeY+2)*Density*Card.SizeX+X];
                if (Cheek.A) C=V/Density==EyeY+1?FColor(62,33,29,C.A):Cheek;
            }
            Ink[Y*Card.SizeX+Side*I+X]=C;
        }
        if (Roams)
        {
            int R=Cell>=12?Cell-12:Cell==8?3:Cell==9?4:5;
            check(R>=0&&R<6);
            for (int I=0;I<4;++I)
                PaintPose(Card,4+I,R<3?WharfWalk:TownWalk,Steps[R][I],HueShift,I%2?90:87,Density);
        }
    }
    if (Cell==12) for (int I=0;I<16;++I) GridPose(Card,8+I,Freight,I/4,I%4,4,HueShift,true);
    if (Job>=0) for (int I=0;I<4;++I) GridPose(Card,4*WorkRow+I,Trades[Job/4],Job%4,I,4,HueShift,true);
    Picture.Upload(Card);
}
}
