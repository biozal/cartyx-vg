#include "PartnerArt.h"
#include "ImageUtils.h"

namespace Crew
{
namespace Tailoring
{
static uint8 Byte(float V){return uint8(FMath::Clamp(V+.5f,0.f,255.f));}
struct FPalette
{
    bool Painted=false;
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
            if (Painted) return C;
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
    FVector2D Pivot,FVector2D At,float Scale,const FPalette& Palette,bool Head,bool Mirror,bool World,
    float Width=1.f,float CollarScale=1.f,bool BlendHair=false)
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
        // Give a broad neck a matching opening. The adjustment ends at
        // the upper lapel, leaving the shoulders and head unchanged.
        const float Ease=CollarScale>1.f?(1.f-1.f/CollarScale)*(1.f-FMath::SmoothStep(18.f,40.f,float(V-Pivot.Y))):0.f;
        for (int X=L;X<R;++X)
        {
            double Sample=((X+.5f)*Ratio-At.X)/ScaleX;
            if(Ease>0) Sample*=1.f-Ease*(1.f-FMath::SmoothStep(19.f,42.f,float(FMath::Abs(Sample))));
            int U=FMath::FloorToInt(Pivot.X+Sample);
            if (U<Crop.Min.X||U>=Crop.Max.X) continue;
            FColor C=Src[V*Source.SizeX+U];
            if (BlendHair)
            {
                // Stubble and close moustaches cover skin only. Dye the
                // bristles first, keeping the underlying packed normal.
                FColor& Skin=Dest[(Y0+Y)*Out.SizeX+X0+(Mirror?Size-1-X:X)];
                if (!C.A||!Skin.A) continue;
                const float Weight=C.A/255.f;
                const FColor Dye=Palette.Ink(C,true);
                Skin.R=Byte(FMath::Lerp(float(Skin.R),float(Dye.R),Weight));
                Skin.G=Byte(FMath::Lerp(float(Skin.G),float(Dye.G),Weight));
                Skin.B=Byte(FMath::Lerp(float(Skin.B),float(Dye.B),Weight));
                continue;
            }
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
    static FJaw Measure(const FImage& Heads,FChoice Choice)
    {
        const int Index=Choice.Raw();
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
        // Seat the round telescope housing on its bearing. Its bottom
        // seven pixels are the projecting rim, below the swivel joint.
        if(Choice.Kind==14&&Index%6==1) Y-=7;
        // The crest ends behind the hooked beak on this tortoise profile.
        if(Choice.Kind==12&&Index%3==1) Y-=14;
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
                if(C.A<160||(Choice.Kind<9&&!FPalette::Complexion(C))) continue;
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
    float Scale,Radius;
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
    if(Colors.Painted)
    {
        Part(BackView?Art.StudyRear:Art.Heads,Raw);
        return;
    }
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
        // The two fitted styles use a tighter crop from (70,88).
        const int Trim=Index==0?0:Index==12?1:INDEX_NONE;
        if (Trim!=INDEX_NONE && Art.CachedTrims==C.Kind)
        {
            const int X=Trim*112,Y=C.Face*72;
            Layer(Out,Size,Frame,Art.StudyTrims,{X,Y,X+112,Y+72},FVector2D(X+58,Y+70),
                Pin,Scale,Colors,true,Mirror,World,1.f,1.f,true);
        }
        else
        {
            const int X=(C.Face%3*6+Index%6)*160,Y=(C.Face%9/3*8+Index/6)*168;
            Layer(Out,Size,Frame,C.Face>=9?Art.ExtraWhiskers:Art.Whiskers,{X,Y,X+160,Y+168},FVector2D(X+66,Y+69),
                Pin,Scale,Colors,true,Mirror,World);
        }
    }
    if(Tiefling&&Hair) Part(Art.Horns,Raw);
}

// The opening belongs to the garment. Trace the near lip, bottom of the
// opening and far lip in the 384px tile relative to the (192,60) marker.
// X runs from the nape to the chin, before the whole pose is mirrored.
struct FNeckline
{
    float L,LY,Low,Depth,R,RY;
    static FNeckline Portrait(const FString& Cut,int Tile)
    {
        const int Build=Tile%4;
        // The Monk's narrow crossed lapels need a separate trace per cut.
        if(Cut==TEXT("monk"))
        {
            static constexpr FNeckline Wrap[]={
                {-9,4,5,14,9,7},{-10,4,6,15,9,7},{-11,4,6,15,9,7},{-11,4,6,15,10,7},
                {-10,4,6,15,9,7},{-11,4,6,15,9,7},{-12,4,6,15,10,7},{-12,4,6,15,10,7}};
            return Wrap[Tile];
        }
        FNeckline Neck={-11,4,7,12,12,7};
        if(Cut==TEXT("barbarian")) Neck={-9,4,7,11,11,7};
        else if(Cut==TEXT("bard")) Neck={-10,4,8,12,14,8};
        else if(Cut==TEXT("druid")) Neck={-11,3,8,12,11,7};
        else if(Cut==TEXT("fighter")) Neck={-10,4,6,13,13,8};
        else if(Cut==TEXT("ranger")) Neck={-11,4,9,14,14,8};
        else if(Cut==TEXT("rogue")) Neck={-11,4,10,14,14,8};
        else if(Cut==TEXT("sorcerer")) Neck={-11,4,7,13,11,7};
        else if(Cut==TEXT("warlock")) Neck={-10,8,8,17,11,11};
        else if(Cut==TEXT("wizard")) Neck={-9,4,7,13,11,7};
        const float Grade=1.f+Build*(Tile<4?.04f:.065f);
        return {Neck.L*Grade,Neck.LY,Neck.Low*Grade,Neck.Depth,Neck.R*Grade,Neck.RY};
    }
    static FNeckline Gear(int Garb,int Angle,bool Male)
    {
        static constexpr FNeckline Openings[3][4]={
            {{-13,6,0,12,13,6},{-11,3,10,12,16,8},{-11,3,15,10,17,8},{-13,1,0,3,13,1}},
            {{-15,6,0,14,15,6},{-12,3,10,14,16,9},{-11,3,14,13,16,9},{-14,2,0,5,14,2}},
            {{-13,6,1,15,14,7},{-11,3,11,13,15,8},{-11,2,15,10,17,8},{-13,1,0,4,13,1}}};
        auto Neck=Openings[Garb][Angle];
        if(!Male){Neck.L*=.86f;Neck.Low*=.86f;Neck.R*=.86f;}
        return Neck;
    }
    float Lip(float X) const
    {
        // Round collars bow toward the sternum. The side and crossed
        // collars instead show a diagonal overlapping lapel.
        const float T=X<Low?(Low-X)/(Low-L):(X-Low)/(R-Low);
        return FMath::Lerp(Depth,X<Low?LY:RY,Low==0?T*T:T);
    }
};

// -HeadFit probes the actual raster, with accessories removed. Require a
// continuous band of neck under the jaw and contact with the painted collar.
struct FJoinCheck
{
    TArray<const FColor*,TInlineAllocator<128>> Throat;
    int Collar=0,NeckWidth=0,Overhang=0;
    bool Lapels=true;
    // For a body with a painted neck, sample the real overlap instead
    // of the synthetic human collar. Test again after the head is drawn.
    int PaintedOverlap=-1;
    bool Valid(int Unit) const
    {
        if(PaintedOverlap>=0) return PaintedOverlap*Unit*Unit>=44;
        int Covered=0;
        for (const auto* Pixel:Throat) Covered+=Pixel->A!=1;
        return Throat.Num()*Unit*Unit>=32 && Covered>=.96f*Throat.Num() && Collar*Unit*Unit>=10 && !Overhang && Lapels;
    }
};

static void Outfit(FImage& Out,int Size,int Frame,const FArt& Art,FChoice Choice,const FHeadFit& Fit,int Angle,
    const FPalette& Colors,bool Mirror,bool World,bool Run,int Garb,int Tile,const FImage* Portrait=nullptr,
    const FString& Cut=FString(),FJoinCheck* Check=nullptr)
{
    int L=Tile%4*384,T=Tile/4*384;
    const bool Contact=(Tile%2)==0;
    float Height=Run?(Contact?249:263):Tile<4?264:Contact?259:266;
    float Sole=Run&&Contact?446:456;
    FVector2D Collar(272+(Run&&Angle==2?20:0),Sole-Height);
    const float Width=Portrait?1.f:Choice.GarmentWidth;
    if(Art.StudyBody.SizeX>0)
    {
        const bool Shell=Choice.Kind==12,Back=Angle==3;
        const int X=Tile%4*272,Y=(int(!Choice.Male)*3+(Back?2:Tile<4||Portrait?0:1))*272;
        const float BodyScale=(Height/140.f)*(Shell?.96f:1.f);
        const float BodyWidth=Portrait?.91f+.06f*Choice.Build:Width;
        const FVector2D Foot(272,Sole);
        Layer(Out,Size,Frame,Art.StudyBody,{X,Y,X+272,Y+272},{double(X+136),double(Y+228)},
              Foot,BodyScale,Colors,true,Mirror,World,BodyWidth);
        const FVector2D Joint=Foot+FVector2D(Shell?30*BodyWidth*BodyScale:0.,(Shell?-115.:-140.)*BodyScale);
        const float HS=Fit.Scale*1.30f;
        const FVector2D Pin=Joint+FVector2D(Back?0.:Shell?19.:7.,Back?13.:Shell?15.:Choice.Kind==11?17.:11.);
        if(Check)
        {
            const int Unit=544/Size;
            auto Pixels=Out.AsBGRA8();
            // Use the same physical contact patch at portrait and world resolution.
            for(int V=int(Joint.Y/Unit)-4/Unit;V<=int(Joint.Y/Unit)+10/Unit;++V)
            for(int U=int(Joint.X/Unit)-10/Unit;U<=int(Joint.X/Unit)+10/Unit;++U)
            {
                auto& C=Pixels[V*Out.SizeX+(Mirror?Size-1-U:U)];
                if(C.A){C.A=1;Check->Throat.Add(&C);}
            }
        }
        HeadLayers(Out,Size,Frame,Art,Choice,Angle,Pin,HS,Colors,Mirror,World);
        if(Check)
        {
            Check->PaintedOverlap=0;
            for(const FColor* C:Check->Throat) Check->PaintedOverlap+=C->A!=1;
        }
        return;
    }
    // Fill the opening over the rear collar and stop at the curved front
    // seam. The jaw casts a cool shadow onto the same skin as the face.
    // Lean the neck towards the face with the running pose.
    int Unit=544/Size;
    float Lean=Angle==2?(Run?.31f:.17f):Angle==1?.10f:0.f;
    const auto Opening=Portrait?FNeckline::Portrait(Cut,Tile):FNeckline::Gear(Garb,Angle,Choice.Male);
    const float SY=Height/260.f;
    const float CollarScale=FMath::Clamp(1.65f*Fit.Radius/((Opening.R-Opening.L)*SY*Width),1.f,1.42f);
    const float SX=SY*Width*CollarScale;
    Layer(Out,Size,Frame,Portrait?*Portrait:Art.Kit,{L,T,L+384,T+384},{double(L+192),double(T+60)},Collar,
        SY,Colors,false,Mirror,World,Width,CollarScale);
    const float Chin=Angle==3?0.f:Portrait?-1.f:-5.f;
    // Register on the spine inside the jaw, 15 units above the collar.
    const FVector2D Socket=Collar+FVector2D((2+15)*Lean,Chin);
    const FVector2D Pin=Angle==3?Socket:Socket+Fit.Offset;
    const FColor Tone=Colors.Ink(Fit.Source.Tone,true);
    auto Dest=Out.AsBGRA8();
    // At half resolution the edge of an animated collar can move by a
    // couple of texels. Seat each column on the existing garment pixels.
    auto PixelAt=[&](int U,int V)->FColor&
    {
        return Dest[(V+Frame/4*Size)*Out.SizeX+(Mirror?Size-1-U:U)+Frame%4*Size];
    };
    constexpr int Margin=6;
    float Seam[544]={};
    for(int U=FMath::FloorToInt((Collar.X+Opening.L*SX)/Unit);U*Unit+.5f*Unit<Collar.X+Opening.R*SX;++U)
    {
        const float X=U*Unit+.5f*Unit-Collar.X;
        const float Lip=Opening.Lip(X/SX)*SY;
        float Edge=Lip;
        while(Edge<Lip+Margin)
        {
            const int V=FMath::CeilToInt((Collar.Y+Edge)/Unit-.5)-1;
            if(PixelAt(U,V).A&&PixelAt(U,V+1).A) break;
            Edge+=Unit;
        }
        Seam[U]=Edge;
    }
    for (int Y=-34;Y<=Opening.Depth*SY+Margin;Y+=Unit)
    {
        // Blend above the collar, keeping the jaw wide. Use the traced
        // bounds exactly once the neck enters the garment.
        const float Center=(2-Y)*Lean;
        const float Taper=FMath::SmoothStep(-12.f,0.f,float(Y));
        const float Left=Y<0?FMath::Lerp(Center-Fit.Radius,Opening.L*SX,Taper):Opening.L*SX;
        const float Right=Y<0?FMath::Lerp(Center+Fit.Radius,Opening.R*SX,Taper):Opening.R*SX;
        const int V=(int(Collar.Y)+Y)/Unit;
        for (int U=FMath::FloorToInt((Collar.X+Left)/Unit);U*Unit+.5f*Unit<Collar.X+Right;++U)
        {
            const float X=U*Unit+.5f*Unit-Collar.X;
            if(X<Left) continue;
            const float Side=2*(X-Left)/(Right-Left)-1.f;
            const float Row=V*Unit+.5f*Unit-Collar.Y;
            const float Edge=Y<0?0.f:Seam[U];
            if (Y>=0&&Row>=Edge) continue;
            const int Column=FMath::Clamp(FMath::FloorToInt(128+(U*Unit+.5f*Unit-Pin.X)/Fit.Scale),0,255);
            const float Under=Angle==3?0.f:(Fit.Source.Contour[Column]-158)*Fit.Scale;
            const float Distance=V*Unit+.5f*Unit-Pin.Y-Under;
            const float Shadow=FMath::Clamp((7.f+Side*2.f-Distance)/7.f,0.f,1.f);
            const float Ridge=FMath::Max(0.f,1.f-4*FMath::Abs(Side+.4f+.03f*Y));
            const float Light=.94f-.18f*Side+.09f*Ridge-.29f*Shadow-.10f*Side*Side;
            const bool Outline=X<Left+1.5f||X>Right-1.5f||(Y>=0&&Row>Edge-1);
            FColor C=Outline?FColor(58,30,32):
                FColor(Byte(Tone.R*Light),Byte(Tone.G*Light),Byte(Tone.B*Light+4*Shadow));
            if (World) C.A=134+FMath::RoundToInt(Side*3)*16;
            auto& Pixel=PixelAt(U,V);
            if (Check)
            {
                if (Pixel.A&&Y>=0) ++Check->Collar;
                if (Y==-12) Check->NeckWidth+=Unit;
                // Every column at the bottom seam must meet real fabric,
                // even if most of the opening has plenty of overlap.
                if (Y>=0&&Row+Unit>=Edge&&(!Pixel.A||!PixelAt(U,V+1).A)) ++Check->Overhang;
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
    if(Check&&Portrait&&Choice.Kind==0&&Cut==TEXT("monk"))
    {
        // Regression for slim male III–V. In the actual finished portrait,
        // both ivory lapels must be visible beside the throat. Check all
        // human faces and cuts independently of the fitted width or mask.
        bool Near=false,Far=false;
        for(int Y=6;Y<=7;++Y)
        for(int X=-24;X<24;++X)
        {
            const FColor C=PixelAt(int(Collar.X)+X,int(Collar.Y)+Y);
            if(C.A>160&&C.R>165&&C.G>145&&C.B>109&&C.R-C.G<58)
            {
                Near|=X< -2;
                Far|=X>4;
            }
        }
        Check->Lapels=Near&&Far;
    }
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
    for(int Kind=CastStudy()?9:0;Kind<Sheet.Data.Species.Num();++Kind)
    for(int Collection=0;Collection<=(Sheet.Data.Species[Kind].Domestic.IsEmpty()?0:1);++Collection)
    for(bool Male:{false,true})
    {
        Sheet.SetSpecies(Kind);
        Look.House=Collection==1;
        Sheet.SetSex(Male?TEXT("male"):TEXT("female"));
        Look.Skin=Sheet.Kind().Skin[2];
        Look.Beard=TEXT("none");
        Look.Hair=TEXT("bald");
        const int Hair=Kind>=8?24:Sheet.Styles().Find(Male?TEXT("short"):TEXT("bun"));
        if(Hair<0) return false;
        FPalette Colors(Look);
        Colors.Painted=!Sheet.Kind().Portraits.IsEmpty();
        for(int Garb=0;Garb<3;++Garb)
        {
            Look.Garb=Garb;
            if(!Art.Compose(Sheet,1)) return false;
            for(int Face=0;Face<FaceCount;++Face)
            for(int Build=0;Build<4;++Build)
            {
                if(!Build&&!Garb&&!Sheet.Kind().Coats.IsEmpty())
                {
                    const int Color=Sheet.Kind().DefaultCoats[Face+15*Collection];
                    if(!Decode(FString::Printf(TEXT("Quay/Boston/body-catfolk-%d.png"),Color),Art.StudyBody))return false;
                }
                // Include the tallest slim and shortest heavy bodies.
                static constexpr float Widths[]={92.f/110,1.f,1.05f,110.f/90};
                FChoice C{Kind,Face,24,0,Male,Build,Widths[Build]};
                const auto Jaw=FJaw::Measure(Art.Heads,C);
                const FHeadFit Fit(Jaw,C);
                const float Width=Jaw.CheekWidth(Kind)*Fit.Scale;
                const float Minimum=Jaw.CheekWidth(Kind)>=94.f?(Male?.57f:.50f):.33f;
                // Contact alone would pass an oversized head sitting on a
                // pencil-thin neck. Check the physical proportions as well.
                const bool Sized=Jaw.Bottom>132&&Width>=32&&Width<=(Male?60:57)+2*Build+(Kind==8?5:0)
                    && 2*Fit.Radius>=Minimum*Width && 2*Fit.Radius<=.75f*Width;
                auto Verify=[&](FImage& Image,int Angle,int Tile,const FImage* Portrait,const FString& Cut)
                {
                    FJoinCheck Check;
                    FMemory::Memzero(Image.RawData.GetData(),Image.RawData.Num());
                    Outfit(Image,Image.SizeX,0,Art,C,Fit,Angle,Colors,!Portrait&&Tile%2,!Portrait,Tile>=16,Garb,Tile,Portrait,Cut,&Check);
                    if(!Sized||!Check.Valid(544/Image.SizeX)||(Check.PaintedOverlap<0&&Angle!=3&&Check.NeckWidth+2<Minimum*Width))
                    {
                        if(++Errors<=12||(Kind==0&&Face==0&&(!Build||Portrait)))
                            UE_LOG(LogTemp,Warning,TEXT("Fit %s %s face %d build %d %s gear %d tile %d collar %d neck %d overhang %d lapels %d overlap %d sized %d"),
                                *Sheet.P.Species,*Look.Sex,Face,Build,*Cut,Garb,Tile,Check.Collar,Check.NeckWidth,Check.Overhang,Check.Lapels,Check.PaintedOverlap,int(Sized));
                    }
                };
                if(!Garb)
                {
                    const int Tile=int(Male)*4+Build;
                    for(const auto& Cut:Cuts)
                    {
                        Verify(Preview,1,Tile,&Cut.Value,Cut.Key);
                        ++PortraitsTested;
                    }
                    // Use a consistent garment in the visual comparison.
                    // Clean renders omit the alpha markers used by the test.
                    for(int Styled=0;Styled<2;++Styled)
                    {
                        FChoice Model=C;
                        if(Styled) Model.Hair=Hair;
                        FMemory::Memzero(Preview.RawData.GetData(),Preview.RawData.Num());
                        Outfit(Preview,544,0,Art,Model,Fit,1,Colors,false,false,false,0,Tile,&Cuts.FindChecked(TEXT("monk")),TEXT("monk"));
                        for(int Y=0;Y<Cell;++Y)
                            FMemory::Memcpy(&Grid.AsBGRA8()[((Styled*4+Build)*Cell+Y)*Grid.SizeX+Face*Cell],
                                &Preview.AsBGRA8()[(Y+(Kind==12?151:78))*544+(Kind==12?324:272)-Cell/2],Cell*sizeof(FColor));
                    }
                }
                for(int Tile=0;Tile<28;++Tile)
                {
                    const int MotionAngles[]={0,2,3};
                    Verify(World,Tile<4?Tile:MotionAngles[(Tile/4-1)%3],Tile,nullptr,FString());
                    ++Poses;
                }
            }
        }
        const FString Name=FString::Printf(TEXT("HeadFit-%s-%s.png"),Collection?TEXT("house"):*Sheet.P.Species,*Look.Sex);
        if(!FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent")/Name),Grid)) return false;
    }
    if (CastStudy())
    {
        // Check close-cut coverage on both face banks at creator and
        // mirrored travel scale. The sprite's silhouette and normals
        // must be identical to those of the underlying clean face.
        int Trims=0;
        for (int Kind=0;Kind<8;++Kind)
        {
            Sheet.SetSpecies(Kind);
            Sheet.SetSex(TEXT("male"));
            Look.Beard=TEXT("none");
            Look.Hair=TEXT("bald");
            if (!Art.Compose(Sheet,1)||Art.CachedTrims!=Kind) return false;
            const FPalette Colors(Look);
            for(int Face=0;Face<FaceCount;++Face)
            for (bool Travel:{false,true})
            {
                FImage& Image=Travel?World:Preview;
                FChoice Model{Kind,Face,24,0,true,1,1.f};
                auto Draw=[&](int Beard)
                {
                    Model.Beard=Beard;
                    FMemory::Memzero(Image.RawData.GetData(),Image.RawData.Num());
                    HeadLayers(Image,Image.SizeX,0,Art,Model,1,{272,300},Travel?.61f:1.f,Colors,Travel,Travel);
                };
                Draw(0);
                const FImage Bare=Image;
                for(int Beard:{1,13})
                {
                    Draw(Beard);
                    auto Before=Bare.AsBGRA8();
                    auto After=Image.AsBGRA8();
                    int Different=0;
                    for(int I=0;I<After.Num();++I)
                    {
                        if (After[I].A!=Before[I].A) return false;
                        Different+=After[I]!=Before[I];
                    }
                    if (Different<(Travel?1:24)) return false;
                    ++Trims;
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("CHAPTER checked %d short facial hair renders"),Trims);
    }
    UE_LOG(LogTemp,Display,TEXT("CHAPTER fit %d portraits, %d poses, %d failed"),PortraitsTested,Poses,Errors);
    return Errors==0;
}

bool FArt::Tailor(const FSheet& Sheet,int Facing,bool World)
{
    using namespace Tailoring;
    const auto& Look=Sheet.P.Look;
    const int Kind=Sheet.Data.Species.IndexOfByPredicate([&](const auto& K){return K.Id==Sheet.P.Species;});
    if (Kind<0||(Kind>8&&!CastStudy())) return false;
    const bool Male=Look.Sex==TEXT("male");
    const int Garb=Sheet.Outfit();
    const auto Faces=Sheet.Faces(),Styles=Sheet.Styles(),Beards=Sheet.Beards();
    // UI indices are contiguous. The saved name selects the original
    // one-based sprite slot, including after a style has been retired.
    auto BeardSlot=[&](const FString& Name)
    {
        if(Name==TEXT("none")) return 0;
        const int Index=Sheet.Harbor.Beards.Find(Name);
        return Index==INDEX_NONE?INDEX_NONE:Index+1;
    };
    const int Build=Look.Build<97?0:Look.Build<103?1:Look.Build<107?2:3;
    FChoice Choice{Kind,Faces.Find(Look.Face),Kind>=8?24:Styles.Find(Look.Hair),
        BeardSlot(Look.Beard),Male,Build,float(Look.Build)/Look.Height};
    if(Faces.Num()!=FaceCount||Styles.Num()>25||Beards.Num()>MaxBeardChoices||Choice.Face<0||Choice.Hair<0||
        Choice.Beard<0||!Beards.Contains(Look.Beard))
    {
        UE_LOG(LogTemp,Error,TEXT("Tailor selection %s %s %s %s %s"),*Sheet.P.Species,*Look.Sex,*Look.Face,*Look.Hair,*Look.Beard);
        return false;
    }
    auto Get=[](const FString& Name,FImage& Dest,int Cols,int Rows,int Size=256)
    {
        return Decode(TEXT("Quay/")+Name+TEXT(".png"),Dest)&&Dest.SizeX==Cols*Size&&Dest.SizeY==Rows*Size;
    };
    const auto& Species=Sheet.Kind();
    const FString HeadId=Look.House?TEXT("house"):Sheet.P.Species;
    int Coat=Look.Coat;
    if(!Coat&&!Species.DefaultCoats.IsEmpty()) Coat=Species.DefaultCoats[Choice.Face+(Look.House?15:0)];
    const FString Dye=Coat?FString::Printf(TEXT("-%d"),Coat):FString();
    const FString FaceDye=Look.Coat?Dye:FString();
    const FString CacheId=HeadId+Dye+TEXT("/")+FaceDye;
    if(CachedHeads!=Kind||CachedStudy!=CacheId)
    {
        CachedHeads=-1;
        if(!Get(TEXT("Boston/base-")+HeadId+FaceDye,Heads,6,5)) return false;
        if(Kind>=9&&!Get(TEXT("Boston/rear-")+HeadId+FaceDye,StudyRear,6,5))return false;
        if(Species.OwnBody)
        {
            if(!Get(TEXT("Boston/body-")+Sheet.P.Species+Dye,StudyBody,4,6,272))return false;
        }
        else StudyBody=FImage();
        if(Kind==7&&(!Get(TEXT("Boston/horns"),Horns,6,5)||!Get(TEXT("Boston/reverse-horns"),RearHorns,6,5)))return false;
        CachedHeads=Kind;
        CachedStudy=CacheId;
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
    const bool Jaws=Male&&Kind<8&&(!World||Choice.Beard>0);
    const bool AllFaces=!World&&Choice.Beard>0;
    if(Jaws&&CastStudy()&&CachedTrims!=Kind)
    {
        CachedTrims=-1;
        if(!Decode(TEXT("Quay/Boston/trims-")+Sheet.P.Species+TEXT(".png"),StudyTrims)||
            StudyTrims.SizeX!=2*112||StudyTrims.SizeY!=FaceCount*72)return false;
        CachedTrims=Kind;
    }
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
    Colors.Painted=!Sheet.Kind().Portraits.IsEmpty();
    const auto Jaw=FJaw::Measure(Heads,Choice);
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
        Outfit(Atlas,Size,1,*this,Choice,Fit,1,Colors,false,false,false,0,4*int(Male)+Build,&ClassKit,Cut);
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
        for(int I=0;I<Beards.Num();++I){auto C=Choice;C.Beard=BeardSlot(Beards[I]);Icon(BeardStart+I,C);}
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
        // Turtlefolk have a forward shell opening 25 pixels below the
        // upright nape. Check the same 32 rows around their actual joint.
        const int JoinStart=Kind==12?107:82;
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
                if (Y>=JoinStart&&Y<JoinStart+32&&Width<4) {UE_LOG(LogTemp,Error,TEXT("Tailor join %s %s %d %d %d"),*Sheet.P.Species,*Look.Sex,Garb,I,Y);return false;}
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
