#include "PartnerArt.h"

namespace Crew
{
// A small eight-pose pixel rig. The planted foot travels backwards at a
// constant rate, then clears the ground and swings past the supporting knee.
// The original outfit supplies the upper body, hands and boot colours.
void WalkPoses(FImage& Strip,const FAtlas& Body,const FSheet& Sheet,int Facing,float SX,float SY,bool World)
{
    constexpr int Travel[]={19,10,0,-10,-19,-14,0,13};
    constexpr int Lift[]={0,0,0,0,0,7,10,5};
    constexpr int Bend[]={1,2,2,1,0,4,7,4};
    constexpr int Rise[]={0,-1,1,2};
    constexpr int Swing[]={-10,-7,-1,6,10,7,1,-6};
    constexpr int Stride=136;
    const float Side=FMath::Sin(Facing*UE_PI/4),Front=FMath::Cos(Facing*UE_PI/4);
    const auto& Job=Sheet.P.CharacterClass;
    const bool Gown=Job==TEXT("wizard")||Job==TEXT("cleric")||Job==TEXT("sorcerer")||Job==TEXT("druid")||Job==TEXT("warlock");
    const bool Armor=Job==TEXT("fighter")||Job==TEXT("paladin");
    auto Pixels=Strip.AsBGRA8();
    auto Xp=[=](float X){return FMath::RoundToInt(68+(X-68)*SX);};
    auto Yp=[=](float Y){return FMath::RoundToInt(114+(Y-114)*SY);};
    auto Source=[&](int X,int Y){return Pixels[Y*Strip.SizeX+X];};
    auto Tone=[](FColor C,float V)
    {
        return FColor(FMath::Min(255,int(C.R*V)),FMath::Min(255,int(C.G*V)),FMath::Min(255,int(C.B*V)),C.A);
    };
    auto Swatch=[&](int Y)
    {
        FColor Result(87,60,47);
        int Best=0;
        for (int V=Y-2;V<=Y+2;++V)
        for (int X=54;X<83;++X)
        {
            FColor C=Source(Xp(X),Yp(V));
            int Value=C.R+C.G+C.B;
            if (C.A&&Value>Best) {Best=Value;Result=C;}
        }
        return Result;
    };
    const FColor Leg=Swatch(91),Boot=Swatch(106);
    for (int Pose=0;Pose<8;++Pose)
    {
        const int Base=Stride*Strip.SizeX+Pose*Stride;
        const int Up=Rise[Pose%4];
        const int Bob=FMath::RoundToInt(Front*Swing[Pose]*.12f);
        auto Put=[&](int X,int Y,FColor C){Pixels[Base+Y*Strip.SizeX+X]=C;};
        // Tapered pixel strokes with an ink contour, shaded edges and a
        // narrow highlight. Normals in alpha are read only by the street.
        float Depth=1;
        auto Stroke=[&](FVector2f A,FVector2f B,float RA,float RB,FColor Color)
        {
            const FVector2f Axis=B-A;
            const float Len=FMath::Max(Axis.SizeSquared(),.001f);
            int Pad=FMath::CeilToInt(FMath::Max(RA,RB))+1;
            for (int Y=int(FMath::Min(A.Y,B.Y))-Pad;Y<=int(FMath::Max(A.Y,B.Y))+Pad;++Y)
            for (int X=int(FMath::Min(A.X,B.X))-Pad;X<=int(FMath::Max(A.X,B.X))+Pad;++X)
            {
                FVector2f D=FVector2f(X,Y)-A;
                float T=FMath::Clamp(FVector2f::DotProduct(D,Axis)/Len,0.f,1.f);
                D-=T*Axis;
                float R=FMath::Lerp(RA,RB,T);
                if (D.SizeSquared()>R*R) continue;
                float Shade=(D.X+.72f*D.Y)/R;
                FColor C=Tone(Color,Depth*(Shade<-.45f?1.f:Shade<.29f?.79f:.56f));
                if (D.SizeSquared()>(R-1)*(R-1)) C=FColor(36,26,35);
                C.A=World?(136+16*FMath::RoundToInt(D.X*5/R)-FMath::RoundToInt(D.Y*5/R)):255;
                Put(X,Y,C);
            }
        };
        for (int Layer=0;Layer<2;++Layer)
        {
            int Sign=(Side<0?-1:1)*(Layer?1:-1);
            int I=(Pose+(Sign>0?0:4))%8;
            Depth=Layer?1.f:.72f;
            float F=Travel[I],Z=Lift[I];
            float Width=FMath::Max(.8f,SX);
            FVector2f Hip(Xp(68+Sign*6*Front)+Bob,Yp(78)-Up);
            FVector2f Ankle(Xp(68+Sign*8*Front+Side*F),Yp(107+Front*.20f*F+Sign*Side*1.6f-Z));
            FVector2f Knee=(Hip+Ankle)*.5f+FVector2f(Side*Bend[I],-Z*.36f);
            FVector2f Toe=Ankle+FVector2f(7*Side+Sign*Front*3,I==5?5.f:I==0?1.f:3.f);
            FVector2f Cuff=FMath::Lerp(Knee,Ankle,.34f);
            Stroke(Hip,Knee,7*Width,5.6f*Width,Leg);
            Stroke(Knee,Cuff,5.6f*Width,4.8f*Width,Tone(Leg,.84f));
            Stroke(Cuff,Ankle,5.6f*Width,4.5f*Width,Boot);
            Stroke(Cuff,Cuff+FVector2f(0,1),5.8f*Width,5.8f*Width,Tone(Boot,Armor?1.f:1.16f));
            Stroke(Ankle+FVector2f(0,2),Toe,4.9f*Width,4*Width,Boot);
        }
        // Swing the visible sleeve from the shoulder, with the hand opposed
        // to the leading foot. The rear view keeps the cape above the arms.
        int Arm=(Facing>4?8-Facing:Facing)*60;
        const int HandX=Xp(Facing>4?136-Body.Hands[Arm]:Body.Hands[Arm]);
        const int HandY=Yp(Body.Hands[Arm+1]);
        const int ShoulderY=Yp(56);
        const int ShoulderX=Xp(68-13*Front*(Facing>4?-1:1));
        const int Extent=FMath::RoundToInt(FMath::Abs(Side)*Swing[Pose]*SX);
        auto Sleeve=[&](int X,int Y)
        {
            if (Y<=ShoulderY || Y>HandY+5 || FMath::Abs(Side)<.1f) return false;
            float U=FMath::Min(1.f,float(Y-ShoulderY)/FMath::Max(1,HandY-ShoulderY));
            return FMath::Abs(X-FMath::Lerp(float(ShoulderX),float(HandX),U))<=(U>.76f?5:6)*SX;
        };
        for (int Y=0;Y<=Yp(Gown?101:90);++Y)
        for (int X=10;X<126;++X)
        {
            FColor C=Source(X,Y);
            if (!C.A) continue;
            bool Cape=(C.B>C.R*1.13f && C.B>C.G*1.08f);
            if (Y>Yp(Gown?100:82)&&!Cape&&!Sleeve(X,Y)&&!(FMath::Abs(X-68)>15&&Y<=HandY+5)) continue;
            if (Sleeve(X,Y))
            {
                if (FMath::Abs(X-68)>10||Y>Yp(81)) continue;
                C=Tone(Source(68+(X>68?-7:7),Y),.77f);
                if (!C.A) continue;
            }
            Put(X+Bob,Y-Up,C);
        }
        for (int Y=ShoulderY;Y<=HandY+5;++Y)
        for (int X=HandX-14;X<=HandX+14;++X)
        {
            if (!Sleeve(X,Y)) continue;
            auto C=Source(X,Y);
            if (!C.A) continue;
            float T=float(Y-ShoulderY)/FMath::Max(1,HandY-ShoulderY);
            Put(X+Bob+FMath::RoundToInt(T*Extent),Y-Up-FMath::RoundToInt(T*FMath::Abs(Extent)*.18f),C);
        }
    }
}
}
