#include "PartnerStreet.h"

namespace Crew
{
namespace Navigation
{
// A short local route is enough to get around another pedestrian, a queue,
// or the whole party. The script still owns the destination and the job.
constexpr int Half=15,Side=2*Half+1;
constexpr double Cell=24.,Horizon=276.;
struct FObstacle
{
    FVector2D Pos;
    double RadiusSq;
};
struct FSearch
{
    const FStreet& Street;
    int Index;
    FVector2D Start,Forward;
    TArray<FObstacle,TInlineAllocator<32>> Obstacles;

    FSearch(const FStreet& World,int Who,FVector2D Direction)
        :Street(World),Index(Who),Start(World.People[Who]->Pos),Forward(Direction)
    {
        auto Add=[&](FVector2D Pos,double Radius)
        {
            double D2=FVector2D::DistSquared(Start,Pos);
            if (D2>FMath::Square(625.)) return;
            // Someone who comes right up to us must still be able to move away.
            Obstacles.Add({Pos,FMath::Min(FMath::Square(Radius),FMath::Max(0.,D2-.01))});
        };
        for (int J=0;J<World.People.Num();++J)
        {
            const auto& Other=*World.People[J];
            if (Who==J||Other.OnDeck) continue;
            Add(Other.Pos,FStreet::PersonalSpace(*World.People[Who],Other)+(Other.Roaming()?22.:10.));
        }
        for (int J=2;J<=World.Joined()*14;J+=2) Add(World.Trail[J],74.);
    }

    bool Clear(FVector2D From,FVector2D To) const
    {
        const FVector2D V=To-From;
        const double LenSq=V.SizeSquared();
        for (const auto& O:Obstacles)
        {
            const double T=LenSq>.001?FMath::Clamp(((O.Pos-From)|V)/LenSq,0.,1.):0.;
            if (FVector2D::DistSquared(O.Pos,From+V*T)<O.RadiusSq) return false;
        }
        const int Steps=FMath::Max(1,FMath::CeilToInt(FMath::Sqrt(LenSq)/10.));
        for (int N=1;N<=Steps;++N)
            if (!Street.ClearGround(From+V*(double(N)/Steps),Index)) return false;
        return true;
    }

