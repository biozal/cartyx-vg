#include "PartnerArt.h"
#include "ImageUtils.h"

namespace Crew
{
namespace Tailoring
{
// Rows are painted to the silhouette, so the safe crop changes by sheet.
// Bounds exclude any hair or headdress from the next selection.
struct FHead
{
    int Center,Top,Bottom;
    float Height,Overlap;
};
static constexpr FHead Portrait[][4]={
    {{157,5,309,113,17},{158,314,595,97,12},{160,598,901,99,12},{158,906,1220,103,19}},
    {{159,2,316,121,30},{158,316,601,102,11},{157,601,904,103,15},{159,904,1243,117,28}},
    {{155,0,303,103,12},{158,303,601,101,12},{158,601,900,102,12},{158,900,1243,113,18}},
    {{159,0,316,113,13},{157,316,611,101,11},{159,611,946,112,18},{158,946,1243,95,10}},
    {{158,0,310,101,11},{158,310,608,102,14},{158,608,904,99,13},{158,904,1243,101,14}}
};

static uint8 Byte(float V){return uint8(FMath::Clamp(V+.5f,0.f,255.f));}
struct FPalette
{
    FColor Skin,Hair,Eye,Cloth;
    explicit FPalette(const FPartnerLook& L):
        Skin(FColor::FromHex(L.Skin)), Hair(FColor::FromHex(L.HairColor)),
        Eye(FColor::FromHex(L.EyeColor)),Cloth(FColor::FromHex(L.Cloth)) {}

