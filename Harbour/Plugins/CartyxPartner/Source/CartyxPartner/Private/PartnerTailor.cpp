#include "PartnerArt.h"
#include "PartnerAnchors.inl"
#include "ImageUtils.h"

namespace Crew
{
bool FClassGarment::Load(const FString& Cut)
{
    Exposure=FImage();
    if(!Decode(TEXT("Quay/Boston/class-")+Cut+TEXT(".png"),Art)||Art.SizeX!=4*384||Art.SizeY!=2*384) return false;
    FImage Map;
    if(!Decode(TEXT("Quay/Boston/dyes-")+Cut+TEXT(".png"),Map)||Map.SizeX!=Art.SizeX||Map.SizeY!=Art.SizeY) return false;
    Materials.SetNumUninitialized(Art.SizeX*Art.SizeY);
    const auto Texels=Map.AsBGRA8();
    for(int I=0;I<Materials.Num();++I) Materials[I]=Texels[I].R/48;
    if(Cut!=TEXT("barbarian")&&Cut!=TEXT("monk")) return true;
    return Decode(TEXT("Quay/Boston/skin-")+Cut+TEXT(".png"),Exposure)&&Exposure.SizeX==640&&Exposure.SizeY==420;
}

namespace Tailoring
{
static uint8 Byte(float V){return uint8(FMath::Clamp(V+.5f,0.f,255.f));}
struct FPalette
{
    bool Painted=false;
    FColor Skin,Hair,Eye,Cloth;
    const FColor* Exposure=nullptr;
    enum ERegion { Original, Upper, Pants, Cloak, Belt };
    FColor Swatch[5]={};
    bool Custom=false;
    const uint8* Materials=nullptr;
    int Kit=0,Pose=0,Body=-1,Design=0,Step=0;
    void Fabric(const FClassGarment* Portrait,int Tile,int Garb)
    {
        Kit=Garb;
        Pose=Tile;
        if(Portrait) Materials=Portrait->Materials.GetData()+Tile/4*384*1536+Tile%4*384;
    }
    enum class EPlate { Plain, Silver, Gilt };
    EPlate Plate=EPlate::Plain;
    void SetPlate(const FString& Job)
    {
        Plate=Job==TEXT("paladin")?EPlate::Gilt:Job==TEXT("cleric")?EPlate::Silver:EPlate::Plain;
    }
    explicit FPalette(const FPartnerLook& L):
        Skin(FColor::FromHex(L.Skin)), Hair(FColor::FromHex(L.HairColor)),
        Eye(FColor::FromHex(L.EyeColor)),Cloth(FColor::FromHex(L.Cloth))
    {
        int I=0;
        for(const auto* Code:{&L.UpperDye,&L.PantsDye,&L.CloakDye,&L.BeltDye})
        {
            ++I;
            Swatch[I]=Code->IsEmpty()?FColor::Transparent:FColor::FromHex(*Code);
            Custom|=Swatch[I].A!=0;
        }
    }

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
    // Each travel cut has a different teal material. The cloak on the
    // coat is tan leather, while the steel and leather kits mark it teal.
    // Follow the moving waist relative to the registered collar.
    int Travel(FColor C,int X,int Y) const
    {
        const int Row=Pose/4;
        const bool Side=Row==2||Row==5||Pose==2;
        const int U=X-192+(Side?(Row==5?27:9):0);
        const int V=Y-60,Waist=(Kit==0?102:Kit==1?91:96)+(Row>=4?6:0);
        const int D=V-Waist-(Side?0:U/12);
        const bool Teal=C.G>C.R+3&&C.B>C.R,Leather=C.R>C.G+6&&C.G>C.B+2;
        if(Teal) return Kit?Cloak:Upper;
        if(!Kit&&V<54&&Leather) return Cloak;
        if(FMath::Abs(U)<(Side?29:41)&&FMath::Abs(D)<9&&Leather) return Belt;
        if(V>(Row>=4?199:190)||(C.R>200&&C.G>173&&C.B>137)) return Original;
        if(D>(Kit?40:23)&&FMath::Abs(U)<(Side?82:49)&&C.R<C.G+31&&C.G<C.B+19) return Pants;
        if(D<35&&(!Kit?!Leather:Kit==1?!Leather:Leather)) return Upper;
        return Original;
    }
    // Landmarks on the painted 272px bodies, relative to the neck at
    // (136,88). A turtle's near arm moves in front of the shell, while
    // the sash swings independently from its anchor on the belt.
    int ShellRegion(FColor C,int U,int V) const
    {
        struct FSeam { int Shoulder,Elbow,Hip,Waist,Tie; };
        // Portrait, stride and rear. Shoulder, elbow and hip follow the
        // inner rim of the carapace at depths 15, 37 and 65.
        static constexpr FSeam Edges[][3]={
            {{9,-16,-34,67,17},{14,-17,-39,66,-2},{26,25,20,69,0}},
            {{9,-14,-31,68,20},{14,-13,-38,64,10},{25,22,21,70,0}},
            {{12,-19,-34,69,0},{12,-17,-33,69,0},{19,19,18,81,0}},
            {{16,-6,-19,61,0},{15,-5,-18,61,0},{22,21,16,63,0}}
        };
        const auto& Edge=Edges[Design][Pose];
        const bool Rear=Pose==2;
        const int Rise=V-Edge.Waist;
        const float Rim=V<37?FMath::Lerp(float(Edge.Shoulder),float(Edge.Elbow),FMath::Clamp((V-15)/22.f,0.f,1.f)):
            FMath::Lerp(float(Edge.Elbow),float(Edge.Hip),FMath::Clamp((V-37)/28.f,0.f,1.f));
        const int Left=Design==3?-24:Design==2?-41:-33;
        if(V<19&&U>15)return Original;
        if(Rear?Rise< -4&&U>=Left&&U<Rim:V<78&&U<Rim)
            return Design>=2&&V<18?Pants:Cloak;
        if(Design<2&&Rise>0&&Rise<44)
        {
            const int Offset=Rear?0:Pose?(Step%2?3:-3):0;
            const int Sway=Pose==1&&!(Step%2)?-Rise/5:Rise/20;
            if(FMath::Abs(U-Edge.Tie-Offset-Sway)<(Rear?6:Pose?10:7)&&
               (Design?C.B>C.R:C.R>C.G+12))return Pants;
        }
        if(FMath::Abs(Rise)<(Design==3?4:7)&&U>=(Rear?Left:-12)&&U<(Rear?18:24)&&
           (C.R>C.G+9||C.B>C.R+5)) return Belt;
        if(Rear||V<30||Rise>=-6||U>22||U< -4) return Original;
        // Keep the brown diagonal harness in its original leather.
        if(Design<2&&FMath::Abs(U+V-52)<6) return Original;
        if(Design>=2||C.R>C.G+9||C.G>C.B+7)return Upper;
        return Original;
    }
    int Anatomy(FColor C,int X,int Y) const
    {
        const int U=X-136,V=Y-88;
        if(Body==9)
        {
            // Follow the breeches only as far as the cuff. The tail
            // curves behind the near leg on the left of each drawing.
            const int Cuff=Pose==0?100:Pose==2?92:(Step%2?96:99);
            const int Left=Pose==0?-19:Pose==2?-16:-24;
            if(V<62||V>=Cuff||U<Left||U>21)return Original;
            if(Pose!=0&&U< -10&&V>77&&C.R>C.B+55)return Original;
            return Pants;
        }
        if(Body==14)
        {
            if(V<10) return Original;
            const int Radius=Design%2?17:31;
            if(V<96&&FMath::Abs(U)>Radius) return Cloak;
            if(V>=(Design%2?54:68)&&V<(Design%2?70:82)) return Belt;
            return V>=70?Pants:Upper;
        }
        if(Body==12)return ShellRegion(C,U,V);
        if(V<7||V>97) return Original;
        if(C.G>C.R+2||(C.R>C.G*1.45f&&C.B>C.G*.78f)) return Cloak;
        if(FMath::Abs(U)>23||C.R<=C.G+6)return Original;
        return V<50?Upper:V<61?Belt:Pants;
    }
    // Coordinates are from the original design tile, so collar easing,
    // character scale and mirroring cannot move skin onto the clothing.
    FColor GarmentInk(FColor C,int X,int Y) const
    {
        if(Exposure&&X>=112&&X<272&&Y>=60&&Y<270)
        {
            const int Level=Exposure[(Y-60)*640+X-112].R;
            if(Level)
            {
                // Match the rendered cheek midtone. Let drawn muscle
                // contours darken and highlights warm the same palette.
                const float Light=Level/160.f;
                const float Warm=FMath::Max(Light-1.f,0.f);
                return FColor(Byte(Skin.R*Light+8*Warm),Byte(Skin.G*Light+5*Warm),Byte(Skin.B*Light+3*Warm));
            }
        }
        if(Custom)
        {
            const int Zone=Body>=0?Anatomy(C,X,Y):Materials?Materials[Y*1536+X]:Travel(C,X,Y);
            if(Zone>0&&Zone<=Belt&&Swatch[Zone].A)
            {
                const float Mid=Body==14?125.f:Zone==Pants?76.f:Zone==Belt?84.f:97.f;
                return Dye(C,Swatch[Zone],Mid);
            }
        }
        if(Body>=0) return C;
        // The steel patterns share a cut. Preserve leather and cloth
        // while giving the two orders their own metal finish.
        if(Plate!=EPlate::Plain&&C.R>38&&FMath::Abs(int(C.R)-C.B)<32&&FMath::Abs(int(C.G)-C.B)<20)
            return Dye(C,Plate==EPlate::Gilt?FColor(196,144,60):FColor(163,183,203),137);
        return Ink(C,false);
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

static float Edge(const Anchors::FMark* Points,int Count,float X)
{
    if(X<=Points[0].X) return Points[0].Y;
    for(int I=1;I<Count;++I)
    {
        const auto A=Points[I-1],B=Points[I];
        if(X<=B.X) return FMath::Lerp(float(A.Y),float(B.Y),(X-A.X)/(B.X-A.X));
    }
    return Points[Count-1].Y;
}

// Clip in the head's original coordinates, before mirroring or reducing
// resolution. Hair, horns and whiskers have independent silhouettes.
struct FClip
{
    // The feline underlayer supplies the breeches, tail and
    // hocks. Trim away the original vest, sleeves and resting hands.
    int CatPose=-1,CatHem=0;
    const Anchors::FSkull* Skull=nullptr;
    const Anchors::FFringe* Foreground=nullptr;
    const Anchors::FLock* Lock=nullptr;
    const Anchors::FFringe* HairFit=nullptr;
    bool ShortLining=false;
    bool Keep(float X,float Y,float SkullX,float SkullY) const
    {
        if(CatPose>=0)
        {
            const float U=X-136;
            if(Y<145) return false;
            if(CatPose==0) return (Y>=177&&U<22)||(U>=-18&&U<21)||Y>190;
            if(CatPose==2) return Y>=170||(U>=-21&&U<18);
            return Y>=169||(U>=-22&&U<13);
        }
        if(CatHem)
        {
            // Keep split tabards longer at the sides than between the legs.
            const float Wing=FMath::Clamp((FMath::Abs(X-192)-19)*1.3f,0.f,39.f);
            return Y<60+CatHem+Wing;
        }
        if(Skull&&!Skull->Clean&&X<Skull->Jaw[Skull->Count-1].X&&
            !(Skull->PreserveRear&&X<Skull->Jaw[0].X)&&Y>=Edge(Skull->Jaw,Skull->Count,X)) return false;
        if(Foreground)
        {
            const int U=int(X);
            return U>=0&&U<210&&Y>=Foreground->Edge[U]&&Y<Foreground->End[U];
        }
        if(Lock)
            for(int I=0;I<Lock->Count;++I)
            {
                const auto& R=Lock->Omit[I];
                if(X>=R[0]&&X<R[0]+R[2]&&Y>=R[1]&&Y<R[1]+R[3]) return false;
            }
        if(ShortLining)
        {
            static constexpr Anchors::FMark Tips[]={{81,140},{86,136},{89,138},{96,133},{98,135},{110,127}};
            return SkullY<Edge(Tips,UE_ARRAY_COUNT(Tips),SkullX);
        }
        return true;
    }
};

// Fit the garment panels to a dwarf skeleton, in collar-relative pixels.
// The neckline, belt, crotch, ankle and sole stay registered independently.
// The last third of the clothed body is leg and boot, as in dwarf-walk.
struct FDwarfPattern
{
    int Build,Angle;
    bool Male,Portrait;
    int MotionTile;
    float SourceY(float Y,float Scale) const
    {
        const float Ankle=260.f-FSheet::DwarfDrop/Scale-32.f;
        if(Y<=20) return Y;
        if(Y<=59) return 20+(Y-20)*53/39;
        if(Y<=91) return 73+(Y-59)*34/32;
        if(Y<=119) return 107+(Y-91)*49/28;
        if(Y<=Ankle) return 156+(Y-119)*66/(Ankle-119);
        return 222+(Y-Ankle)*38/32;
    }
    // Extra room on each side of the center seam. The arms travel
    // out with the shoulder. Leave room for a projecting belly in profile.
    float Allowance(float Y) const
    {
        constexpr float Chest[]={-2,1,7,8},Waist[]={-3,2,0,8};
        const float Shoulder=FMath::SmoothStep(20.f,47.f,Y);
        const float Belt=FMath::SmoothStep(48.f,90.f,Y);
        const float Leg=FMath::SmoothStep(130.f,215.f,Y);
        const float Size=(Portrait?3.f:9.f)+(Male?0.f:4.f)+(Angle==2?6.f:0.f);
        const float Body=Size+FMath::Lerp(Chest[Build],Waist[Build]+1.f,Belt);
        return Shoulder*FMath::Lerp(Body,3.f+Build,Leg);
    }
    float SourceX(float X,float Y,float Extra) const
    {
        if(Extra<=0) return X;
        const float D=FMath::Abs(X);
        const float Side=Angle==2?(X>0?1.3f:.7f):1.f;
        const float Panel=Extra*Side;
        const float Offset=Panel*FMath::Clamp((D-9)/(38+Panel),0.f,1.f);
        const float Seam=X<0?X+Offset:X-Offset;
        if(MotionTile<4||Angle!=2) return Seam;
        // The two boots swing on either side of the pelvis. Shorten
        // the gap at contact without narrowing the calves or toes.
        const float Center=MotionTile>=16?-22.f:-10.f;
        const float Limb=X-Center;
        const float Gap=MotionTile%2?0.f:24.f*FMath::Clamp(Limb/23.f,-1.f,1.f);
        const float Leg=Center+.86f*Limb+Gap;
        const float Sleeve=FMath::Lerp(Seam,X,FMath::SmoothStep(28.f,106.f,D));
        return FMath::Lerp(Sleeve,Leg,FMath::SmoothStep(146.f,212.f,Y));
    }
};

// Secondary motion parameters for 8-frame walk/run head bob & pitch,
// trailing hair bounce & wind sweep, and travelling cloak/cape billow wave.
struct FLayerMotion
{
    int GaitStep=-1;
    bool Running=false;
    int Angle=0;
    float HeadAngleRad=0.f;
    bool IsHair=false;
    bool IsCape=false;
    bool OddFrame=false;
};

static void Layer(FImage& Out,int Size,int Frame,const FImage& Source,FIntRect Crop,
    FVector2D Pivot,FVector2D At,float Scale,const FPalette& Palette,bool Head,bool Mirror,bool World,
    float Width=1.f,float CollarScale=1.f,bool BlendHair=false,const FClip* Clip=nullptr,const FDwarfPattern* Pattern=nullptr,
    const FLayerMotion* Motion=nullptr)
{
    // Work in a 544-unit design square. The travel atlas uses half that resolution.
    const float Ratio=544.f/Size;
    const int X0=(Frame%4)*Size,Y0=(Frame/4)*Size;
    auto Src=Source.AsBGRA8();
    auto Dest=Out.AsBGRA8();
    const float ScaleX=Scale*Width;
    const int Pad=Motion&&(Motion->IsHair||Motion->IsCape||FMath::Abs(Motion->HeadAngleRad)>0.001f)?18:0;
    const int L=FMath::Max(0,int((At.X+(Crop.Min.X-Pivot.X)*ScaleX)/Ratio)-Pad);
    const int R=FMath::Min(Size,1+int((At.X+(Crop.Max.X-Pivot.X)*ScaleX)/Ratio)+Pad);
    const int T=FMath::Max(0,int((At.Y+(Crop.Min.Y-Pivot.Y)*Scale)/Ratio)-Pad);
    const int B=FMath::Min(Size,1+int((At.Y+(Crop.Max.Y-Pivot.Y)*Scale)/Ratio)+Pad);
    const float HeadAng=Head&&Motion?Motion->HeadAngleRad:0.f;
    const bool HasHeadRot=FMath::Abs(HeadAng)>0.001f;
    const float CosH=HasHeadRot?FMath::Cos(HeadAng):1.f;
    const float SinH=HasHeadRot?FMath::Sin(HeadAng):0.f;
    const bool HairFx=Head&&Motion&&Motion->IsHair&&Motion->Running&&Motion->GaitStep>=0;
    const bool GarmentFx=!Head&&Motion&&Motion->GaitStep>=0;
    const float GaitPhase=Motion&&Motion->GaitStep>=0?Motion->GaitStep*UE_PI*.5f:0.f;
    const float StridePhase=Motion&&Motion->GaitStep>=0?Motion->GaitStep*UE_PI*.25f:0.f;
    for (int Y=T;Y<B;++Y)
    {
        const double BaseRow=((Y+.5f)*Ratio-At.Y)/Scale;
        for (int X=L;X<R;++X)
        {
            double Row=BaseRow;
            double Sample=((X+.5f)*Ratio-At.X)/ScaleX;
            if (HasHeadRot)
            {
                // Rotate head & accessories crisply around the skull/jaw pivot.
                const double RX=Sample*Width;
                const double RY=Row;
                Sample=(RX*CosH+RY*SinH)/Width;
                Row=-RX*SinH+RY*CosH;
            }
            if (HairFx)
            {
                // Trailing hair bounce & wind sweep when running; strictly anchored
                // to the forehead, crown and ears (Loose==0 near scalp).
                const float SX=float(Sample*Width);
                const float SY=float(Row+62.0); // relative to crown center
                const float Dist=FMath::Sqrt(SX*SX+SY*SY);
                float Loose=FMath::SmoothStep(24.f,76.f,Dist);
                if (Motion->Angle==2)
                {
                    // Emphasize trailing locks behind the ear/nape on side view
                    const float Back=FMath::SmoothStep(6.f,-18.f,SX);
                    const float Hang=FMath::SmoothStep(8.f,44.f,SY);
                    Loose*=FMath::Max(Back,Hang*.85f);
                    if (Loose>0.01f)
                    {
                        const float HPhase=GaitPhase-1.15f-Dist*.042f;
                        const float SweepX=-(4.8f+5.0f*FMath::Sin(HPhase))*Loose;
                        const float BounceY=(4.8f*FMath::Cos(HPhase)-2.2f)*Loose;
                        Sample-=SweepX/Width;
                        Row-=BounceY;
                    }
                }
                else
                {
                    const float Outer=FMath::SmoothStep(18.f,44.f,FMath::Abs(SX));
                    const float Hang=FMath::SmoothStep(12.f,48.f,SY);
                    Loose*=FMath::Max(Outer,Hang*.8f);
                    if (Loose>0.01f)
                    {
                        const float HPhase=GaitPhase-1.10f-Dist*.038f;
                        const float Sign=SX>=0.f?1.f:-1.f;
                        const float SwayX=(4.2f*FMath::Sin(StridePhase-.8f)+Sign*2.4f*FMath::Sin(HPhase))*Loose;
                        const float BounceY=(4.4f*FMath::Cos(HPhase)-2.0f)*Loose;
                        Sample-=SwayX/Width;
                        Row-=BounceY;
                    }
                }
            }
            if (GarmentFx)
            {
                // Odd-frame stride absorb/push-off synthesis & forward run lean.
                const bool PushOff=(Motion->GaitStep%4)==3;
                if (Motion->OddFrame)
                {
                    if (Row>96.0)
                    {
                        const float LegT=FMath::SmoothStep(96.f,248.f,float(Row));
                        const float Stretch=Motion->Running?(PushOff?1.032f:.972f):(PushOff?1.014f:.986f);
                        Row=96.0+(Row-96.0)/Stretch;
                        if (Motion->Angle==2)
                        {
                            const float Shear=Motion->Running?(PushOff?.052f:-.040f):(PushOff?.024f:-.020f);
                            Sample-=(Row-96.0)*Shear*LegT;
                        }
                    }
                    else if (Motion->Angle==2&&Row>4.0)
                    {
                        const float Lean=Motion->Running?(PushOff?.044f:.028f):.014f;
                        const float TorsoT=FMath::SmoothStep(96.f,10.f,float(Row));
                        Sample-=(96.0-Row)*Lean*TorsoT;
                    }
                }
                // Travelling cape / cloak / coat-tail billow wave anchored at the collar.
                if (Motion->IsCape&&Row>14.0&&Row<244.0)
                {
                    const float U=float(Sample);
                    const float V=float(Row);
                    const float Below=FMath::SmoothStep(14.f,58.f,V)*FMath::SmoothStep(246.f,206.f,V);
                    const float Dist=FMath::Sqrt(U*U+V*V);
                    const float Amp=Motion->Running?1.0f:.34f;
                    if (Motion->Angle==2)
                    {
                        // Trailing cloak/cape behind torso (-X side facing right)
                        const float Trail=FMath::SmoothStep(2.f,-26.f,U)*Below;
                        if (Trail>0.01f)
                        {
                            const float WPhase=GaitPhase-Dist*.048f;
                            const float DX=-(5.2f+6.8f*FMath::Sin(WPhase))*Trail*Amp;
                            const float DY=-(2.8f+4.4f*FMath::Cos(WPhase))*Trail*Amp;
                            Sample-=DX;
                            Row-=DY;
                        }
                    }
                    else
                    {
                        // Outer cloak flare & hem sway on front and rear views
                        const float Edge=FMath::SmoothStep(22.f,56.f,FMath::Abs(U))*Below;
                        const float Hem=FMath::SmoothStep(126.f,184.f,V)*FMath::SmoothStep(246.f,208.f,V);
                        const float Mask=FMath::Max(Edge,Hem*.55f);
                        if (Mask>0.01f)
                        {
                            const float WPhase=GaitPhase-Dist*.044f;
                            const float Sign=U>=0.f?1.f:-1.f;
                            const float DX=(Sign*(2.8f+3.4f*FMath::Sin(WPhase))+3.4f*FMath::Sin(StridePhase-Dist*.025f))*Mask*Amp;
                            const float DY=-(2.4f+3.4f*FMath::Cos(WPhase))*Mask*Amp;
                            Sample-=DX;
                            Row-=DY;
                        }
                    }
                }
            }
            const double SourceY=Pivot.Y+(Pattern?Pattern->SourceY(Row,Scale):Row);
            const float Extra=Pattern?Pattern->Allowance(SourceY-Pivot.Y):0.f;
            int V=FMath::FloorToInt(SourceY);
            if (V<Crop.Min.Y||V>=Crop.Max.Y) continue;
            // Give a broad neck a matching opening. The adjustment ends at
            // the upper lapel, leaving the shoulders and head unchanged.
            const float Ease=CollarScale>1.f?(1.f-1.f/CollarScale)*(1.f-FMath::SmoothStep(18.f,40.f,float(V-Pivot.Y))):0.f;
            if(Pattern) Sample=Pattern->SourceX(Sample,SourceY-Pivot.Y,Extra);
            if(Ease>0) Sample*=1.f-Ease*(1.f-FMath::SmoothStep(19.f,42.f,float(FMath::Abs(Sample))));
            double SourceX=Pivot.X+Sample;
            const double SkullX=128+Sample*Width;
            if(Clip&&Clip->HairFit)
            {
                // Snap on the skull grid first. Sampling directly in
                // hair space puts locks a pixel across some gnome ears.
                SourceX=Crop.Min.X+(FMath::FloorToInt(SkullX)+.5-Clip->HairFit->Left)/Width;
            }
            int U=FMath::FloorToInt(SourceX);
            if (U<Crop.Min.X||U>=Crop.Max.X) continue;
            if(Clip&&!Clip->Keep(SourceX-Crop.Min.X,SourceY-Crop.Min.Y,SkullX,158+SourceY-Pivot.Y)) continue;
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
            C=Head?Palette.Ink(C,true):Palette.GarmentInk(C,U-Crop.Min.X,V-Crop.Min.Y);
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
    int Design=-1;
    bool Dwarf() const {return Kind==2;}
    int PortraitTile() const {return 4*int(Male)+(Dwarf()?3:Build);}
    int Raw() const {return Face/3*6+Face%3+(Male?0:3);}
    int Rear() const {return (Kind==7?0:Kind)*2+int(!Male);}
};

// Portrait and travel use exactly the same source-space landmarks. Four
// species have a painted neck in the body instead of an open garment.
static const Anchors::FSkull* SkullFor(FChoice C)
{
    // Match the catalog order, including the optional cast study.
    static constexpr int8 Rows[]={0,1,2,3,4,5,6,7,8,-1,9,-1,-1,10,-1};
    const int Row=Rows[C.Kind];
    return Row<0?nullptr:&Anchors::Skulls[Row][int(C.Male)][C.Face];
}

struct FHeadFit
{
    const Anchors::FSkull* Skull;
    const Anchors::FCut& Cut;
    const FColor* Face;
    int Stride;
    float Scale;
    FColor Tone;
    FHeadFit(const FImage& Heads,FChoice C,const FPalette& Colors):
        Skull(SkullFor(C)),Cut(Anchors::Cuts[C.PortraitTile()]),
        Face(Heads.AsBGRA8().GetData()+C.Raw()/6*256*Heads.SizeX+C.Raw()%6*256),
        Stride(Heads.SizeX)
    {
        if(!Skull)
        {
            // Preserve the scale of the complete shell, chassis, feather
            // and cat drawings. Their neck is painted onto each body pose.
            auto Span=[&](int Y)
            {
                int Longest=0,Run=0;
                for(int X=0;X<256;++X)
                {
                    Run=Face[Y*Stride+X].A>=160?Run+1:0;
                    Longest=FMath::Max(Longest,Run);
                }
                return Longest;
            };
            const float Breadth=.5f*(Span(120)+Span(132));
            const float Nominal=(C.Male?.66f:.64f)+.01f*FMath::Min(C.Build,2);
            Scale=FMath::Clamp(((C.Male?59.f:56.f)+2*C.Build)/FMath::Max(Breadth,1.f),Nominal*.82f,Nominal);
            return;
        }
        Scale=Cut.Scale*Skull->Scale/10000.f;
        // Sample the cheek before adding hair. Select the same upper
        // midtone as the web reference, excluding shadows and highlights.
        TArray<FColor,TInlineAllocator<676>> Cheek;
        // Painted Goblin whiskers extend over the lower cheek. Sample
        // olive skin below the eye, avoiding silver or dark beard pixels.
        const bool Goblin=C.Kind==10;
        for(int Y=Goblin?104:111;Y<(Goblin?125:137);++Y)
        for(int X=Goblin?123:111;X<(Goblin?145:137);++X)
        {
            const FColor C0=Face[Y*Stride+X];
            if(C0.A<160) continue;
            if(Goblin?(C0.G<C0.B+32||C0.R>C0.G+52):(!Colors.Painted&&!FPalette::Complexion(C0))) continue;
            Cheek.Add(Colors.Ink(C0,true));
        }
        Cheek.StableSort([](FColor A,FColor B){return A.R<B.R;});
        Tone=Cheek.IsEmpty()?Colors.Skin:Cheek[Cheek.Num()*3/5];
    }
};

static void Locks(FImage& Out,int Size,int Frame,const FImage& Sheet,FChoice C,FVector2D Pin,
    float Scale,const FPalette& Colors,bool Mirror,bool World,bool Behind,const FLayerMotion* Motion=nullptr)
{
    const int X=256*(C.Hair%6),Y=256*(C.Hair/6);
    FClip Clip;
    float Width=1.f,Left=-12.f,Up=20.f;
    if(C.Kind==4)
    {
        const auto& Fringe=Anchors::Gnome[int(C.Male)][C.Face];
        Clip.HairFit=&Fringe;
        Clip.Lock=&Anchors::Locks[int(C.Male)][C.Hair];
        Width=Fringe.Width/256.f;
        Left=Fringe.Left;
        Up=Clip.Lock->Up+(C.Face>=9?4:0);
    }
    Clip.ShortLining=Behind&&C.Male&&C.Hair==14;
    FLayerMotion HairM=Motion?*Motion:FLayerMotion{};
    if(Motion&&Motion->Running&&C.Kind!=4) HairM.IsHair=true;
    Layer(Out,Size,Frame,Sheet,{X,Y,X+256,Y+256},{X+(128-Left)/Width,Y+158+Up},
        Pin,Scale,Colors,true,Mirror,World,Width,1.f,false,&Clip,nullptr,Motion?&HairM:nullptr);
}

// Map any of the 48 beard IDs cleanly to the 8 straight-ahead front-facing beard archetypes:
// 0=Stubble, 1=Mustache, 2=Goatee/VanDyke, 3=Short boxed, 4=Medium full, 5=Long pointed, 6=Heavy dwarf, 7=Braided dwarf
static int FrontBeardArchetype(int BeardId)
{
    if (BeardId<=0) return -1;
    if (BeardId==1||BeardId==2) return 0; // Stubble
    if (BeardId>=3&&BeardId<=14) return 1; // Mustaches
    if (BeardId>=15&&BeardId<=24) return 2; // Goatees / chin tufts
    if (BeardId>=25&&BeardId<=31) return 3; // Short boxed / mutton / full
    if (BeardId>=32&&BeardId<=35) return 4; // Medium full
    if (BeardId>=36&&BeardId<=40) return 5; // Long pointed
    if (BeardId>=41&&BeardId<=44) return 6; // Heavy dwarf
    return 7; // Braided / ornate dwarf
}

static void HeadLayers(FImage& Out,int Size,int Frame,const FArt& Art,FChoice C,
    int Angle,FVector2D Pin,float Scale,const FPalette& Colors,bool Mirror,bool World,const FLayerMotion* Motion=nullptr)
{
    const bool BackView=Angle==3;
    const bool FrontView=Angle==0&&!Colors.Painted&&Art.FrontBare.SizeX>0;
    const bool Dragon=C.Kind==8;
    auto Part=[&](const FImage& Sheet,int Index,int Cols,const FClip* Clip=nullptr,bool HairPart=false)
    {
        if(Index<0) return;
        const int X=256*(Index%Cols),Y=256*(Index/Cols);
        FLayerMotion Local=Motion?*Motion:FLayerMotion{};
        Local.IsHair=HairPart&&Motion&&Motion->Running;
        Layer(Out,Size,Frame,Sheet,{X,Y,X+256,Y+256},FVector2D(X+128,Y+158),Pin,Scale,Colors,true,Mirror,World,1.f,1.f,false,Clip,nullptr,Motion?&Local:nullptr);
    };
    const int Raw=C.Raw();
    FClip FaceClip;
    FaceClip.Skull=SkullFor(C);
    if(Colors.Painted)
    {
        Part(BackView?Art.StudyRear:Art.Heads,Raw,6,BackView?nullptr:&FaceClip,BackView);
        return;
    }
    const bool Hair=C.Hair<24&&!Dragon;
    const bool Tiefling=C.Kind==7;
    if(BackView)
    {
        Part(Art.Bare,C.Rear(),6);
        if(Hair) {Part(Art.RearHair,C.Hair,6,nullptr,true);Part(Art.RearFill,C.Hair,6,nullptr,true);}
        if(Tiefling) Part(Art.RearHorns,Raw,6);
        return;
    }
    if(FrontView)
    {
        // True straight-ahead front-facing head looking directly at the camera (both eyes forward!)
        const int FrontCell=C.Kind*2+int(!C.Male);
        Part(Art.FrontBare,FrontCell,6);
        if(Hair&&Art.FrontHair.SizeX>0) Part(Art.FrontHair,C.Hair,6,nullptr,true);
        if(C.Male&&!Dragon&&C.Beard>0&&Art.FrontBeards.SizeX>0)
        {
            const int Arch=FrontBeardArchetype(C.Beard);
            if(Arch>=0) Part(Art.FrontBeards,Arch,4);
        }
        return;
    }
    Part(Art.Heads,Raw,6,&FaceClip);
    if(Hair)
    {
        Locks(Out,Size,Frame,Art.HairLayer,C,Pin,Scale,Colors,Mirror,World,false,Motion);
        if(C.Kind==4)
        {
            FaceClip.Foreground=&Anchors::Gnome[int(C.Male)][C.Face];
            Part(Art.Heads,Raw,6,&FaceClip);
        }
    }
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
                Pin,Scale,Colors,true,Mirror,World,1.f,1.f,true,nullptr,nullptr,Motion);
        }
        else
        {
            const int X=(C.Face%3*6+Index%6)*160,Y=(C.Face%9/3*8+Index/6)*168;
            Layer(Out,Size,Frame,C.Face>=9?Art.ExtraWhiskers:Art.Whiskers,{X,Y,X+160,Y+168},FVector2D(X+66,Y+69),
                Pin,Scale,Colors,true,Mirror,World,1.f,1.f,false,nullptr,nullptr,Motion);
        }
    }
    if(Tiefling&&Hair) Part(Art.Horns,Raw,6);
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
            const auto& A=Anchors::Cuts[Tile];
            return {float(A.Back.X),float(A.Back.Y),float(A.V.X),float(A.V.Y),float(A.Front.X),float(A.Front.Y)};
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
    static FNeckline Gear(int Garb,int Angle,bool Male,int Tile)
    {
        if(Angle==3)
        {
            // From behind the steel gorget and women's leather collar
            // open at rest, then rise as the shoulders come forward.
            // These interiors are opaque shadow, invisible to alpha tests.
            if(Tile<16&&Garb==1)
            {
                const float Depth=Tile==3?(Male?14.f:15.f):(Male?12.f:10.f);
                const float Edge=Male?15.f:12.f;
                return {-Edge,4,0,Depth,Edge,4};
            }
            if(Tile<16&&Garb==2&&!Male)
                return Tile==3?FNeckline{-13,5,0,12,13,5}:FNeckline{-11,2,0,6,11,2};
            return {-12,1,0,3,12,1};
        }
        static constexpr FNeckline Openings[3][3]={
            {{-13,6,0,12,13,6},{-11,3,10,12,16,8},{-11,3,15,10,17,8}},
            {{-15,6,0,14,15,6},{-12,3,10,14,16,9},{-11,3,14,13,16,9}},
            {{-13,6,1,15,14,7},{-11,3,11,13,15,8},{-11,2,15,10,17,8}}};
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
    float ExpectedWidth=0;
    bool Lapels=true;
    // For a body with a painted neck, sample the real overlap instead
    // of the synthetic human collar. Test again after the head is drawn.
    int PaintedOverlap=-1;
    bool Valid(int Unit) const
    {
        if(PaintedOverlap>=0) return PaintedOverlap*Unit*Unit>=44;
        int Covered=0;
        for (const auto* Pixel:Throat) Covered+=Pixel->A!=1;
        // The support at the top has to span the measured nape to
        // throat. A generic narrow column can pass a coverage-only test.
        return NeckWidth>=18 && FMath::Abs(NeckWidth-ExpectedWidth)<=2*Unit+1 && Throat.Num()*Unit*Unit>=32 && Covered>=.96f*Throat.Num() && Collar*Unit*Unit>=10 && !Overhang && Lapels;
    }
};

// Bared skin and fur use the same two-sided join. Paint from inside
// the jaw down to the traced seam, preserving both front lapels.
template<typename FPixel,typename FPaint>
static void JoinNeck(int Unit,bool World,bool Mirror,const FNeckline& Opening,FVector2D Collar,
    float SX,float SY,FVector2D Socket,FVector2D Nape,FVector2D Throat,FJoinCheck* Check,FPixel PixelAt,FPaint Paint)
{
    if(Check) Check->ExpectedWidth=Throat.X-Nape.X;
    // Interpolate the two sides independently, from behind the ear and
    // under the jaw to the actual near and far lips of the garment.
    auto SideAt=[](FVector2D Top,double X,double Y,double Row)
    {
        return FMath::Lerp(Top.X,X,FMath::Clamp((Row-Top.Y)/(Y-Top.Y),0.,1.));
    };
    constexpr int Margin=6;
    // Put the overlap probe just inside the skull. The edge of an
    // angular ear can be above the pivot on the narrowest profiles.
    const double Start=FMath::Min(Nape.Y,Socket.Y)-4;
    const int Top=FMath::FloorToInt(Start/Unit);
    for(int V=Top;V*Unit+.5*Unit<Collar.Y+Opening.Depth*SY+Margin;++V)
    {
        const double Y=(V+.5)*Unit;
        if(Y<Start) continue;
        const double A=SideAt(Nape,Collar.X+Opening.L*SX,Collar.Y+Opening.LY*SY,Y);
        const double B=SideAt(Throat,Collar.X+Opening.R*SX,Collar.Y+Opening.RY*SY,Y);
        for(int U=FMath::FloorToInt(A/Unit);(U+.5)*Unit<B;++U)
        {
            const double X=(U+.5)*Unit;
            if(X<A) continue;
            const float Local=FMath::Clamp(float((X-Collar.X)/SX),Opening.L,Opening.R);
            double Lip=Collar.Y+Opening.Lip(Local)*SY;
            if(Y>=Lip-Margin)
            {
                // At travel resolution a painted lapel can be a texel
                // lower. Check the fabric, never the synthetic neck.
                for(int D=0;D<Margin;D+=Unit)
                {
                    const int J=FMath::CeilToInt(Lip/Unit-.5)-1;
                    if(J<V||(PixelAt(U,J).A&&PixelAt(U,J+1).A)) break;
                    Lip+=Unit;
                }
            }
            if(Y>=Lip) continue;
            const float Side=(X-A)/(B-A);
            FColor C=Paint(X,Y,Side,X<A+1||X>B-1||Y>Lip-1);
            if(World) C.A=134+FMath::RoundToInt((Mirror?-1:1)*(Side*2-1)*3)*16;
            auto& Pixel=PixelAt(U,V);
            if(Check)
            {
                if(Pixel.A&&Y>=Collar.Y) ++Check->Collar;
                if(Y<Start+Unit) Check->NeckWidth+=Unit;
                if(Y+Unit>=Lip&&(!Pixel.A||!PixelAt(U,V+1).A)) ++Check->Overhang;
                if(Y<Socket.Y&&Y>=Socket.Y-4&&FMath::Abs(X-Socket.X)<5)
                {
                    C.A=1;
                    Check->Throat.Add(&Pixel);
                }
            }
            Pixel=C;
        }
    }
}

// The lowest tuft of a cat's cheek is separate from the protruding
// muzzle. Measure the connected fur near the nape, ignoring the nose
// and chin. All front and rear drawings were registered at (128,158).
struct FCatRuff
{
    const FColor* Fur;
    int Stride,Left,Right;
    int EdgeY[56];
    FCatRuff(const FImage& Heads,int Raw,bool Back):
        Fur(Heads.AsBGRA8().GetData()+Raw/6*256*Heads.SizeX+Raw%6*256),Stride(Heads.SizeX)
    {
        // The footprint at row 146 follows the jaw before it narrows to
        // a point. Restrict the forward extent to the base of the throat.
        Left=Right=124;
        while(Left>96&&Fur[146*Stride+Left-1].A>=160) --Left;
        while(Right<(Back?148:140)&&Fur[146*Stride+Right].A>=160) ++Right;
        Left=FMath::Min(Left,Right-34);
        if(Back) Left=256-Right;
        check(Left<Right&&Right-Left<=UE_ARRAY_COUNT(EdgeY));
        for(int X=Left;X<Right;++X)
        {
            int Y=142;
            while(Y<158&&Fur[Y*Stride+X].A>=160) ++Y;
            EdgeY[X-Left]=Y;
        }
    }
    FColor Shade(float Side,float Y,float Scale,bool Outline) const
    {
        // Sample inside the feathered edge of this exact coat. Continue
        // its fur direction, bib and cheek markings under the jaw.
        const int Column=FMath::Clamp(int(Side*(Right-Left)),0,Right-Left-1);
        const int End=EdgeY[Column];
        const float Depth=FMath::Max(0.f,Y+(158-End)*Scale);
        const int Row=End-3-FMath::Min(10,int(.42f*Depth/Scale));
        const auto C=Fur[Row*Stride+Left+Column];
        const float Shadow=1.f-FMath::SmoothStep(0.f,10.f,Depth);
        const float Light=Outline?.41f:.99f-.18f*Side-.12f*FMath::Square(2*Side-1)-.18f*Shadow;
        return FColor(Byte(C.R*Light),Byte(C.G*Light),Byte(C.B*Light+2*Shadow));
    }
};

static void Outfit(FImage& Out,int Size,int Frame,const FArt& Art,FChoice Choice,const FHeadFit& Fit,int Angle,
    const FPalette& Colors,bool Mirror,bool World,bool Run,int Garb,int Tile,const FClassGarment* Portrait=nullptr,
    const FString& Cut=FString(),FJoinCheck* Check=nullptr,int GaitStep=-1,int SitTile=-1,int MidTile=-1)
{
    const bool Sitting=SitTile>=0&&Art.SitKit.SizeX>0;
    const bool UseMid=MidTile>=0&&!Sitting&&!Portrait&&Art.MidKit.SizeX>0;
    const int SrcTile=Sitting?SitTile:UseMid?MidTile:Tile;
    int L=SrcTile%4*384,T=SrcTile/4*384;
    const bool Contact=(Tile%2)==0;
    float Height=Run?(Contact?249:263):Tile<4?264:Contact?259:266;
    float Sole=Run&&Contact?446:456;
    // Grounded HD-2D 8-frame stride bounce (Octopath Traveler / Animator's Survival Kit):
    // Walk: subtle 1px vertical rise/fall; Run: 2px crouch-load & crisp airborne lift on flight frames.
    // ZERO pixel-distorting face rotation — crisp upright head with 1-frame follow-through lag,
    // plus overlapping trailing hair and cape/cloak motion!
    FLayerMotion Motion;
    Motion.GaitStep=GaitStep;
    Motion.Running=Run;
    Motion.Angle=Angle;
    // When using real hand-painted MidKit breakdown art, no artificial leg-shearing is needed!
    Motion.OddFrame=!UseMid&&GaitStep>=0&&(GaitStep&1)!=0;
    Motion.IsCape=!Portrait&&!Sitting&&GaitStep>=0;
    FVector2D HeadOffset=FVector2D::ZeroVector;
    if (GaitStep>=0&&!Portrait&&!Sitting)
    {
        static constexpr float WalkBodyH[]={262.f,259.f,264.f,266.f,262.f,259.f,264.f,266.f};
        static constexpr float WalkSole[]={456.f,456.f,456.f,455.f,456.f,456.f,456.f,455.f};
        static constexpr float RunBodyH[]={254.f,250.f,260.f,262.f,254.f,250.f,260.f,262.f};
        static constexpr float RunSole[]={454.f,456.f,454.f,444.f,454.f,456.f,454.f,444.f};
        static constexpr float WalkHeadLagY[]={-1.f,1.f,1.f,-1.f,-1.f,1.f,1.f,-1.f};
        static constexpr float RunHeadLagY[]={-2.f,2.f,2.f,-3.f,-2.f,2.f,2.f,-3.f};
        const int S=GaitStep&7;
        Height=Run?RunBodyH[S]:WalkBodyH[S];
        Sole=Run?RunSole[S]:WalkSole[S];
        const float LagY=Run?RunHeadLagY[S]:WalkHeadLagY[S];
        // Subtle 1 world-px (2 design units) forward head lead on sprint drive frames — zero rotation!
        const float LeadX=(Run&&Angle==2&&(S%4==2||S%4==3))?2.f:0.f;
        HeadOffset=FVector2D(LeadX,LagY);
    }
    int SitFootH=260;
    const float SitScale=Choice.Dwarf()?(260.f-FSheet::DwarfDrop)/260.f:1.0f;
    if (Sitting)
    {
        // Measure the exact sole row in SitKit so boots stay planted at Sole=456
        // while torso/head smoothly lower from standing onto a chair or pew.
        const auto SitPx=Art.SitKit.AsBGRA8();
        int FootRow=250;
        for (int Y=370;Y>=80;--Y)
        {
            bool Found=false;
            for (int X=40;X<344;++X)
                if (SitPx[(T+Y)*Art.SitKit.SizeX+L+X].A>=160) {Found=true;break;}
            if (Found) {FootRow=Y;break;}
        }
        SitFootH=FMath::Clamp(FootRow-60,150,262);
        Sole=456.f;
        Height=float(SitFootH)*SitScale;
        // Subtle attentive head glance on pew neighbor-look poses
        if (SitTile==5) Motion.HeadAngleRad=FMath::DegreesToRadians(2.5f);
        else if (SitTile==6) HeadOffset=FVector2D(4.0,3.0);
        else if (SitTile==15) Motion.HeadAngleRad=FMath::DegreesToRadians(-3.0f);
    }
    const FLayerMotion* ActiveMotion=(GaitStep>=0||Sitting)?&Motion:nullptr;
    FVector2D Collar(272+(Run&&Angle==2?20:0),Sole-Height+(Choice.Dwarf()&&!Sitting?FSheet::DwarfDrop:0));
    const float Width=Portrait||Choice.Dwarf()?1.f:Choice.GarmentWidth;
    const int Unit=544/Size;
    auto Dest=Out.AsBGRA8();
    auto PixelAt=[&](int U,int V)->FColor&
    {
        return Dest[(V+Frame/4*Size)*Out.SizeX+(Mirror?Size-1-U:U)+Frame%4*Size];
    };
    if(Art.StudyBody.SizeX>0)
    {
        const bool Cat=Choice.Kind==9,Shell=Choice.Kind==12,Back=Angle==3;
        const int Pose=Back?2:Tile<4||Portrait||Sitting?0:1;
        const int Design=Choice.Design<0?int(!Choice.Male):Choice.Design;
        const int X=Tile%4*272,Y=(Design%2*3+Pose)*272;
        const float BodyScale=(Height/140.f)*(Shell?.96f:1.f);
        const float BodyWidth=Portrait?.91f+.06f*Choice.Build:Width;
        const FVector2D Foot(272,Sole);
        FClip Base;
        Base.CatPose=Pose;
        FPalette Anatomy=Colors;
        Anatomy.Body=Choice.Kind;
        Anatomy.Pose=Pose;
        Anatomy.Step=Tile%4;
        Anatomy.Design=Design;
        Layer(Out,Size,Frame,Art.StudyBody,{X,Y,X+272,Y+272},{double(X+136),double(Y+228)},
              Foot,BodyScale,Anatomy,false,Mirror,World,BodyWidth,1.f,false,Cat?&Base:nullptr,nullptr,ActiveMotion);
        const FVector2D Joint=Foot+FVector2D(Shell?30*BodyWidth*BodyScale:0.,(Shell?-115.:-140.)*BodyScale);
        if(Cat)
        {
            FPalette OutfitColors=Colors;
            OutfitColors.Fabric(Portrait,Sitting?1:Tile,Garb);
            OutfitColors.Painted=false;
            if(!Portrait&&Garb!=1) OutfitColors.Plate=FPalette::EPlate::Plain;
            if(Portrait&&Portrait->Exposure.SizeX)
            {
                // The active coat atlas already includes house markings,
                // the face's default fur and explicit coat overrides.
                OutfitColors.Exposure=Portrait->Exposure.AsBGRA8().GetData()+Tile/4*210*640+Tile%4*160;
                const int Row=Choice.Male?0:816;
                OutfitColors.Skin=Art.StudyBody.AsBGRA8()[(Row+111)*Art.StudyBody.SizeX+117];
            }
            FClip Clothes;
            const bool Robe=Cut==TEXT("wizard")||Cut==TEXT("warlock")||Cut==TEXT("sorcerer")||Cut==TEXT("druid");
            Clothes.CatHem=Robe?169:Cut==TEXT("barbarian")?133:143;
            // Both source sets share the (192,60) collar. The animated
            // equipment follows the same step as the underlying paws.
            const float Grade=Portrait?(Choice.Build==3?.87f:.97f):BodyWidth;
            const auto& Fabric=Portrait?Portrait->Art:Sitting?Art.SitKit:Art.Kit;
            const FVector2D Seat=Joint+FVector2D(0,BodyScale*6);
            const float SY=Sitting?1.f:BodyScale*.51f,SX=SY*Grade;
            Layer(Out,Size,Frame,Fabric,{L,T,L+384,T+384},{double(L+192),double(T+60)},
                Seat,SY,OutfitColors,false,Mirror,World,Grade,1.f,false,Sitting?nullptr:&Clothes,nullptr,ActiveMotion);
            const auto Opening=Portrait?FNeckline::Portrait(Cut,Tile):FNeckline::Gear(Garb,Angle,Choice.Male,Sitting?1:Tile);
            const FCatRuff Ruff(Back?Art.StudyRear:Art.Heads,Choice.Raw(),Back);
            const float HS=Fit.Scale*1.06f;
            // The pose sets the head position. Changing a lapel should
            // move only the lower ends of the two fur seams.
            const float Reach=Back?0.f:Angle==2?(Run?11.f:8.f):Angle==0?2.f:4.f;
            const FVector2D Socket=Seat+FVector2D(Reach*SX,-2*SY-16*HS)+HeadOffset;
            const FVector2D Half((Ruff.Right-Ruff.Left)*.5f*HS,0);
            const FVector2D Pin=Socket+FVector2D(128-.5*(Ruff.Left+Ruff.Right),16)*HS;
            JoinNeck(Unit,World,Mirror,Opening,Seat,SX,SY,Socket,Socket-Half,Socket+Half,Check,PixelAt,
                [&](double,double Y,float Side,bool Outline){return Ruff.Shade(Side,Y-Pin.Y,HS,Outline);});
            HeadLayers(Out,Size,Frame,Art,Choice,Angle,Pin,HS,Colors,Mirror,World,ActiveMotion);
            return;
        }
        const float HS=Fit.Scale*1.30f;
        const FVector2D Pin=Joint+FVector2D(Back?0.:Shell?19.:7.,Back?13.:Shell?15.:Choice.Kind==11?17.:11.)+HeadOffset;
        if(Check)
        {
            // Use the same physical contact patch at portrait and world resolution.
            for(int V=int(Joint.Y/Unit)-4/Unit;V<=int(Joint.Y/Unit)+10/Unit;++V)
            for(int U=int(Joint.X/Unit)-10/Unit;U<=int(Joint.X/Unit)+10/Unit;++U)
            {
                auto& C=PixelAt(U,V);
                if(C.A){C.A=1;Check->Throat.Add(&C);}
            }
        }
        HeadLayers(Out,Size,Frame,Art,Choice,Angle,Pin,HS,Colors,Mirror,World,ActiveMotion);
        if(Check)
        {
            Check->PaintedOverlap=0;
            for(const FColor* C:Check->Throat) Check->PaintedOverlap+=C->A!=1;
        }
        return;
    }
    // Register the skull on the moving garment. Hair behind the nape
    // must be drawn BEFORE the neck, unlike the fringe and beard.
    const bool Rear=Angle==3;
    const bool SymFront=Angle==0&&!Portrait&&!Colors.Painted&&Art.FrontBare.SizeX>0;
    check(Fit.Skull);
    const auto& Skull=*Fit.Skull;
    const auto Opening=Portrait?FNeckline::Portrait(Cut,Tile):FNeckline::Gear(Garb,Angle,Choice.Male,Sitting?Angle:Tile);
    // For sitting poses, keep SY=SitScale so torso width stays constant while knees bend and collar lowers!
    const float SY=Sitting?SitScale:Height/260.f;
    const float CollarScale=(Rear||SymFront)?1.f:Skull.Opening/100.f;
    const float SX=SY*Width*CollarScale;
    FPalette Garment=Colors;
    Garment.Fabric(Portrait,Sitting?Angle:Tile,Garb);
    if(Portrait&&Portrait->Exposure.SizeX)
    {
        Garment.Exposure=Portrait->Exposure.AsBGRA8().GetData()+Tile/4*210*640+Tile%4*160;
        Garment.Skin=Fit.Tone;
    }
    const FDwarfPattern Pattern{Choice.Build,Angle,Choice.Male,Portrait!=nullptr,Portrait||Sitting?0:Tile};
    const FImage& ClothSheet=Portrait?Portrait->Art:Sitting?Art.SitKit:UseMid?Art.MidKit:Art.Kit;
    Layer(Out,Size,Frame,ClothSheet,{L,T,L+384,T+384},{double(L+192),double(T+60)},Collar,
        SY,Garment,false,Mirror,World,Width,CollarScale,false,nullptr,Choice.Dwarf()&&!Sitting?&Pattern:nullptr,ActiveMotion);
    const float Lean=Angle==2?(Run?.31f:Sitting?.12f:.17f):(Angle==1&&!Portrait?.10f:0.f);
    const FVector2D Socket=Collar+FVector2D((Rear||SymFront)?0.:Fit.Cut.Socket.X*SY+17*Lean,(SymFront?-3.f:Fit.Cut.Socket.Y)*SY)+HeadOffset;
    const float Scale=Fit.Scale;
    const FVector2D Pin=(Rear||SymFront)?Collar+FVector2D(0.,SymFront?(Choice.Kind==8?3.*SY:-3.*SY):0.)+HeadOffset:Socket+FVector2D(128-Skull.Pivot.X,158-Skull.Pivot.Y)*Scale;
    auto Project=[&](Anchors::FMark P)
    {
        FVector2D D=FVector2D(P.X-128,P.Y-158)*Scale;
        if (FMath::Abs(Motion.HeadAngleRad)>0.001f)
        {
            const float C=FMath::Cos(Motion.HeadAngleRad),S=FMath::Sin(Motion.HeadAngleRad);
            D=FVector2D(D.X*C-D.Y*S,D.X*S+D.Y*C);
        }
        return Pin+D;
    };
    const FVector2D Nape=(Rear||SymFront)?Socket-FVector2D(14,0):Project(Skull.Nape);
    const FVector2D Throat=(Rear||SymFront)?Socket+FVector2D(14,0):Project(Skull.Throat);
    if(!Rear&&!SymFront&&Choice.Hair<24&&Choice.Kind<8)
        Locks(Out,Size,Frame,Art.Lining,Choice,Pin,Scale,Colors,Mirror,World,true,ActiveMotion);

    JoinNeck(Unit,World,Mirror,Opening,Collar,SX,SY,Socket,Nape,Throat,Check,PixelAt,
        [&](double X,double Y,float Side,bool Outline)
    {
        const float H=128+(X-Pin.X)/Scale,K=158+(Y-Pin.Y)/Scale;
        const float Under=(Rear||SymFront)?Pin.Y:Pin.Y+(Edge(Skull.Jaw,Skull.Count,H)-158)*Scale;
        const float Shade=FMath::Clamp(float(1-(Y-Under)/(5+7*Side)),0.f,1.f);
        const float Ridge=FMath::Max(0.f,1.f-6*FMath::Abs(float(Side-.23-.009*(Y-Socket.Y))));
        const FColor Texel=Fit.Face[(109+FMath::FloorToInt(K)%20)*Fit.Stride+108+FMath::FloorToInt(H)%20];
        const FColor Tone=Fit.Tone;
        const float Grain=Texel.A<160?0:Choice.Kind==8?
            FMath::Clamp((Texel.R-90)*.34f/125.f-.17f,-.17f,.17f):FMath::Clamp((Texel.R-Tone.R)*.002f,-.065f,.065f);
        const float Light=1.01f-.35f*Side+.13f*Ridge-.40f*Shade-.14f*FMath::Square(2*Side-1)+Grain;
        return Outline?FColor(59,31,30):
            FColor(Byte(Tone.R*Light),Byte(Tone.G*Light),Byte(Tone.B*Light+4*Shade));
    });
    HeadLayers(Out,Size,Frame,Art,Choice,Angle,Pin,Scale,Colors,Mirror,World,ActiveMotion);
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

// Verify the finished sprite independently of the collar probes. Sample
// the exposed near arm in every cut, plus both knees and the bare chest.
// The contact sheets use the actual class portrait renderer.
static bool CheckComplexions(FSheet Sheet,const TMap<FString,FClassGarment>& Cuts)
{
    constexpr int W=204,H=406;
    const int Columns=CastStudy()?8:10;
    FImage Grid(W*Columns,H*(CastStudy()?3:2),ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FImage Image(544,544,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FArt Art;
    auto& Look=Sheet.P.Look;
    Sheet.SetSpecies(0);
    Look.Skin=TEXT("f3bd92"); // available on both Human and Tiefling
    Sheet.SetSpecies(7);
    if(Look.Skin!=Sheet.Kind().Skin[2]) return false;
    int Checked=0;
    for(bool Male:{false,true})
    {
        Sheet.SetSex(Male?TEXT("male"):TEXT("female"));
        int Example=0;
        for(int Kind=0;Kind<Sheet.Data.Species.Num();++Kind)
        {
            if(Sheet.Data.Species[Kind].OwnBody) continue;
            Sheet.SetSpecies(Kind);
            Look.Beard=TEXT("none");
            Look.Hair=Kind>=8?TEXT("bald"):(Male?TEXT("short"):TEXT("twintails"));
            Look.HairColor=Kind==0?TEXT("ec86b4"):TEXT("40281f");
            Look.Face=Sheet.Faces()[6];
            if(!Art.Compose(Sheet,1)) return false;
            const auto& Swatches=Sheet.Kind().Skin;
            const bool Painted=!Sheet.Kind().Portraits.IsEmpty();
            for(int S=0;S<(Painted?1:Swatches.Num());++S)
            {
                Look.Skin=Swatches[S];
                const bool Sample=Painted||S==(Kind?2:5)||(!Kind&&S==9);
                for(int Build=0;Build<4;++Build)
                for(bool Monk:{false,true})
                {
                    const FString Cut=Monk?TEXT("monk"):TEXT("barbarian");
                    const auto& Garment=Cuts.FindChecked(Cut);
                    Look.Cloth=Monk?TEXT("4e8a4c"):TEXT("903e39");
                    FPalette Colors(Look);
                    Colors.Painted=Painted;
                    FChoice C{Kind,6,Kind>=8?24:Sheet.Styles().Find(Look.Hair),0,Male,Build,1.f};
                    const int Tile=C.PortraitTile();
                    if(C.Hair<0) return false;
                    const FHeadFit Fit(Art.Heads,C,Colors);
                    FMemory::Memzero(Image.RawData.GetData(),Image.RawData.Num());
                    Outfit(Image,544,0,Art,C,Fit,1,Colors,false,false,false,0,Tile,&Garment,Cut);
                    auto Probe=[&](int X,int Y)
                    {
                        const int Height=Male?(Tile%2?266:259):264;
                        const double Scale=Height/260.;
                        const int Collar=456-Height+Sheet.CollarDrop();
                        const FDwarfPattern Pattern{Build,1,Male,true,0};
                        int U=FMath::FloorToInt(272+(X-80+.5)*Scale);
                        int V=FMath::FloorToInt(Collar+(Y+.5)*Scale);
                        if(C.Dwarf())
                        {
                            while(V>Collar&&Pattern.SourceY((V-.5-Collar)/Scale,Scale)>=Y) --V;
                            const float Extra=Pattern.Allowance(Y);
                            U=FMath::FloorToInt(272+(X-80+.5+Extra*FMath::Clamp((X-80+.5)/40.,-1.,1.))*Scale);
                        }
                        const float Row=(V+.5-Collar)/Scale;
                        const float Source=C.Dwarf()?Pattern.SourceY(Row,Scale):Row;
                        const float Local=(U+.5-272)/Scale;
                        const int I=FMath::FloorToInt(80+(C.Dwarf()?Pattern.SourceX(Local,Source,Pattern.Allowance(Source)):Local));
                        const int J=FMath::FloorToInt(Source);
                        const int L=Garment.Exposure.AsBGRA8()[(J+210*int(Male))*640+Tile%4*160+I].R;
                        const auto P=Image.AsBGRA8()[V*544+U];
                        auto Matches=[&](int Actual,int Mid){ return FMath::Abs(Actual-FMath::Min(255.f,Mid*L/160.f))<6.f; };
                        return L&&P.A&&Matches(P.R,Fit.Tone.R)&&Matches(P.G,Fit.Tone.G)&&Matches(P.B,Fit.Tone.B);
                    };
                    static constexpr int Arms[]={54,45,42,37,46,43,32,30};
                    static constexpr int Elbows[]={49,41,38,39,44,38,35,36};
                    const bool Valid=Monk?Probe(Elbows[Tile],78):
                        Probe(Arms[Tile],60)&&Probe(60,185)&&Probe(100,185)&&(!Male||Probe(93,65));
                    if(!Valid)
                    {
                        UE_LOG(LogTemp,Error,TEXT("Complexion mismatch %s %s %s tile %d"),*Sheet.P.Species,*Look.Skin,*Cut,Tile);
                        return false;
                    }
                    ++Checked;
                    if(Sample&&Build==1)
                    {
                        const int Index=2*Example+int(Monk);
                        if(Index>=Columns*Grid.SizeY/H) return false;
                        for(int Y=0;Y<H;++Y)
                            FMemory::Memcpy(&Grid.AsBGRA8()[((Index/Columns)*H+Y)*Grid.SizeX+Index%Columns*W],
                                &Image.AsBGRA8()[(62+Y)*544+272-W/2],W*sizeof(FColor));
                    }
                }
                if(Sample) ++Example;
            }
        }
        const FString File=TEXT("Agent/HeadFit-skin-")+Look.Sex+TEXT(".png");
        if(2*Example!=Columns*(Grid.SizeY/H)||!FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/File),Grid)) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("CHAPTER checked %d exposed skin portraits"),Checked);
    return true;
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
    TMap<FString,FClassGarment> Cuts;
    for(const auto& Job:Sheet.Data.Jobs)
    {
        const FString Cut=ClassCut(Job.Id);
        if(Cuts.Contains(Cut)) continue;
        if(!Cuts.Add(Cut).Load(Cut)) return false;
    }
    if(!CheckComplexions(Sheet,Cuts)) return false;
    FImage Preview(544,544,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FImage World(272,272,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    constexpr int Cell=160;
    FImage Grid(Cell*FaceCount,Cell*8,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    // Reproduce the default Ranger from the creator, including the
    // ponytail, default complexion and real moving travel garments.
    FImage Ranger(Cell*FaceCount,Cell*4,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    // Match the creator and street scale around a fixed sole. Allow
    // headroom for the tallest Dragonborn during the run cycle.
    constexpr int W=256,H=432,Floor=H-10;
    const int Columns=CastStudy()?9:7;
    FImage Figures[2];
    for(auto& Image:Figures) Image=FImage(W*Columns,H*5,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FPartnerLook Default;
    const auto* Job=Sheet.Data.Jobs.FindByPredicate([](const auto& J){return J.Id==TEXT("ranger");});
    if(!Job) return false;
    Default.Cloth=Job->Dye;
    const FPalette RangerPalette(Default);
    int PortraitsTested=0,Poses=0,Errors=0;
    TSet<FString> Reported;
    for(int Kind=0;Kind<Sheet.Data.Species.Num();++Kind)
    for(int Collection=0;Collection<=(Sheet.Data.Species[Kind].Domestic.IsEmpty()?0:1);++Collection)
    for(bool Male:{false,true})
    {
        Sheet.SetSpecies(Kind);
        Look.House=Collection==1;
        Sheet.SetSex(Male?TEXT("male"):TEXT("female"));
        Look.Skin=Sheet.Kind().Skin[2];
        Look.Cloth=TEXT("4e8a4c");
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
                const FHeadFit Fit(Art.Heads,C,Colors);
                auto Verify=[&](FImage& Image,int Angle,int Tile,const FClassGarment* Portrait,const FString& Cut)
                {
                    FJoinCheck Check;
                    FMemory::Memzero(Image.RawData.GetData(),Image.RawData.Num());
                    Outfit(Image,Image.SizeX,0,Art,C,Fit,Angle,Colors,!Portrait&&Tile%2,!Portrait,Tile>=16,Garb,Tile,Portrait,Cut,&Check);
                    if(!Check.Valid(544/Image.SizeX))
                    {
                        ++Errors;
                        FString Key=Sheet.P.Species+Look.Sex+FString::FromInt(Face)+(Portrait?TEXT("portrait"):FString::FromInt(Angle));
                        if(!Reported.Contains(Key))
                        {
                            Reported.Add(Key);
                            UE_LOG(LogTemp,Warning,TEXT("Fit %s %s face %d build %d %s gear %d tile %d collar %d neck %d overhang %d lapels %d overlap %d probe %d"),
                                *Sheet.P.Species,*Look.Sex,Face,Build,*Cut,Garb,Tile,Check.Collar,Check.NeckWidth,Check.Overhang,Check.Lapels,Check.PaintedOverlap,Check.Throat.Num());
                        }
                    }
                };
                if(!Garb)
                {
                    const int Tile=C.PortraitTile();
                    if(Face==9&&(Kind==2||((Kind==0||Kind==4||Kind==8||Kind==9)&&Build==1)))
                    {
                        auto Model=C;
                        Model.Hair=Hair;
                        auto& SheetImage=Figures[int(Male)];
                        const int Col=Kind==4?0:Kind==0?1:Kind==8?2:Kind==2?3+Build:7+Collection;
                        const float Scale=Sheet.Kind().Scale;
                        constexpr int Tiles[]={0,1,8,21,3},Angles[]={1,1,2,2,3};
                        for(int Row=0;Row<5;++Row)
                        {
                            auto& Image=Row?World:Preview;
                            FMemory::Memzero(Image.RawData.GetData(),Image.RawData.Num());
                            Outfit(Image,Image.SizeX,0,Art,Model,Fit,Angles[Row],Colors,Row==3,Row!=0,Row==3,0,
                                Row?Tiles[Row]:Tile,Row?nullptr:&Cuts.FindChecked(TEXT("ranger")),TEXT("ranger"));
                            const int Unit=544/Image.SizeX;
                            // The cat's tail sweeps behind the planted foot. Pan
                            // the review crop only, keeping the common scale.
                            const int Center=Kind==9&&Row==2?244:272;
                            for(int Y=0;Y<H;++Y)
                            for(int X=0;X<W;++X)
                            {
                                const int U=FMath::FloorToInt((Center+(X+.5f-W/2)/Scale)/Unit);
                                const int V=FMath::FloorToInt((456+(Y+.5f-Floor)/Scale)/Unit);
                                auto Color=V<0?FColor::Transparent:Image.AsBGRA8()[V*Image.SizeX+U];
                                if(Color.A) Color.A=255;
                                SheetImage.AsBGRA8()[(Row*H+Y)*SheetImage.SizeX+Col*W+X]=Color;
                            }
                        }
                    }
                    for(const auto& Cut:Cuts)
                    {
                        Verify(Preview,1,Tile,&Cut.Value,Cut.Key);
                        ++PortraitsTested;
                    }
                    if(!Male&&!Kind&&Build==1)
                    {
                        FChoice Player=C;
                        Player.Hair=Sheet.Styles().Find(TEXT("ponytail"));
                        if(Player.Hair<0) return false;
                        const FHeadFit RangerFit(Art.Heads,Player,RangerPalette);
                        for(int Row=0;Row<4;++Row)
                        {
                            const int Pose[]={1,1,8,21};
                            const bool Travel=Row>0;
                            auto& Img=Travel?World:Preview;
                            FMemory::Memzero(Img.RawData.GetData(),Img.RawData.Num());
                            Outfit(Img,Img.SizeX,0,Art,Player,RangerFit,Row<2?1:2,RangerPalette,Row==3,Travel,Row==3,0,
                                Pose[Row],Travel?nullptr:&Cuts.FindChecked(TEXT("ranger")),TEXT("ranger"));
                            for(int Y=0;Y<Cell;++Y)
                            for(int X=0;X<Cell;++X)
                            {
                                auto Pixel=Img.AsBGRA8()[((78+Y)/(Travel?2:1))*Img.SizeX+(192+X)/(Travel?2:1)];
                                if(Pixel.A) Pixel.A=255;
                                Ranger.AsBGRA8()[(Row*Cell+Y)*Ranger.SizeX+Face*Cell+X]=Pixel;
                            }
                        }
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
                                &Preview.AsBGRA8()[(Y+(Kind==12?151:78)+Sheet.CollarDrop())*544+(Kind==12?324:272)-Cell/2],Cell*sizeof(FColor));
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
    if(!FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent/HeadFit-ranger-female.png")),Ranger)) return false;
    for(int I=0;I<2;++I)
    {
        const FString Name=I?TEXT("HeadFit-scale-male.png"):TEXT("HeadFit-scale-female.png");
        if(!FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent")/Name),Figures[I])) return false;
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

// Exercise the live species, class and gear selectors with a single
// renderer so stale cached garments show up in the cast book too.
bool FArt::CheckWardrobe(FSheet Sheet)
{
    Sheet.New();
    Sheet.SetSpecies(9);
    if(!Sheet.HasWardrobe()||Sheet.P.Species!=TEXT("catfolk")||Sheet.Data.Jobs.Num()!=12) return false;
    constexpr int W=288,H=384;
    FArt Renderer;
    FImage Atlas;
    FImage Grid(W*4,H*6,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    auto Capture=[&](int Cell,int Frame)
    {
        const int Side=Atlas.SizeX/4,Unit=544/Side;
        for(int Y=0;Y<H;++Y)
        for(int X=0;X<W;++X)
        {
            const int U=Frame%4*Side+(X+272-W/2-(Frame==8?16:0))/Unit;
            const int V=Frame/4*Side+(Y+80)/Unit;
            auto C=Atlas.AsBGRA8()[V*Atlas.SizeX+U];
            if(C.A) C.A=255;
            Grid.AsBGRA8()[(Cell/4*H+Y)*Grid.SizeX+Cell%4*W+X]=C;
        }
    };
    for(bool Male:{false,true})
    for(bool House:{true,false})
    {
        Sheet.SetSex(Male?TEXT("male"):TEXT("female"));
        auto& L=Sheet.P.Look;
        L.House=House;
        L.Face=Sheet.Faces()[House?9:0];
        L.Garb=-1;
        for(int J=0;J<12;++J)
        {
            Sheet.SetClass(J);
            if(!Renderer.Tailor(Sheet,1,false,&Atlas)) return false;
            Capture(J,1);
        }
        Sheet.SetClass(4);
        for(int I=0;I<3;++I)
        {
            Sheet.P.ClassKit=(I+2)%3;
            if(Sheet.Outfit()!=I||!Renderer.Tailor(Sheet,1,true,&Atlas)) return false;
            constexpr int Frames[]={1,8,21,3};
            for(int J=0;J<4;++J) Capture(12+4*I+J,Frames[J]);
        }
        const FString File=FString::Printf(TEXT("Agent/HeadFit-%sgear-%s.png"),House?TEXT("house"):TEXT("cat"),*L.Sex);
        if(!FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/File),Grid)) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("CHAPTER rendered 48 Catfolk class portraits and 48 gear views"));
    auto& L=Sheet.P.Look;
    Sheet.P.Name=TEXT("Wardrobe study");
    for(int Kind:{12,14,10,9,0,11})
    for(bool Male:{false,true})
    {
        Sheet.SetSpecies(Kind);
        Sheet.SetSex(Male?TEXT("male"):TEXT("female"));
        Sheet.SetClass(4);
        L.Face=Sheet.Faces()[0];
        L.Garb=1;
        const bool Body=Sheet.BodyDesigns();
        const int Rows=Body?8:6;
        if(Grid.SizeY!=Rows*H) Grid=FImage(W*4,H*Rows,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        for(int I=0;I<Rows;++I)
        {
            if(Body) Sheet.Design()=I%4;
            const bool Full=Body?I>=4:I==5;
            L.UpperDye=Full||(!Body&&I==1)?TEXT("3a62b4"):TEXT("");
            L.PantsDye=Full||(!Body&&I==2)?TEXT("4e8a4c"):TEXT("");
            L.CloakDye=Full||(!Body&&I==3)?TEXT("6a4a9c"):TEXT("");
            L.BeltDye=Full||(!Body&&I==4)?TEXT("d2782e"):TEXT("");
            if(!Renderer.Tailor(Sheet,1,false,&Atlas)) return false;
            Capture(I*4,1);
            if(!Renderer.Tailor(Sheet,1,true,&Atlas)) return false;
            Capture(I*4+1,8);Capture(I*4+2,21);Capture(I*4+3,3);
            if(Body)for(int F=0;F<28;++F)
            {
                int Foot=0;
                for(int Y=Kind==12?107:82;Y<272;++Y)
                {
                    int Width=0;
                    auto Line=Atlas.AsBGRA8().GetData()+(Y+F/4*272)*Atlas.SizeX+F%4*272;
                    for(int X=0;X<272;++X) Width+=Line[X].A!=0;
                    if(Width) Foot=Y;
                    if(Y<170&&Width<4) return false;
                }
                if(Foot<219||Foot>229) return false;
            }
        }
        FSheet Loaded=Sheet;
        Loaded.New();
        if(!Sheet.Save()||!Loaded.Load()||Loaded.BodyRow()!=Sheet.BodyRow()||
           Loaded.P.Look.UpperDye!=L.UpperDye||Loaded.P.Look.PantsDye!=L.PantsDye||
           Loaded.P.Look.CloakDye!=L.CloakDye||Loaded.P.Look.BeltDye!=L.BeltDye) return false;
        const FString File=FString::Printf(TEXT("Agent/HeadFit-dyes%s-%s.png"),*Sheet.P.Species,*L.Sex);
        if(!FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/File),Grid)) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("CHAPTER rendered and restored 12 wardrobe studies"));
    return true;
}

bool FArt::Tailor(const FSheet& Sheet,int Facing,bool World,FImage* Proof)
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
    const int Build=Sheet.BuildIndex();
    FChoice Choice{Kind,Faces.Find(Look.Face),Kind>=8?24:Styles.Find(Look.Hair),
        BeardSlot(Look.Beard),Male,Build,float(Look.Build)/Look.Height,Sheet.BodyRow()};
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
    const FString BodySuffix=Choice.Design>=2?TEXT("-designs"):Dye;
    const FString CacheId=HeadId+BodySuffix+TEXT("/")+FaceDye;
    if(CachedHeads!=Kind||CachedStudy!=CacheId)
    {
        CachedHeads=-1;
        if(!Get(TEXT("Boston/base-")+HeadId+FaceDye,Heads,6,5)) return false;
        if(Kind>=9&&!Get(TEXT("Boston/rear-")+HeadId+FaceDye,StudyRear,6,5))return false;
        if(Species.OwnBody)
        {
            if(!Get(TEXT("Boston/body-")+Sheet.P.Species+BodySuffix,StudyBody,4,6,272))return false;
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
            !Get(TEXT("front-hair-")+Look.Sex,FrontHair,6,4)||
            !Get(TEXT("Boston/lining-")+Look.Sex,Lining,6,4)||!Get(TEXT("Boston/rear-")+Look.Sex,RearFill,6,4))return false;
        CachedHair=int(Male);
    }
    if(!Accessories)
    {
        if(!Get(TEXT("bare"),Bare,6,3)||!Get(TEXT("front-bare"),FrontBare,6,3)||!Get(TEXT("front-beards"),FrontBeards,4,2))return false;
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
        if(!Get(TEXT("mid-")+Look.Sex+TEXT("-")+FString::FromInt(Garb),MidKit,4,6,384))return false;
        if(!Get(TEXT("sit-")+Look.Sex+TEXT("-")+FString::FromInt(Garb),SitKit,4,4,384))return false;
        CachedKit=Garb+int(Male)*3;
    }
    const int Page=(Kind+1)/2;
    const int Style=Kind==0?Look.Style+2*int(Male):2*((Kind-1)%2)+int(Male);
    FPalette Colors(Look);
    Colors.Painted=!Sheet.Kind().Portraits.IsEmpty();
    if(Kind==9) Colors.SetPlate(Sheet.P.CharacterClass);
    const FHeadFit Fit(Heads,Choice,Colors);
    int Size=World?272:544;
    // World atlas: 17 rows (68 frames):
    //   0..3   Idle (4)
    //   4..15  Walk even (12)    | 28..39 Walk odd (12) -> 8-frame Walk!
    //  16..27  Run even (12)     | 40..51 Run odd (12)  -> 8-frame Run with head/hair/cape physics!
    //  52..67  Sitting & sit-down (16) -> 3/4 pew, side chair, front & rear!
    // Preview atlas: 6 rows (24 frames): 0=Gear, 1=Portrait, 4..11=8f Walk, 12..19=8f Run, 20..23=Sit-down!
    FImage Atlas(4*Size,(World?PlayerWorldRows:PlayerPreviewRows)*Size,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    FMemory::Memzero(Atlas.RawData.GetData(),Atlas.RawData.Num());
    int View=FMath::Min(Facing,8-Facing);
    if (World)
    {
        // Rows 0..6: Idle + Walk even + Run even
        for (int Frame=0;Frame<28;++Frame)
        {
            const int Col=Frame%4;
            const bool Run=Frame>=16;
            const int Row=Frame<4?0:1+(Frame/4-1)%3;
            const int Angle=Row==0?Col:Row==1?0:Row==2?2:3;
            const int Tile=Row?Row*4+Col+(Run?12:0):Angle;
            const int GaitStep=Frame<4?-1:Col*2;
            Outfit(Atlas,Size,Frame,*this,Choice,Fit,Angle,Colors,false,true,Run,Garb,Tile,nullptr,FString(),nullptr,GaitStep,-1);
        }
        // Rows 7..9: TRUE hand-painted Walk breakdown poses (frames 28..39)
        // Rows 10..12: TRUE hand-painted Run breakdown poses (frames 40..51)
        for (int RunIdx=0;RunIdx<2;++RunIdx)
        for (int Dir=0;Dir<3;++Dir)
        for (int Col=0;Col<4;++Col)
        {
            const bool Run=RunIdx==1;
            const int Frame=(Run?PlayerRunOdd:PlayerWalkOdd)+Dir*4+Col;
            const int Angle=Dir==0?0:Dir==1?2:3;
            const int Tile=(Dir+1)*4+Col+(Run?12:0);
            const int MidTile=RunIdx*12+Dir*4+Col;
            const int GaitStep=Col*2+1;
            Outfit(Atlas,Size,Frame,*this,Choice,Fit,Angle,Colors,false,true,Run,Garb,Tile,nullptr,FString(),nullptr,GaitStep,-1,MidTile);
        }
        // Rows 13..16: 16 Sitting & Sit-Down poses (frames 52..67)
        for (int SitIdx=0;SitIdx<16;++SitIdx)
        {
            const int Angle=SitIdx<8?1:SitIdx<12?2:SitIdx<14?0:3;
            Outfit(Atlas,Size,PlayerSit+SitIdx,*this,Choice,Fit,Angle,Colors,false,true,false,Garb,Angle,nullptr,FString(),nullptr,-1,SitIdx,-1);
        }
    }
    else
    {
        const bool Mir=Facing>=5;
        const int IdleAngle=FMath::Min(View,3);
        const int Row=View==0?1:View>=3?3:2;
        const int Dir=Row-1;
        const int DirAngle=Row==1?0:Row==2?2:3;
        // Cell 0: Gear idle
        Outfit(Atlas,Size,0,*this,Choice,Fit,IdleAngle,Colors,Mir,false,false,Garb,IdleAngle);
        // Cells 4..11: TRUE 8-frame Walk preview (interleaving Kit Contact/Pass + MidKit Down/High!)
        for (int S=0;S<8;++S)
            Outfit(Atlas,Size,4+S,*this,Choice,Fit,DirAngle,Colors,Mir,false,false,Garb,Row*4+(S/2),nullptr,FString(),nullptr,S,-1,(S&1)?Dir*4+(S/2):-1);
        // Cells 12..19: TRUE 8-frame Run preview (interleaving Kit Run + MidKit Absorb/Airborne!)
        for (int S=0;S<8;++S)
            Outfit(Atlas,Size,12+S,*this,Choice,Fit,DirAngle,Colors,Mir,false,true,Garb,Row*4+(S/2)+12,nullptr,FString(),nullptr,S,-1,(S&1)?12+Dir*4+(S/2):-1);
        // Cells 20..23: 4-frame Sit-Down -> Seated preview
        static constexpr int PreviewSit[4][4]={{12,12,13,13},{0,1,2,3},{8,9,10,11},{14,14,15,15}};
        for (int K=0;K<4;++K)
        {
            const int SitIdx=PreviewSit[IdleAngle][K];
            const int SitAngle=SitIdx<8?1:SitIdx<12?2:SitIdx<14?0:3;
            Outfit(Atlas,Size,20+K,*this,Choice,Fit,SitAngle,Colors,Mir,false,false,Garb,SitAngle,nullptr,FString(),nullptr,-1,SitIdx,-1);
        }
    }
    if (!World)
    {
        // The second cell of the idle row holds the class portrait. Keep the
        // three directional travel sets intact for rotation, walk and run.
        const FString Cut=ClassCut(Sheet.P.CharacterClass);
        if (CachedClass!=Cut)
        {
            CachedClass.Reset();
            if (!ClassKit.Load(Cut)) return false;
            CachedClass=Cut;
        }
        Outfit(Atlas,Size,1,*this,Choice,Fit,1,Colors,false,false,false,0,Choice.PortraitTile(),&ClassKit,Cut);
        if(Proof){*Proof=MoveTemp(Atlas);return true;}
        // One draw call per thumbnail, with the actual selected skin, hair,
        // beard and face. Four columns match Layer's strip addressing.
        constexpr int Side=96;
        FImage Icons(4*Side,IconRows*Side,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        FMemory::Memzero(Icons.RawData.GetData(),Icons.RawData.Num());
        auto Icon=[&](int Index,FChoice C){
            const bool LongBeard=C.Beard>=33;
            const FVector2D Pin(272,LongBeard?322.:359.);
            const float Scale=LongBeard?2.05f:2.35f;
            if(C.Hair<24&&C.Kind<8)
                Locks(Icons,Side,Index,Lining,C,Pin,Scale,Colors,false,false,true);
            HeadLayers(Icons,Side,Index,*this,C,1,Pin,Scale,Colors,false,false);
        };
        for(int I=0;I<Faces.Num();++I){auto C=Choice;C.Face=I;Icon(I,C);}
        for(int I=0;I<Styles.Num();++I){auto C=Choice;C.Hair=I;Icon(HairStart+I,C);}
        for(int I=0;I<Beards.Num();++I){auto C=Choice;C.Beard=BeardSlot(Beards[I]);Icon(BeardStart+I,C);}
        Portraits.Upload(Icons);
    }
    if(Proof){*Proof=MoveTemp(Atlas);return true;}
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
        const int JoinStart=Kind==12?107:82+Sheet.CollarDrop()/2;
        for (int I=0;I<68;++I)
        {
            const bool SitFrame=I>=PlayerSit;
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
                if (!SitFrame&&Y>=JoinStart&&Y<JoinStart+32&&Width<4) {UE_LOG(LogTemp,Error,TEXT("Tailor join %s %s %d %d %d"),*Sheet.P.Species,*Look.Sex,Garb,I,Y);return false;}
            }
            const int MinFoot=(I>=PlayerRunOdd||(I>=16&&I<28))?214:218;
            if (Foot<MinFoot||Foot>232) {UE_LOG(LogTemp,Error,TEXT("Tailor sole %s %d %d %d"),*Look.Sex,Garb,I,Foot);return false;}
        }
        FString File=FString::Printf(TEXT("Tailor-%s-%d-%d.png"),*Sheet.P.Species,Style,Garb);
        FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Agent")/File),Sample);
    }
    Sprite.Upload(Atlas);
    return true;
}
}
