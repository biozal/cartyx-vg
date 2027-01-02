#include "PartnerStreet.h"
#include "PartnerMotion.inl"

namespace Crew
{
void FStreet::Freight(int Side)
{
    FreightSide=Side; // -1 in the carrier's hands, 0 on shore, 1 aboard
    if (PierBox.IsValid()) PierBox->SetActorHiddenInGame(Side!=0);
    if (ShipBox.IsValid()) ShipBox->SetActorHiddenInGame(Side!=1);
}

void FStreet::DirectResidents()
{
    // Feet are in chapter centimetres. Walking cues finish on arrival, never
    // on an elapsed timer. A delayed visitor still has to reach the counter.
    auto Go=[](double X,double Y,double Z=0.){return FCue{EAct::Walk,{X,Y,Z},0};};
    auto Hurry=[](double X,double Y,double Z=0.){return FCue{EAct::Run,{X,Y,Z},0};};
    auto Do=[](double Seconds,int Face=2){return FCue{EAct::Work,{},Seconds,Face};};
    auto Look=[](double Seconds,int Face){return FCue{EAct::Look,{},Seconds,Face};};
    auto Ask=[](int Who,const TCHAR* A,const TCHAR* B){return FCue{EAct::Talk,{},4.75,Who,A,B};};
    auto Set=[&](int Index,std::initializer_list<FCue> Cues)
    {
        auto& W=*People[Index];
        W.Script=Cues;
        W.Elapsed=0;
    };
    // The ten encounter hosts work at their stations. Visitors can interrupt
    // them, but they remain in reach of their story and doorway triggers.
    Set(4,{Go(42,-2105),Do(2.7),Go(42,-2214),Look(1,6),Do(1.85,6),Look(.8,2)});
    Set(5,{Do(2.6,6),Look(.9,6),Do(3.1),Look(1.2,2)});
    Set(6,{Do(2.3),Look(1.5,2),Do(1.9,6),Look(.8,6)});
    Set(7,{Do(3.5,6),Look(1.6,2),Do(2.1),Look(1.5,6)});
    Set(8,{Go(761,9664),Do(2.1),Look(1,6),Go(761,9356),Do(3.6,6)});
    Set(9,{Look(1.7,6),Do(3.6,6),Look(1.5,2),Do(2.25)});
    Set(10,{Do(2.5),Look(1,2),Do(2.6,6),Look(1.6,6)});
    Set(11,{Do(2.8),Look(1.9,2),Do(2.1,6),Look(1.15,6)});
    Set(12,{Look(1.2,2),Do(3.9),Look(1.4,6),Do(2.2,6)});
    Set(13,{Do(3.8,6),Look(1.3,2),Do(2.2),Look(1.05,6)});

    // A customer crosses Market Row, comparing the baker, fish and fruit stalls.
    Set(14,{Go(61,7465),Look(1.6,6),Go(210,7020),Look(2.3,2),Go(98,6620),Go(216,6103),
        Look(2.8,6),Go(60,5590),Go(68,5384),Look(2.5,6),Go(62,5760),Go(76,7320),Go(104,8210)});
    // The porter's route is reversible. One visible crate, two real drop points.
    // Each load is set down on the real oak waist deck (Z = 102 cm) before returning.
    Set(15,{Go(45,-1096),{EAct::Lift,{},1.12,2},Go(74,-1199),Go(188,-1199,7),
        Go(581,-1199,104),Go(708,-1199,102),Go(708,-1306,102),{EAct::Lower,{},1.08,6},
        Go(760,-1210,102),Look(1.2,6),Go(708,-1306,102),{EAct::Lift,{},1.14,6},
        Go(708,-1199,102),Go(581,-1199,104),Go(188,-1199,7),Go(74,-1199),Go(45,-1096),
        {EAct::Lower,{},1.1,2},Go(-8,-1140),Look(1.3,2)});
    Set(16,{Do(2.1,6),Look(1.7,6),Do(3.35),Look(1,2)});
    Set(17,{Do(2.75,6),Look(1,2),Do(2.45),Look(1.6,2)});
    Set(18,{Do(1.9),Look(1,6),Do(2.8,6),Look(1.3,2)});
    // A sealed parcel goes via the side gate to the printing office.
    Set(19,{Hurry(100,10200),Go(144,10680),Go(378,10701),
        Ask(9,TEXT("Is the morning edition set?"),TEXT("Still waiting for the tide list.")),
        Go(148,10701),Go(112,11480),Look(2,2),Hurry(-46,10110)});
    Set(20,{Do(2.1,2),Look(1.6,6),Do(2.4,6),Look(1.7,2)});
    // Meeting house, apothecary and coach yard.
    Set(21,{Go(32,13844),Ask(13,TEXT("Will you ring for the coach?"),TEXT("One bell at dusk.")),
        Go(21,12810),Go(70,12340),Ask(12,TEXT("Anything for a rough crossing?"),TEXT("Chew a sliver of ginger.")),
        Go(-64,12640),Go(-28,14513),Look(2,2)});
    Set(22,{Go(-36,-520),Go(18,-200),Look(1.2,2),Go(-36,-824),Look(2.1,6)});
    Set(23,{Do(2.8,6),Look(1.2,2),Do(2.3),Look(1.4,6)});
    Set(24,{Go(-16,2130),Look(2,2),Go(-28,2490),
        Ask(16,TEXT("Enough line for the loft?"),TEXT("Two coils. Mind the tar.")),
        Go(-16,2950),Look(1.5,2),Go(-16,1860)});
    Set(25,{Do(1.9,2),Look(1.4,6),Do(2.6,6),Look(1.25,2)});
    Set(26,{Do(2.9,6),Look(1.15,2),Do(2.1),Look(1.45,6)});
    // Wharf clerk checks the notice and then reports to the sailor.
    Set(27,{Hurry(28,195),Ask(26,TEXT("How many cases came in?"),TEXT("Six dry. Two took water.")),
        Go(28,-324),Do(2.6,6),Hurry(28,411),Do(2)});
    // Keep both delivery routes clear of the four people posing for the study.
    if (DockPreview)
    {
        Set(22,{Go(-36,-565),Look(1.2,2),Go(-36,-824),Look(2.1,6)});
        Set(27,{Go(28,273),Look(1.2,6),Go(28,511),Do(2)});
    }
    Set(28,{Go(-36,4880),Ask(6,TEXT("What came in this morning?"),TEXT("Cod. Still bright at the gills.")),
        Go(-32,5413),Look(2.25,2),Go(-32,5960),Go(34,6450),Go(215,6550),
        Ask(7,TEXT("Where shall I leave the fish?"),TEXT("At the kitchen door, please.")),
        Go(14,6475),Go(-32,5720),Look(1.75,6),Go(-32,4752)});
    Set(29,{Go(7,7560),Ask(18,TEXT("Are the hoops ready?"),TEXT("One more to fit.")),
        Go(-48,6760),Look(2.4,6),Go(-47,7170),Go(43,7815),Look(1.9,2)});

    // The sailors stand on the exact measured Meshy oak quarterdeck, sunken waist, and bow forecastle!
    // Coordinates match ship_world(lx,ly,lz) in Tools/berth.py (BERTH_WATERLINE = -71.5, SCALE = 11.8).
    // Keep Sailor 30 safely inboard behind the 3D helm wheel on the solid stern quarterdeck (Lx = +50..+54),
    // and Sailor 31 on the port side of the sunken waist (X ~ 622..628), well clear of Porter's X = 708..760 lane!
    Set(30,{Go(648,-1670,355),Look(.6,2),Do(2.5,6),Go(638,-1716,368),Do(2.3,6)});
    Set(31,{Go(625,-1375,101),Ask(30,TEXT("How’s that stern line?"),TEXT("Tight. Give it a little slack.")),
        Go(622,-1292,101),Do(2.25,2),Go(628,-1336,101),Do(1.65,6)});
    Set(32,{Go(771,-953,252),Ask(33,TEXT("All clear forward?"),TEXT("Clear to haul!")),
        Go(790,-873,261),Do(2.55,6),Go(780,-913,256),Do(1.8,2)});
    Set(33,{Go(814,-794,272),Do(2.6,6),Go(836,-727,285),Look(1.1,2),Go(825,-760,278),Do(2.15,6)});
}

void FStreet::MoveResidents(double Dt)
{
    for (int I=4;I<People.Num();++I)
    {
        auto& W=*People[I];
        const auto& Cue=W.Script[W.Cue];
        int Facing=W.Facing;
        FVector2D Next=W.Pos;
        bool Finish=false;
        W.Pose=-1;
        const auto& Art=Motion::Cast[CastShift][I-4];
        auto Face=[&](int J){return People[J]->Pos.Y<W.Pos.Y?6:2;};
        if (LineActor()==I)
        {
            Facing=Face(0);
            const int Beat=int((Clock-LineStart)*8.);
            W.Pose=Art.Social+Motion::Social[1][(I+Line+Beat/32)%4][FMath::Min(23,Beat%32)];
        }
        else if (Talking(I))
        {
            Facing=Face(Chat.A==I?Chat.B:Chat.A);
            const bool Reply=Speaker()==Chat.B;
            const double T=(Clock-Chat.Begin-(Reply?2.32:0.))/(Reply?2.43:2.32);
            const int Beat=FMath::Clamp(int(T*24),0,23);
            W.Pose=Art.Social+Motion::Social[int(Speaker()==I)][(Exchanges+I+int(Reply))%4][Beat];
        }
        else if ((Cue.Act==EAct::Walk||Cue.Act==EAct::Run) && Dt>0)
        {
            const bool Jog=Cue.Act==EAct::Run;
            const double SavedSpeed=W.Speed;
            if (Jog) W.Speed*=1.48;
            Finish=WalkResident(I,Dt,Next,Facing);
            W.Speed=SavedSpeed;
        }
        else if (Dt>0)
        {
            W.Elapsed+=Dt;
            Finish=W.Elapsed>=Cue.Seconds;
            Facing=Cue.Other;
            const float T=FMath::Clamp(float(W.Elapsed/Cue.Seconds),0.f,1.f);
            if (Cue.Act==EAct::Talk)
            {
                int J=Cue.Other;
                Facing=Face(J);
                const bool CanTalk=!Dialog()&&!Map&&!Room()&&Clock-Chat.Begin>7.5&&
                    FMath::Abs(Player.Y-W.Pos.Y)<1040 && FVector2D::Distance(W.Pos,People[J]->Pos)<310;
                if (CanTalk)
                {
                    Chat={I,J,Cue.Line,Cue.Reply,Clock};
                    ++Exchanges;
                    Finish=true;
                }
                else Finish=W.Elapsed>1.35;
            }
            else if (Art.Guard&&GuardPreview&&!W.Carrying&&(Cue.Act==EAct::Work||Cue.Act==EAct::Look))
            {
                W.Pose=Art.Guard+4*(GuardPreview-1)+Motion::Guard[int(W.Elapsed/.26)%12];
            }
            else if (Cue.Act==EAct::Work)
            {
                static constexpr int Sweep[]={0,0,0,1,2,3,4,4,4,5,6,7};
                W.Pose=8+(Art.Lookout?Sweep[FMath::Min(11,int(T*12))]:FMath::Min(7,int(T*8)));
            }
            else if (Cue.Act==EAct::Look)
            {
                const int Beat=FMath::Min(3,int(T*4));
                if (Art.Front) W.Pose=Art.Front+Beat;
                else if (I==15) W.Pose=20+Beat;
                else if (!Art.Lookout&&W.Visits%2) W.Pose=16+Beat;
            }
            else if (Cue.Act==EAct::Lift||Cue.Act==EAct::Lower)
            {
                bool Lift=Cue.Act==EAct::Lift;
                W.Pose=16+FMath::Min(3,int((Lift?T:1-T)*4));
                if (Lift && FreightSide!=-1) Freight(-1);
                if (Finish)
                {
                    W.Carrying=Lift;
                    if (!Lift) {Freight(W.Pos.X>400?1:0);++Transfers;W.Pose=20;}
                }
            }
        }
        if (Finish)
        {
            W.Elapsed=W.Blocked=W.NextSearch=0;
            W.Detour.Reset();
            W.Cue=(W.Cue+1)%W.Script.Num();
            ++W.Visits;
        }
        const bool Running=Cue.Act==EAct::Run&&Next!=W.Pos;
        W.Update(Next,Facing,Next!=W.Pos,Running,Clock+W.Delay,CastShift,(DockPreview||Room())?0.f:CamYaw);
    }
}

}
