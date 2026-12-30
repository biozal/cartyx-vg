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
    static bool Complexion(FColor C) {return C.R>C.G+19&&C.G>C.B+3&&C.R>68;}
    FColor Ink(FColor C,bool Head) const
    {
        if (Head)
        {
            if (C.B>C.R+4 && C.B>C.G+4) return Dye(C,Hair,88);
            if (C.G>C.R+2 && C.G>C.B+6) return Dye(C,Eye,127);
            if (Complexion(C))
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
    FVector2D Pivot,FVector2D At,float Scale,const FPalette& Palette,bool Head,bool Mirror,bool World,float Width=1.f)
{
    // Work in a 544-unit design square. The travel atlas uses half that resolution.
    const float Ratio=544.f/Size;
    const int X0=(Frame%4)*Size,Y0=(Frame/4)*Size;
    auto Src=Source.AsBGRA8();
    auto Dest=Out.AsBGRA8();
    const float ScaleX=Scale*Width;
    const int L=FMath::Max(0,int((At.X+(Crop.Min.X-Pivot.X)*ScaleX)/Ratio));
    const int R=FMath::Min(Size,1+int((At.X+(Crop.Max.X-Pivot.X)*ScaleX)/Ratio));
    const int T=FMath::Max(0,int((At.Y+(Crop.Min.Y-Pivot.Y)*Scale)/Ratio));
    const int B=FMath::Min(Size,1+int((At.Y+(Crop.Max.Y-Pivot.Y)*Scale)/Ratio));
    for (int Y=T;Y<B;++Y)
    {
        int V=FMath::FloorToInt(Pivot.Y+((Y+.5f)*Ratio-At.Y)/Scale);
        if (V<Crop.Min.Y||V>=Crop.Max.Y) continue;
        for (int X=L;X<R;++X)
        {
            int U=FMath::FloorToInt(Pivot.X+((X+.5f)*Ratio-At.X)/ScaleX);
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
    int Build;
    float GarmentWidth;
    int Raw() const {return Face/3*6+Face%3+(Male?0:3);}
    int Rear() const {return (Kind==7?0:Kind)*2+int(!Male);}
};

// The art is registered at the front edge of the face, not the spine.
// Measure skin before adding hair, beards or foreground horns. Use the
// longest solid run below the ears so isolated tips cannot pull the head.
struct FJaw
{
    float Pivot,Bottom,Breadth;
    FIntPoint Support;
    int Nape;
    FColor Tone;
    uint8 Contour[256]={};
    float CheekWidth(int Kind) const
    {
        // Allow for the projecting dragonborn muzzle and for gnome ears
        // which reach the upper measuring row.
        return Breadth/(Kind==8?1.30f:Kind==4?1.10f:1.f);
    }
    static FJaw Measure(const FImage& Heads,int Index)
    {
        const FColor* Face=Heads.AsBGRA8().GetData()+Index/6*256*Heads.SizeX+Index%6*256;
        auto Span=[&](int Y)
        {
            const FColor* Row=Face+Y*Heads.SizeX;
            FIntPoint Best(0,0);
            for(int X=0,Start=0;X<256;++X)
            {
                if(Row[X].A<160) Start=X+1;
                else if(X+1-Start>Best.Y-Best.X) Best={Start,X+1};
            }
            return Best;
        };
        const auto Cheek=Span(120), Jaw=Span(132), Under=Span(136);
        // Leave room in front of the spine for the projecting chin.
        const float X=.30f*(Jaw.X+Under.X)+.20f*(Jaw.Y+Under.Y);
        // Stop above pointed scales or whiskers. A single long spike
        // cannot support the base of the skull.
        int Y=132;
        for(;Y<158;++Y)
        {
            const auto Row=Span(Y);
            if(Row.Y-Row.X<18||X<Row.X||X>=Row.Y) break;
        }
        // A wider nape also needs support below the ear. A single row
        // can include a pointed ear that ends abruptly above the neck.
        const auto Support=Span(Y-14);
        int Nape=Support.X;
        for(int Row=Y-13;Row<=Y-11;++Row)
        {
            const auto Edge=Span(Row);
            Nape=FMath::Max(Nape,Edge.X);
        }
        FJaw Result{X,float(Y),.5f*(Cheek.Y-Cheek.X+Jaw.Y-Jaw.X),Support,Nape,FColor(178,110,72)};
        // Sample clean skin beside the mouth. Black outlines, eyes and
        // hair are excluded before applying the selected complexion.
        int R=0,G=0,B=0,Count=0;
        for(int U=0;U<256;++U)
        {
            int V=158;
            while(V>110&&Face[(V-1)*Heads.SizeX+U].A<160) --V;
            Result.Contour[U]=V;
            if(FMath::Abs(U-X)>20) continue;
            for(int Row=116;Row<=144;Row+=2)
            {
                const FColor C=Face[Row*Heads.SizeX+U];
                if(C.A<160||!FPalette::Complexion(C)) continue;
                R+=C.R; G+=C.G; B+=C.B; ++Count;
            }
        }
        if(Count) Result.Tone=FColor(R/Count,G/Count,B/Count);
        return Result;
    }
};

struct FHeadFit
{
    const FJaw& Source;
    float Scale,Radius,Fullness;
    FVector2D Offset;
    FHeadFit(const FJaw& Jaw,FChoice C):Source(Jaw)
    {
        const float Breadth=Jaw.CheekWidth(C.Kind);
        const float Limit=(C.Male?59.f:56.f)+2*C.Build;
        const float Nominal=(C.Male?.66f:.64f)+.01f*FMath::Min(C.Build,2);
        Scale=FMath::Clamp(Limit/FMath::Max(Breadth,1.f),Nominal*.82f,Nominal);
        const float Base=(C.Male?13.f:10.f)+(C.Male?1.35f:1.f)*C.Build;
        // A narrow jaw on a strong build still has to cover both sides
        // of the throat. Taper up to the available skin behind the chin.
        // Use the original cheek span for fullness. After scaling, broad
        // faces all reach Limit and would otherwise get the same thin neck.
        const float Standard=Base*FMath::Clamp(Breadth*Scale/Limit,.88f,1.06f);
        // A projecting muzzle may still exceed the target width at the
        // minimum scale. Support that width without shrinking the head.
        const float Extra=5.f*FMath::SmoothStep(90.f,95.f,Breadth)+.35f*FMath::Max(0.f,Breadth*Scale-Limit);
        const float Left=(Extra>0?Jaw.Nape:Jaw.Support.X)*Scale,Right=Jaw.Support.Y*Scale;
        Radius=FMath::Max(1.f,FMath::Min(Standard+Extra,.45f*(Right-Left)));
        Fullness=FMath::Max(0.f,Radius-Standard);
        const float Spine=FMath::Clamp(Jaw.Pivot*Scale,Left+Radius,Right-Radius);
        Offset=FVector2D(128*Scale-Spine,(158-Jaw.Bottom)*Scale);
    }
};

static void HeadLayers(FImage& Out,int Size,int Frame,const FArt& Art,FChoice C,
    int Angle,FVector2D Pin,float Scale,const FPalette& Colors,bool Mirror,bool World)
{
    const bool BackView=Angle==3;
    const bool Dragon=C.Kind==8;
    auto Part=[&](const FImage& Sheet,int Index,FVector2D Pivot=FVector2D(128,158))
    {
        if(Index<0) return;
        const int X=256*(Index%6),Y=256*(Index/6);
        Layer(Out,Size,Frame,Sheet,{X,Y,X+256,Y+256},FVector2D(X,Y)+Pivot,Pin,Scale,Colors,true,Mirror,World);
    };
    const int Raw=C.Raw();
    const bool Hair=C.Hair<24&&!Dragon;
    const bool Tiefling=C.Kind==7;
    if(BackView)
    {
        Part(Art.Bare,C.Rear());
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

// -HeadFit probes the actual raster, with accessories removed. Require a
// continuous band of neck under the jaw and contact with the painted collar.
struct FJoinCheck
{
    TArray<const FColor*,TInlineAllocator<128>> Throat;
    int Collar=0,NeckWidth=0;
    bool Valid(int Unit) const
    {
        int Covered=0;
        for (const auto* Pixel:Throat) Covered+=Pixel->A!=1;
        return Throat.Num()*Unit*Unit>=32 && Covered>=.96f*Throat.Num() && Collar*Unit*Unit>=10;
    }
};

static void Outfit(FImage& Out,int Size,int Frame,const FArt& Art,FChoice Choice,const FHeadFit& Fit,int Angle,
    const FPalette& Colors,bool Mirror,bool World,bool Run,int Garb,int Tile,const FImage* Portrait=nullptr,FJoinCheck* Check=nullptr)
{
    int L=Tile%4*384,T=Tile/4*384;
    const bool Contact=(Tile%2)==0;
    float Height=Run?(Contact?249:263):Tile<4?264:Contact?259:266;
    float Sole=Run&&Contact?446:456;
    FVector2D Collar(272+(Run&&Angle==2?20:0),Sole-Height);
    const float Width=Portrait?1.f:Choice.GarmentWidth;
    Layer(Out,Size,Frame,Portrait?*Portrait:Art.Kit,{L,T,L+384,T+384},{double(L+192),double(T+60)},Collar,
        Height/260.f,Colors,false,Mirror,World,Width);
    // Fill the opening over the rear collar and stop at the curved front
    // seam. The jaw casts a cool shadow onto the same skin as the face.
    // Lean the neck towards the face with the running pose.
    int Unit=544/Size;
    float Lean=Angle==2?(Run?.31f:.17f):Angle==1?.10f:0.f;
    int Depth=Angle==3?3:Angle==2?6:Angle==1?9:10;
    if (Garb==1) Depth+=3;
    if (Garb==2&&Angle<2) Depth+=2;
    const float Standard=Fit.Radius-Fit.Fullness;
    const float Base=Portrait?Standard:(Choice.Male?15.f:12.f)*Width;
    const float Chin=Angle==3?0.f:Portrait?-1.f:-5.f;
    // Register on the spine inside the jaw, 15 units above the collar.
    const FVector2D Socket=Collar+FVector2D((2+15)*Lean,Chin);
    const FVector2D Pin=Angle==3?Socket:Socket+Fit.Offset;
    const FColor Tone=Colors.Ink(Fit.Source.Tone,true);
    auto Dest=Out.AsBGRA8();
    for (int Y=-34;Y<=Depth;Y+=Unit)
    {
        int Center=FMath::RoundToInt((2-Y)*Lean);
        // Carry the extra width down from the jaw, then taper inside the
        // opening so the neck doesn't cover the front of the garment.
        const float Shaft=FMath::Lerp(Standard,Base,FMath::Clamp((Y+9.f)/16.f,0.f,1.f));
        const float Taper=FMath::SmoothStep(-1.f,float(Depth),float(Y));
        int Half=FMath::RoundToInt(Shaft+Fit.Fullness*(1.f-.7f*Taper))+FMath::Max(0,Y-2)/4;
        for (int X=-Half;X<=Half;X+=Unit)
        {
            float Side=float(X)/Half;
            float Edge=Depth-5.f*Side*Side+(Angle==1||Angle==2?Side*3.f:0.f);
            if (Y>Edge) continue;
            int U=(int(Collar.X)+Center+X)/Unit,V=(int(Collar.Y)+Y)/Unit;
            const int Column=FMath::Clamp(FMath::FloorToInt(128+(U*Unit+.5f*Unit-Pin.X)/Fit.Scale),0,255);
            const float Under=Angle==3?0.f:(Fit.Source.Contour[Column]-158)*Fit.Scale;
            const float Distance=V*Unit+.5f*Unit-Pin.Y-Under;
            const float Shadow=FMath::Clamp((7.f+Side*2.f-Distance)/7.f,0.f,1.f);
            const float Ridge=FMath::Max(0.f,1.f-4*FMath::Abs(Side+.4f+.03f*Y));
            const float Light=.94f-.18f*Side+.09f*Ridge-.29f*Shadow-.10f*Side*Side;
            const bool Outline=FMath::Abs(X)>Half-2||Y>Edge-1;
            FColor C=Outline?FColor(58,30,32):
                FColor(Byte(Tone.R*Light),Byte(Tone.G*Light),Byte(Tone.B*Light+4*Shadow));
            if (World) C.A=134+FMath::RoundToInt(Side*3)*16;
            auto& Pixel=Dest[(V+Frame/4*Size)*Out.SizeX+(Mirror?Size-1-U:U)+Frame%4*Size];
            if (Check)
            {
                if (Pixel.A&&Y>=0) ++Check->Collar;
                if (Y==0) Check->NeckWidth+=Unit;
                if (Y>=-17&&Y< -13&&FMath::Abs(Side)<.80f)
                {
                    C.A=1; // Sentinel outside both preview and packed normal ranges.
                    Check->Throat.Add(&Pixel);
                }
            }
            Pixel=C;
        }
    }
    HeadLayers(Out,Size,Frame,Art,Choice,Angle,Pin,Fit.Scale,Colors,Mirror,World);
}

static FString ClassCut(const FString& Job)
{
    return Job==TEXT("paladin")||Job==TEXT("cleric")?TEXT("fighter"):Job;
}
}

bool FArt::CheckHeadFits(FSheet Sheet)
{
    using namespace Tailoring;
    FArt Art;
    auto& Look=Sheet.P.Look;
    Look.Boston=true;
    TMap<FString,FImage> Cuts;
    for(const auto& Job:Sheet.Data.Jobs)
    {
        const FString Cut=ClassCut(Job.Id);
        if(Cuts.Contains(Cut)) continue;
        FImage& Kit=Cuts.Add(Cut);
        if(!Decode(TEXT("Quay/Boston/class-")+Cut+TEXT(".png"),Kit)||Kit.SizeX!=4*384||Kit.SizeY!=2*384) return false;
    }
    FImage Preview(544,544,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FImage World(272,272,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    constexpr int Cell=160;
    FImage Grid(Cell*FaceCount,Cell*8,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    int PortraitsTested=0,Poses=0,Errors=0;
    for(int Kind=0;Kind<9;++Kind)
    for(bool Male:{false,true})
    {
        Sheet.SetSpecies(Kind);
        Sheet.SetSex(Male?TEXT("male"):TEXT("female"));
        Look.Skin=Sheet.Kind().Skin[2];
        Look.Beard=TEXT("none");
        Look.Hair=TEXT("bald");
        const int Hair=Kind==8?24:Sheet.Styles().Find(Male?TEXT("short"):TEXT("bun"));
        if(Hair<0) return false;
        const FPalette Colors(Look);
        for(int Garb=0;Garb<3;++Garb)
        {
            Look.Garb=Garb;
            if(!Art.Compose(Sheet,1)) return false;
            for(int Build=0;Build<4;++Build)
            for(int Face=0;Face<FaceCount;++Face)
            {
                // Include the tallest slim and shortest heavy bodies.
                static constexpr float Widths[]={92.f/110,1.f,1.05f,110.f/90};
                FChoice C{Kind,Face,24,0,Male,Build,Widths[Build]};
                const auto Jaw=FJaw::Measure(Art.Heads,C.Raw());
                const FHeadFit Fit(Jaw,C);
                const float Width=Jaw.CheekWidth(Kind)*Fit.Scale;
                const float Minimum=Jaw.CheekWidth(Kind)>=94.f?(Male?.57f:.50f):.33f;
                // Contact alone would pass an oversized head sitting on a
                // pencil-thin neck. Check the physical proportions as well.
                const bool Sized=Jaw.Bottom>132&&Width>=32&&Width<=(Male?60:57)+2*Build+(Kind==8?5:0)
                    && 2*Fit.Radius>=Minimum*Width && 2*Fit.Radius<=.75f*Width;
                auto Verify=[&](FImage& Image,int Angle,int Tile,const FImage* Portrait)
                {
                    FJoinCheck Check;
                    FMemory::Memzero(Image.RawData.GetData(),Image.RawData.Num());
                    Outfit(Image,Image.SizeX,0,Art,C,Fit,Angle,Colors,!Portrait&&Tile%2,!Portrait,Tile>=16,Garb,Tile,Portrait,&Check);
                    if(!Sized||!Check.Valid(544/Image.SizeX)||(Angle!=3&&Check.NeckWidth+2<Minimum*Width))
                    {
                        if(++Errors<=12||(Garb==0&&Tile<4))
                            UE_LOG(LogTemp,Warning,TEXT("Fit %s %s face %d build %d portrait %d gear %d tile %d collar %d neck %d jaw %.1f bottom %.1f"),
                                *Sheet.P.Species,*Look.Sex,Face,Build,int(Portrait!=nullptr),Garb,Tile,Check.Collar,Check.NeckWidth,Jaw.Breadth,Jaw.Bottom);
                    }
                };
                if(!Garb)
                {
                    const int Tile=int(Male)*4+Build;
                    for(const auto& Cut:Cuts)
                    {
                        Verify(Preview,1,Tile,&Cut.Value);
                        ++PortraitsTested;
                    }
                    // Use a consistent garment in the visual comparison.
                    // Clean renders omit the alpha markers used by the test.
                    for(int Styled=0;Styled<2;++Styled)
                    {
                        FChoice Model=C;
                        if(Styled) Model.Hair=Hair;
                        FMemory::Memzero(Preview.RawData.GetData(),Preview.RawData.Num());
                        Outfit(Preview,544,0,Art,Model,Fit,1,Colors,false,false,false,0,Tile,&Cuts.FindChecked(TEXT("monk")));
                        for(int Y=0;Y<Cell;++Y)
                            FMemory::Memcpy(&Grid.AsBGRA8()[((Styled*4+Build)*Cell+Y)*Grid.SizeX+Face*Cell],
                                &Preview.AsBGRA8()[(Y+78)*544+272-Cell/2],Cell*sizeof(FColor));
                    }
                }
                for(int Tile=0;Tile<28;++Tile)
                {
                    const int MotionAngles[]={0,2,3};
                    Verify(World,Tile<4?Tile:MotionAngles[(Tile/4-1)%3],Tile,nullptr);
                    ++Poses;
                }
            }
        }
        const FString Name=FString::Printf(TEXT("HeadFit-%s-%s.png"),*Sheet.P.Species,*Look.Sex);
        if(!FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent")/Name),Grid)) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("CHAPTER fit %d portraits, %d poses, %d failed"),PortraitsTested,Poses,Errors);
    return Errors==0;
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
    const int Build=Look.Build<97?0:Look.Build<103?1:Look.Build<107?2:3;
    FChoice Choice{Kind,Faces.Find(Look.Face),Sheet.P.Species==TEXT("dragonborn")?24:Styles.Find(Look.Hair),
        Beards.Find(Look.Beard),Male,Build,float(Look.Build)/Look.Height};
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
    const auto Jaw=FJaw::Measure(Heads,Choice.Raw());
    const FHeadFit Fit(Jaw,Choice);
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
        Outfit(Atlas,Size,Frame,*this,Choice,Fit,Angle,Colors,!World&&Facing>=5,World,Run,Garb,Tile);
    }
    if (!World)
    {
        // The second cell of the idle row holds the class portrait. Keep the
        // three directional travel sets intact for rotation, walk and run.
        const FString Cut=ClassCut(Sheet.P.CharacterClass);
        if (CachedClass!=Cut)
        {
            CachedClass.Reset();
            if (!Get(TEXT("Boston/class-")+Cut,ClassKit,4,2,384)) return false;
            CachedClass=Cut;
        }
        Outfit(Atlas,Size,1,*this,Choice,Fit,1,Colors,false,false,false,0,4*int(Male)+Build,&ClassKit);
        // One draw call per thumbnail, with the actual selected skin, hair,
        // beard and face. Four columns match Layer's strip addressing.
        constexpr int Side=96;
        FImage Icons(4*Side,IconRows*Side,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        FMemory::Memzero(Icons.RawData.GetData(),Icons.RawData.Num());
        auto Icon=[&](int Index,FChoice C){
            const bool LongBeard=C.Beard>=33;
            HeadLayers(Icons,Side,Index,*this,C,1,{272,LongBeard?322.:359.},LongBeard?2.05f:2.35f,Colors,false,false);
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