    // Preserve the source's dark outline, specular glints and cool half-tones.
    static FColor Dye(FColor C,FColor Color,float Mid)
    {
        const float Value=(C.R+2*C.G+C.B)*.25f;
        float Shade=FMath::Clamp((Value-16.f)/(Mid-16.f),0.f,1.f);
        float Light=FMath::Clamp((Value-Mid)/(218.f-Mid),0.f,1.f);
        auto Channel=[&](int Base,int Floor)
        {
            return Byte(FMath::Lerp(FMath::Lerp(float(Floor),float(Base),Shade),249.f,Light));
        };
        return FColor(Channel(Color.R,24),Channel(Color.G,14),Channel(Color.B,29),255);
    }
    FColor Ink(FColor C,bool Head) const
    {
        if (Head)
        {
            if (C.B>C.R+4 && C.B>C.G+4) return Dye(C,Hair,88);
            if (C.G>C.R+2 && C.G>C.B+6) return Dye(C,Eye,127);
            if (C.R>C.G+19 && C.G>C.B+3 && C.R>68)
            {
                // A warm key and a cool shadow remain visible on every complexion.
                return FColor(Byte(C.R*(Skin.R+8.f)/250),Byte(C.G*(Skin.G+8.f)/198),Byte(C.B*(Skin.B+8.f)/159));
            }
        }
        else if (C.G>C.R+4 && C.B>C.R+2) return Dye(C,Cloth,98);
        return FColor(C.R,C.G,C.B);
    }
};

static void Layer(FImage& Out,int Size,int Frame,const FImage& Source,FIntRect Crop,
    FVector2D Pivot,FVector2D At,float Scale,const FPalette& Palette,bool Head,bool Mirror,bool World)
{
    // Work in a 544-unit design square. The travel atlas uses half that resolution.
    const float Ratio=544.f/Size;
    const int X0=(Frame%4)*Size,Y0=(Frame/4)*Size;
    auto Src=Source.AsBGRA8();
    auto Dest=Out.AsBGRA8();
    const int L=FMath::Max(0,int((At.X+(Crop.Min.X-Pivot.X)*Scale)/Ratio));
    const int R=FMath::Min(Size,1+int((At.X+(Crop.Max.X-Pivot.X)*Scale)/Ratio));
    const int T=FMath::Max(0,int((At.Y+(Crop.Min.Y-Pivot.Y)*Scale)/Ratio));
    const int B=FMath::Min(Size,1+int((At.Y+(Crop.Max.Y-Pivot.Y)*Scale)/Ratio));
    for (int Y=T;Y<B;++Y)
    {
        int V=FMath::FloorToInt(Pivot.Y+((Y+.5f)*Ratio-At.Y)/Scale);
        if (V<Crop.Min.Y||V>=Crop.Max.Y) continue;
        for (int X=L;X<R;++X)
        {
            int U=FMath::FloorToInt(Pivot.X+((X+.5f)*Ratio-At.X)/Scale);
            if (U<Crop.Min.X||U>=Crop.Max.X) continue;
            FColor C=Src[V*Source.SizeX+U];
            if (C.A<160) continue;
            C=Palette.Ink(C,Head);
            if (World)
            {
                // The Boston traveler material decodes packed normals from alpha.
                float DX=(X*Ratio-At.X)*.25f,DY=(Y*Ratio-At.Y)*.25f;
                int NX=FMath::Clamp(FMath::RoundToInt((Mirror?-DX:DX)*(Head?.45f:.31f)),-6,6);
                int NY=FMath::Clamp(FMath::RoundToInt(((Head?-10.f:14.f)-DY)*.34f),-2,6);
                C.A=136+NX*16+NY;
            }
            Dest[(Y0+Y)*Out.SizeX+X0+(Mirror?Size-1-X:X)]=C;
        }
    }
}

static void Face(FImage& Out,int Size,int Frame,const FImage& Heads,int Page,int Style,int Angle,
                 FVector2D Neck,const FPalette& Colors,bool Mirror,bool World,bool Icon=false)
{
    const auto& R=Portrait[Page][Style];
    int L=Angle*Heads.SizeX/4,H=(Angle+1)*Heads.SizeX/4;
    const FIntRect Crop(L,R.Top,H,R.Bottom);
    int T=R.Bottom,B=R.Top;
    auto Pixels=Heads.AsBGRA8();
    for (int Y=R.Top;Y<R.Bottom;++Y)
    {
        int N=0;
        for (int X=L;X<H;++X) N+=Pixels[Y*Heads.SizeX+X].A>=160;
        if (N>10){T=FMath::Min(T,Y);B=Y+1;}
    }
    float Height=Icon?411.f:R.Height;
    // The portrait bounds include hair and beards below the chin.
    // Keep those offsets, but leave the throat visible above the collar.
    float Overlap=Icon?Height*.5f:(Angle==3?5.f:R.Overlap-15.f);
    Layer(Out,Size,Frame,Heads,Crop,{double(L+R.Center),double(B)},Neck+FVector2D(0,Overlap),
          Height/FMath::Max(1,B-T),Colors,true,Mirror,World);
}

static void Outfit(FImage& Out,int Size,int Frame,const FImage& Body,int Row,int Col,
    const FImage& Heads,int Page,int Style,int Angle,const FPalette& Colors,bool Mirror,bool World,bool Run,int Garb)
{
    int L=Body.SizeX*Col/4,R=Body.SizeX*(Col+1)/4;
    int T=Body.SizeY*Row/(Run?3:4),B=Body.SizeY*(Row+1)/(Run?3:4);
    // The leading boot in some sprints extends into the next cell.
    if (Run && Row==1)
    {
        if (Col%2) L+=9;
        else R+=9;
    }
    int NeckX=0,NeckY=T,Count=0,Foot=T;
    auto Pixels=Body.AsBGRA8();
    for (int Y=T;Y<B;++Y)
    {
        int N=0;
        for (int X=L;X<R;++X)
        {
            auto C=Pixels[Y*Body.SizeX+X];
            if (C.A<160) continue;
            ++N;
            if (Y<T+44 && C.R>148 && C.G<100 && C.B>115)
            {
                NeckX+=X; ++Count; NeckY=FMath::Max(NeckY,Y);
            }
        }
        if (N>=5) Foot=Y+1;
    }
    NeckX=Count?NeckX/Count:(L+R)/2;
    NeckY=Count?NeckY+4:T+28;
    bool Contact=!(Col&1);
    float Height=Run?(Contact?249:263):Row==0?264:Contact?259:266;
    float Sole=Run&&Contact?446:456;
    FVector2D Collar(272+(Run&&Angle==2?20:0),Sole-Height);
    // Front and rear strides in the leather set were drawn leading
    // with the same boot. Reverse the lead leg for the opposite half-cycle.
    const bool OtherFoot=Run&&Row!=1&&Col>=2&&Garb==2;
    Layer(Out,Size,Frame,Body,{L,NeckY,R,B},{double(NeckX),double(NeckY)},Collar,
        Height/FMath::Max(Foot-NeckY,1),Colors,false,Mirror!=OtherFoot,World);
    // Fill the opening over the rear collar and stop at the curved front
    // seam. The jaw casts a cool shadow onto the same skin as the face.
    // Lean the neck towards the face with the running pose.
    int Unit=544/Size;
    float Lean=Angle==2?(Run?.31f:.17f):Angle==1?.10f:0.f;
    int Depth=Angle==3?3:Angle==2?6:Angle==1?9:10;
    if (Garb==1) Depth+=3;
    if (Garb==2&&Angle<2) Depth+=2;
    int Radius=Page==0&&Style<2?13:15;
    auto Dest=Out.AsBGRA8();
    for (int Y=-34;Y<=Depth;Y+=Unit)
    {
        int Center=FMath::RoundToInt((2-Y)*Lean);
        int Half=Radius+FMath::Max(0,Y-2)/4;
        for (int X=-Half;X<=Half;X+=Unit)
        {
            float Side=float(X)/Half;
            float Edge=Depth-5.f*Side*Side+(Angle==1||Angle==2?Side*3.f:0.f);
            if (Y>Edge) continue;
            int U=(int(Collar.X)+Center+X)/Unit,V=(int(Collar.Y)+Y)/Unit;
            bool Outline=FMath::Abs(X)>=Half-2||Y>Edge-1.5f;
            bool Shade=Y< -7+Side*4.f;
            float Light=Shade?.52f:Side>.53f?.62f:Side<-.42f?.93f:.79f;
            FColor C=Outline?FColor(58,30,32):
                FColor(Byte(Colors.Skin.R*Light+7),Byte(Colors.Skin.G*Light*.87f+3),Byte(Colors.Skin.B*Light*.89f+6));
            if (World) C.A=134+FMath::RoundToInt(Side*3)*16;
            Dest[(V+Frame/4*Size)*Out.SizeX+(Mirror?Size-1-U:U)+Frame%4*Size]=C;
        }
    }
    Face(Out,Size,Frame,Heads,Page,Style,Angle,Collar+FVector2D(Angle==2?(Run?9:3):0,0),Colors,Mirror,World);
}
}

bool FArt::Tailor(const FSheet& Sheet,int Facing,bool World)
{
    using namespace Tailoring;
    const auto& Look=Sheet.P.Look;
    const int Kind=Sheet.Data.Species.IndexOfByPredicate([&](const auto& K){return K.Id==Sheet.P.Species;});
    if (Kind<0||Kind>8) return false;
    const int Page=(Kind+1)/2;
    const int Style=Kind==0?Look.Style+2*(Look.Sex==TEXT("male")):2*((Kind-1)%2)+(Look.Sex==TEXT("male"));
    if (Page!=CachedHeads)
    {
        CachedHeads=-1;
        if (!Decode(Page?FString::Printf(TEXT("Kin%d.png"),Page-1):FString(TEXT("Faces.png")),Heads)
            ||Heads.SizeX!=1266||Heads.SizeY<1242) return false;
        CachedHeads=Page;
    }
    const int Garb=Sheet.Outfit();
    if (Garb!=CachedKit)
    {
        CachedKit=-1;
        if (!Decode(FString::Printf(TEXT("Kit%d.png"),Garb),Kit)||
            !Decode(FString::Printf(TEXT("Sprint%d.png"),Garb),Sprint)) return false;
        CachedKit=Garb;
    }
    FPalette Colors(Look);
    int Size=World?272:544;
    FImage Atlas(4*Size,(World?7:3)*Size,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FMemory::Memzero(Atlas.RawData.GetData(),Atlas.RawData.Num());
    int View=FMath::Min(Facing,8-Facing);
    for (int Frame=0;Frame<(World?28:12);++Frame)
    {
        int Col=Frame%4;
        bool Run=Frame>=(World?16:8);
        if (!World&&Frame>0&&Frame<4) continue;
        int Row=Frame<4?0:World?1+(Frame/4-1)%3:View==0?1:View>=3?3:2;
        int Angle=Row==0?(World?Col:FMath::Min(View,3)):Row==1?0:Row==2?2:3;
        Outfit(Atlas,Size,Frame,Run?Sprint:Kit,Row-int(Run),Row?Col:Angle,
               Heads,Page,Style,Angle,Colors,!World&&Facing>=5,World,Run,Garb);
    }
    if (!World)
    {
        FImage Icons(4*160,160,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        FMemory::Memzero(Icons.RawData.GetData(),Icons.RawData.Num());
        for (int I=0;I<4;++I) Face(Icons,160,I,Heads,Page,I,1,{272,272},Colors,false,false,true);
        Portraits.Upload(Icons);
    }
    if (World&&FParse::Param(FCommandLine::Get(),TEXT("TailorTest"))&&FParse::Param(FCommandLine::Get(),TEXT("PartnerTest")))
    {
        // On the bun portrait, check the actual throat tone between the
        // chin and coat. Hair and an empty collar also have opaque pixels.
        if (Page==0&&Style==0)
        {
            int Visible=0;
            for (int Y=87;Y<101;++Y)
            for (int X=132;X<=140;++X)
            {
                auto Pixel=Atlas.AsBGRA8()[Y*Atlas.SizeX+Size+X];
                if (Pixel.A%16==6&&Pixel.R>Pixel.G&&Pixel.G>Pixel.B&&Pixel.R>=Colors.Skin.R*.54f)
                    ++Visible;
            }
            if (Visible<10) return false;
        }
        FImage Sample=Atlas;
        for (auto& C:Sample.AsBGRA8()) if (C.A) C.A=255;
        // Guard against missing necks, untrimmed registration marks and
        // detached boots when swapping in a new art sheet.
        auto Pixels=Sample.AsBGRA8();
        for (int I=0;I<28;++I)
        {
            int Foot=0;
            for (int Y=0;Y<Size;++Y)
            {
                int Width=0;
                int Index=(I/4*Size+Y)*Sample.SizeX+I%4*Size;
                for (int X=0;X<Size;++X)
                {
                    FColor C=Pixels[Index+X];
                    if (C.A) {++Width;Foot=Y;}
                    if (C.A&&C.R>180&&C.B>155&&C.G<65) return false;
                }
                if (Y>=82&&Y<114&&Width<4) return false;
            }
            if (Foot<219||Foot>229) return false;
        }
        FString File=FString::Printf(TEXT("Tailor-%s-%d-%d.png"),*Sheet.P.Species,Style,Garb);
        FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent")/File),Sample);
    }
    Sprite.Upload(Atlas);
    return true;
}
}