    // Bounded eight-neighbor A*. Prefer passing to one's own right on an
    // even split. Opposing walkers then choose opposite sides of the street.
    void Route(FVector2D Aim,TArray<FVector2D>& Path) const
    {
        constexpr int Center=Half*Side+Half;
        auto Point=[&](int K){return Start+FVector2D(K%Side-Half,K/Side-Half)*Cell;};
        struct FVisit {double Cost=UE_BIG_NUMBER;int Parent=-1;bool Closed=false;};
        struct FEntry {int Key; double Score; bool operator<(const FEntry& B)const{return Score<B.Score;}};
        FVisit Nodes[Side*Side];
        TArray<FEntry,TInlineAllocator<128>> Open;
        Nodes[Center].Cost=0;
        Open.HeapPush(FEntry{Center,0});
        int Best=Center;
        double Closest=FVector2D::Distance(Start,Aim);
        while (!Open.IsEmpty())
        {
            FEntry E;
            Open.HeapPop(E,EAllowShrinking::No);
            const int K=E.Key;
            if (Nodes[K].Closed) continue;
            Nodes[K].Closed=true;
            const FVector2D P=Point(K);
            const double Gap=FVector2D::Distance(P,Aim);
            if (Gap<Closest) {Best=K;Closest=Gap;}
            if (Gap<Cell) break;
            for (int Y=-1;Y<=1;++Y) for (int X=-1;X<=1;++X)
            {
                if (K%Side+X<0||K%Side+X>=Side||K/Side+Y<0||K/Side+Y>=Side) continue;
                const int J=K+X+Y*Side;
                if (Nodes[J].Closed) continue;
                const auto Q=Point(J);
                const double SideBias=((Q-Start)^Forward)>.01?1.5:0.;
                const double Cost=Nodes[K].Cost+(X&&Y?Cell*UE_SQRT_2:Cell)+SideBias;
                if (Cost>=Nodes[J].Cost||!Clear(P,Q)) continue;
                Nodes[J].Cost=Cost;
                Nodes[J].Parent=K;
                Open.HeapPush(FEntry{J,Cost+FVector2D::Distance(Q,Aim)});
            }
        }
        // String-pull in reverse order. The next bend is at the end so a
        // completed leg can be popped without shifting the rest of the path.
        for (int K=Best;K!=Center;K=Nodes[K].Parent)
        {
            const auto P=Point(K);
            if (Path.Num()>1&&Clear(Path[Path.Num()-2],P)) Path.Pop(EAllowShrinking::No);
            Path.Add(P);
            if (Clear(Start,P)) break;
        }
    }
};
}

bool FStreet::WalkResident(int Index,double Dt,FVector2D& Next,int& Facing)
{
    using namespace Navigation;
    auto& W=*People[Index];
    const auto& Dest=W.Script[W.Cue].Destination;
    const FVector2D Goal(Dest.X,Dest.Y);
    const FVector2D Direct=Goal-W.Pos;
    const double Remaining=Direct.Size();
    const bool Porter=Index==15;
    // A deck route has measured foot heights and a narrow physical edge.
    // Yield there instead of finding a shortcut across the water.
    const bool Fixed=W.OnDeck||Porter;
    if (!Fixed&&Clock>=W.NextSearch)
    {
        FSearch Search(*this,Index,Direct.GetSafeNormal());
        const auto Aim=W.Pos+Direct.GetClampedToMaxSize(Horizon);
        if (W.Detour.IsEmpty()||!Search.Clear(W.Pos,W.Detour.Last()))
        {
            W.Detour.Reset();
            if (!Search.Clear(W.Pos,Aim)) Search.Route(Aim,W.Detour);
        }
        W.NextSearch=Clock+.16+.01*(Index%5);
    }
    const FVector2D Target=W.Detour.IsEmpty()?Goal:W.Detour.Last();
    const FVector2D Delta=Target-W.Pos;
    const double T=FMath::Min(1.,Dt*W.Speed/FMath::Max(.001,Delta.Size()));
    const auto Step=W.Pos+Delta*T;
    bool Free=true;
    if (W.OnDeck||(Porter&&Step.X>125))
    {
        for (int J=4;J<People.Num()&&Free;++J)
        {
            const auto& Other=*People[J];
            if (J!=Index&&(Other.OnDeck||J==15))
                Free=FVector2D::DistSquared(Step,Other.Pos)>=FMath::Square(PersonalSpace(W,Other));
        }
    }
    else
    {
        Free=CanStand(Step,Index);
        for (int J=0;Free&&J<=Joined()*14;J+=2)
            Free=FVector2D::DistSquared(Step,Trail[J])>=74.*74.;
    }
    if (!Free)
    {
        W.Blocked+=Dt;
        W.Detour.Reset();
        // At an occupied shop counter, stop within speaking distance.
        // Never skip the porter's pickup or a waypoint across the street.
        return !Fixed&&Remaining<108.&&W.Blocked>.65;
    }
    W.Blocked=0;
    Next=Step;
    if (Delta.SizeSquared()>.01)
    {
        if (Porter&&FMath::Abs(Delta.X)>FMath::Abs(Delta.Y)*1.5) Facing=Delta.X>0?4:0;
        else if (FMath::Abs(Delta.Y)>.01) Facing=Delta.Y<0?6:2;
    }
    if (W.Detour.IsEmpty())
    {
        W.HeightAtFeet=FMath::Lerp(W.HeightAtFeet,Dest.Z,T);
        return T>=1.;
    }
    if (T>=1.) {W.Detour.Pop(EAllowShrinking::No);W.NextSearch=0;}
    return false;
}
}
