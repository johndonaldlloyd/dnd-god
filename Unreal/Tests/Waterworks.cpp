#include "../Source/Stillwater/ValleyWorkers.h"
#include <cassert>
#include <random>
using namespace StillwaterValley;
int main()
{
    Valley Left, Right;
    auto Apply=[](Valley& V, Order O,int At=0) { assert(V.Apply(O,At,V.Revision())==Result::Applied); };
    // Exactly enough to drink closes trade but is not a missed ration.
    Valley Forecast;
    const auto Original=Forecast.Save();
    assert(Forecast.AtDawn(1).Water==2 && !Forecast.AtDawn(1).Trading());
    assert(Forecast.Save()==Original && Forecast.Day==0);
    Apply(Forecast,Order::Rest);
    assert(Forecast.AtDawn(1).Water==0 && Forecast.AtDawn(1).ShortageDays==0);
    Apply(Forecast,Order::Rest);
    assert(Forecast.AtDawn(1).ShortageDays==1);
    Apply(Forecast,Order::Share);
    assert(Forecast.AtDawn(1).ShortageDays==0 && Forecast.AtDawn(0).Water==5);
    Apply(Forecast,Order::Restore);
    assert(Forecast.AtDawn(0).Water==4);
    for (int i=0;i<3;++i) Apply(Left,Order::Rest,-1);
    assert(Left.Towns[1].ShortageDays==1 && !Left.Towns[1].Trading());
    assert(Left.Towns[1].Price()>Left.Towns[0].Price());
    assert(Right.Towns[1].Trading());
    assert(Left.Apply(Order::Haul,1,3)==Result::OutOfReach);
    Apply(Left,Order::Haul);
    assert(Left.Apply(Order::Haul,0,3)==Result::Stale);
    Valley Return;
    assert(Return.Load(Left.Save()) && Return.Carrying);
    Apply(Return,Order::Deliver,1);
    assert(Return.Apply(Order::Deliver,1,5)==Result::MissingStock);
    Apply(Return,Order::Share);
    Apply(Return,Order::Restore);
    Apply(Return,Order::Haul);
    Apply(Return,Order::Deliver,1);
    for (int i=0;i<30;++i) Apply(Return,Order::Rest);
    assert(Return.Towns[1].Trading() && Return.Towns[1].ShortageDays==1);
    assert(Left.Carrying && !Left.Repaired);
    Apply(Right,Order::Share);
    for(int i=0;i<5;++i) Apply(Right,Order::Rest);
    assert(Right.Towns[0].ShortageDays==1 && Right.Towns[1].ShortageDays==0);
    auto Saved=Return.Save();
    for (auto Bad : {Saved+"X", Saved.substr(0,Saved.size()-1), std::string("valley-v2:")})
        assert(!Return.Load(Bad) && Return.Save()==Saved);
    std::mt19937 Dice(512);
    constexpr Order Moves[]={Order::Rest,Order::Restore,Order::Share,Order::Divert,Order::Haul,Order::Deliver};
    for (int Run=0;Run<1000;++Run)
    {
        Valley A;
        for (int Step=0;Step<120;++Step)
        {
            const auto Before=A.Save();
            const auto Move=Moves[Dice()%6];
            const Town Predicted[]={A.AtDawn(0),A.AtDawn(1)};
            const auto ResultCode=A.Apply(Move,Dice()%2,A.Revision());
            if (Move==Order::Rest)
                for (int I=0;I<2;++I)
                    assert(Predicted[I].Water==A.Towns[I].Water &&
                           Predicted[I].ShortageDays==A.Towns[I].ShortageDays);
            if (ResultCode!=Result::Applied) assert(Before==A.Save());
            for (auto T:A.Towns) assert(T.Water>=0 && T.Water<=8);
        }
        Valley B;
        assert(B.Load(A.Save()) && B.Save()==A.Save() && A.Day==B.Day);
        for (Worker Who:{Worker::Keeper,Worker::Clerk})
            assert(Listen(A,Who)==Listen(B,Who));
        assert(A.Carrying==B.Carrying && A.Diverted==B.Diverted && A.Repaired==B.Repaired);
        for(int I=0;I<2;++I) assert(A.Towns[I].Water==B.Towns[I].Water &&
            A.Towns[I].ShortageDays==B.Towns[I].ShortageDays);
    }
}
