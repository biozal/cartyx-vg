#include "PartnerArt.h"
#include "ImageUtils.h"

namespace Crew
{
namespace Tailoring
{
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


// The shared 256-square sockets are prepared by build-harbor.mjs. An
// accessory contributes only its own silhouette. It never replaces a face.
struct FChoice
{
    int Kind,Face,Hair,Beard;
    bool Male;
};

static void HeadLayers(FImage& Out,int Size,int Frame,const FArt& Art,FChoice C,
    int Angle,FVector2D Collar,const FPalette& Colors,bool Mirror,bool World,bool Icon=false)
{
    const bool BackView=Angle==3;
    const bool Dragon=C.Kind==8;
    const bool LongBeard=Icon&&C.Beard>=33;
    float Scale=Icon?(LongBeard?2.05f:2.35f):(C.Male?.69f:.68f);
    FVector2D Pin=Collar+FVector2D(Angle==2?3:0,Icon?(LongBeard?50:87):BackView?0:-5);
    auto Part=[&](const FImage& Sheet,int Index,FVector2D Pivot=FVector2D(128,158))
    {
        if(Index<0) return;
        const int X=256*(Index%6),Y=256*(Index/6);
        Layer(Out,Size,Frame,Sheet,{X,Y,X+256,Y+256},FVector2D(X,Y)+Pivot,Pin,Scale,Colors,true,Mirror,World);
    };
    const int Raw=C.Face/3*6+C.Face%3+(C.Male?0:3);
    const bool Hair=C.Hair<24&&!Dragon;
    const bool Tiefling=C.Kind==7;
    if(BackView)
    {
        Part(Art.Bare,(Tiefling?0:C.Kind)*2+int(!C.Male));
        if(Hair) {Part(Art.RearHair,C.Hair);Part(Art.RearFill,C.Hair);}
        if(Tiefling) Part(Art.RearHorns,Raw);
        return;
    }
    if(Hair) Part(Art.Lining,C.Hair,{140,178});
    Part(Art.Heads,Raw);
    if(Hair) Part(Art.HairLayer,C.Hair,{140,178});
    if(C.Male&&!Dragon&&C.Beard>0)
    {
        // Each portrait owns a 6 x 8 block. These are cropped to the
        // lower face at (62,89) in the 256-square head. Keep (128,158)
        // as the jaw pivot, including mirrored views and face thumbnails.
        const int Index=C.Beard-1;
        const int X=(C.Face%3*6+Index%6)*160,Y=(C.Face%9/3*8+Index/6)*168;
        Layer(Out,Size,Frame,C.Face>=9?Art.ExtraWhiskers:Art.Whiskers,{X,Y,X+160,Y+168},FVector2D(X+66,Y+69),
            Pin,Scale,Colors,true,Mirror,World);
    }
    if(Tiefling&&Hair) Part(Art.Horns,Raw);
}

static void Outfit(FImage& Out,int Size,int Frame,const FArt& Art,FChoice Choice,int Angle,
    const FPalette& Colors,bool Mirror,bool World,bool Run,int Garb,int Tile,bool Portrait=false)
{
    int L=Tile%4*384,T=Tile/4*384;
    const bool Contact=(Tile%2)==0;
    float Height=Run?(Contact?249:263):Tile<4?264:Contact?259:266;
    float Sole=Run&&Contact?446:456;
    FVector2D Collar(272+(Run&&Angle==2?20:0),Sole-Height);
    Layer(Out,Size,Frame,Portrait?Art.ClassKit:Art.Kit,{L,T,L+384,T+384},{double(L+192),double(T+60)},Collar,
        Height/260.f,Colors,false,Mirror,World);
    // Fill the opening over the rear collar and stop at the curved front
    // seam. The jaw casts a cool shadow onto the same skin as the face.
    // Lean the neck towards the face with the running pose.
    int Unit=544/Size;
    float Lean=Angle==2?(Run?.31f:.17f):Angle==1?.10f:0.f;
    int Depth=Angle==3?3:Angle==2?6:Angle==1?9:10;
    if (Garb==1) Depth+=3;
    if (Garb==2&&Angle<2) Depth+=2;
    int Radius=Choice.Male?17:13;
    if (Portrait)
    {
        static constexpr int Neck[][4]={{10,11,12,13},{13,15,17,17}};
        Radius=Neck[int(Choice.Male)][Tile%4];
    }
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
    HeadLayers(Out,Size,Frame,Art,Choice,Angle,Collar+FVector2D(Angle==2?(Run?9:3):0,Portrait?6:0),Colors,Mirror,World);
}
}

bool FArt::Tailor(const FSheet& Sheet,int Facing,bool World)
{
    using namespace Tailoring;
    const auto& Look=Sheet.P.Look;
    const int Kind=Sheet.Data.Species.IndexOfByPredicate([&](const auto& K){return K.Id==Sheet.P.Species;});
    if (Kind<0||Kind>8) return false;
    const bool Male=Look.Sex==TEXT("male");
    const int Garb=Sheet.Outfit();
    const auto Faces=Sheet.Faces(),Styles=Sheet.Styles(),Beards=Sheet.Beards();
    FChoice Choice{Kind,Faces.Find(Look.Face),Sheet.P.Species==TEXT("dragonborn")?24:Styles.Find(Look.Hair),Beards.Find(Look.Beard),Male};
    if(Faces.Num()!=FaceCount||Styles.Num()>25||Beards.Num()>49||Choice.Face<0||Choice.Hair<0||Choice.Beard<0)
    {
        UE_LOG(LogTemp,Error,TEXT("Tailor selection %s %s %s %s %s"),*Sheet.P.Species,*Look.Sex,*Look.Face,*Look.Hair,*Look.Beard);
        return false;
    }
    auto Get=[](const FString& Name,FImage& Dest,int Cols,int Rows,int Size=256)
    {
        return Decode(TEXT("Quay/")+Name+TEXT(".png"),Dest)&&Dest.SizeX==Cols*Size&&Dest.SizeY==Rows*Size;
    };
    if(CachedHeads!=Kind)
    {
        CachedHeads=-1;
        if(!Get(TEXT("Boston/base-")+Sheet.P.Species,Heads,6,5)) return false;
        if(Kind==7&&(!Get(TEXT("Boston/horns"),Horns,6,5)||!Get(TEXT("Boston/reverse-horns"),RearHorns,6,5)))return false;
        CachedHeads=Kind;
    }
    if(CachedHair!=int(Male))
    {
        CachedHair=-1;
        if(!Get(TEXT("Boston/hair-")+Look.Sex,HairLayer,6,4)||!Get(TEXT("back-")+Look.Sex,RearHair,6,4)||
            !Get(TEXT("Boston/lining-")+Look.Sex,Lining,6,4)||!Get(TEXT("Boston/rear-")+Look.Sex,RearFill,6,4))return false;
        CachedHair=int(Male);
    }
    if(!Accessories)
    {
        if(!Get(TEXT("bare"),Bare,6,3))return false;
        Accessories=true;
    }
    // Only a bearded creator preview needs both banks for the face thumbnails.
    const bool Jaws=Male&&Kind!=8&&(!World||Choice.Beard>0);
    const bool AllFaces=!World&&Choice.Beard>0;
    if(Jaws&&(Choice.Face<9||AllFaces)&&CachedWhiskers!=Kind)
    {
        CachedWhiskers=-1;
        const FString Prefix=Kind==2?TEXT("Quay/Boston/jaw-"):TEXT("Quay/jaw-");
        if(!Decode(Prefix+Sheet.P.Species+TEXT(".png"),Whiskers)||
            Whiskers.SizeX!=18*160||Whiskers.SizeY!=24*168)return false;
        CachedWhiskers=Kind;
    }
    if(Jaws&&(Choice.Face>=9||AllFaces)&&CachedExtra!=Kind)
    {
        CachedExtra=-1;
        if(!Decode(TEXT("Quay/Boston/extra-")+Sheet.P.Species+TEXT(".png"),ExtraWhiskers)||
            ExtraWhiskers.SizeX!=18*160||ExtraWhiskers.SizeY!=16*168)return false;
        CachedExtra=Kind;
    }
    if(CachedKit!=Garb+int(Male)*3)
    {
        CachedKit=-1;
        if(!Get(Look.Sex+TEXT("-")+FString::FromInt(Garb),Kit,4,7,384))return false;
        CachedKit=Garb+int(Male)*3;
    }
    const int Page=(Kind+1)/2;
    const int Style=Kind==0?Look.Style+2*int(Male):2*((Kind-1)%2)+int(Male);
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
        const int Tile=Row?Row*4+Col+(Run?12:0):Angle;
        Outfit(Atlas,Size,Frame,*this,Choice,Angle,Colors,!World&&Facing>=5,World,Run,Garb,Tile);
    }
    if (!World)
    {
        // The second cell of the idle row holds the class portrait. Keep the
        // three directional travel sets intact for rotation, walk and run.
        const FString Job=Sheet.P.CharacterClass;
        const FString Cut=Job==TEXT("paladin")||Job==TEXT("cleric")?TEXT("fighter"):Job;
        if (CachedClass!=Cut)
        {
            CachedClass.Reset();
            if (!Get(TEXT("Boston/class-")+Cut,ClassKit,4,2,384)) return false;
            CachedClass=Cut;
        }
        const int Build=Look.Build<97?0:Look.Build<103?1:Look.Build<107?2:3;
        Outfit(Atlas,Size,1,*this,Choice,1,Colors,false,false,false,0,4*int(Male)+Build,true);
        // One draw call per thumbnail, with the actual selected skin, hair,
        // beard and face. Four columns match Layer's strip addressing.
        constexpr int Side=96;
        FImage Icons(4*Side,IconRows*Side,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        FMemory::Memzero(Icons.RawData.GetData(),Icons.RawData.Num());
        auto Icon=[&](int Index,FChoice C){
            HeadLayers(Icons,Side,Index,*this,C,1,{272,272},Colors,false,false,true);
        };
        for(int I=0;I<Faces.Num();++I){auto C=Choice;C.Face=I;Icon(I,C);}
        for(int I=0;I<Styles.Num();++I){auto C=Choice;C.Hair=I;Icon(HairStart+I,C);}
        for(int I=0;I<Beards.Num();++I){auto C=Choice;C.Beard=I;Icon(BeardStart+I,C);}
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
            if (Visible<10) {UE_LOG(LogTemp,Error,TEXT("Tailor throat %d / %d"),Visible,Garb);return false;}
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
                    if (C.A&&C.R>180&&C.B>155&&C.G<65) {UE_LOG(LogTemp,Error,TEXT("Tailor marker %s %d %d %d %d"),*Look.Sex,Garb,I,X,Y);return false;}
                }
                if (Y>=82&&Y<114&&Width<4) {UE_LOG(LogTemp,Error,TEXT("Tailor join %s %d %d %d"),*Look.Sex,Garb,I,Y);return false;}
            }
            if (Foot<219||Foot>229) {UE_LOG(LogTemp,Error,TEXT("Tailor sole %s %d %d %d"),*Look.Sex,Garb,I,Foot);return false;}
        }
        FString File=FString::Printf(TEXT("Tailor-%s-%d-%d.png"),*Sheet.P.Species,Style,Garb);
        FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent")/File),Sample);
    }
    Sprite.Upload(Atlas);
    return true;
}
}
