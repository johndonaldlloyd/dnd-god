#include "../Source/Stillwater/ValleyWorkers.h"
#include "../Source/Stillwater/ValleyJournal.h"
#include <cassert>
using namespace StillwaterValley;

static void Act(Valley& V,Order Action)
{
    assert(V.Apply(Action,Action==Order::Deliver ? 1 : 0,V.Revision())==Result::Applied);
}

struct LocalSlots
{
    Slot Files[2];
    Slot Read(int I) const { return Files[I]; }
    bool Write(int I,const std::string& Bytes)
    {
        Files[I]={FileState::Present,Bytes};
        return true;
    }
};

int main()
{
    constexpr Worker Pell=Worker::Keeper, Sedge=Worker::Clerk;
    Valley V;
    const auto Stall=Station(V,Sedge);
    assert(Stall.WithinEarshot(Stall.X+180,Stall.Y,95));
    assert(!Stall.WithinEarshot(Stall.X+181,Stall.Y,95));
    assert(!Stall.WithinEarshot(Stall.X,Stall.Y,300));
    assert(!Station(V,Pell).WithinEarshot(Stall.X,Stall.Y,95));
    const auto Initial=Listen(V,Sedge);
    assert(V.Revision()==0 && V.Day==0);
    assert(V.Apply(Order::Restore,1,0)==Result::OutOfReach);
    assert(V.Apply(Order::Share,0,1)==Result::Stale);
    assert(V.GateWitness().RepairDay<0 && V.GateWitness().FlowDay<0);
    Act(V,Order::Share);
    Act(V,Order::Restore);
    assert(Listen(V,Sedge)==Initial && V.GateWitness().RepairDay==0);
    assert(Listen(V,Pell)[1].find("raised")!=std::string::npos);
    Valley Replay;
    assert(Replay.Load(V.Save()) && Listen(Replay,Sedge)==Initial);
    Act(Replay,Order::Rest);
    assert(Replay.Save()=="valley-v1:sr.#118535731");
    assert(Replay.GateReport().Sharing && Replay.GateReport().RepairDay==0);
    const auto Report=Listen(Replay,Sedge);
    assert(Report[1].find("Pell")!=std::string::npos && Report[2].find("day 0")!=std::string::npos);
    Act(Replay,Order::Divert);
    assert(Listen(Replay,Sedge)==Report && !Replay.GateWitness().Sharing);
    Act(Replay,Order::Rest);
    assert(!Replay.Towns[1].Trading() && Replay.GateReport().Sharing);
    const auto Houses=Station(Replay,Sedge);
    assert(!Houses.WithinEarshot(Stall.X,Stall.Y,95));
    Act(Replay,Order::Haul);
    Act(Replay,Order::Deliver);
    assert(Replay.DeliveryWitness()<0 && Listen(Replay,Sedge)==Report);
    assert(Station(Replay,Sedge).WithinEarshot(Stall.X,Stall.Y,95));
    // Two changes in one day produce one current report at the next open dawn.
    Act(Replay,Order::Share);
    Act(Replay,Order::Divert);
    Act(Replay,Order::Haul);
    Act(Replay,Order::Deliver);
    Act(Replay,Order::Rest);
    assert(!Replay.GateReport().Sharing && Replay.GateReport().FlowDay==2);
    assert(Replay.DeliveryWitness()==2 && Replay.DeliveryReport()<0);
    Act(Replay,Order::Rest);
    assert(Replay.DeliveryReport()==2 && V.DeliveryWitness()<0);
    Valley Restored;
    assert(Restored.Load(Replay.Save()));
    for (Worker Who:{Pell,Sedge}) assert(Listen(Restored,Who)==Listen(Replay,Who));

    // Equal inventory and elapsed time, but only one arrival had a witness.
    Valley Quiet, Public;
    Act(Quiet,Order::Rest);
    for (auto* Run:{&Quiet,&Public})
    {
        Act(*Run,Order::Haul);
        Act(*Run,Order::Deliver);
        assert(Run->DeliveryReport()<0);
    }
    Act(Public,Order::Rest);
    assert(Quiet.Day==Public.Day);
    for (int I:{0,1}) assert(Quiet.Towns[I].Water==Public.Towns[I].Water);
    assert(Quiet.DeliveryWitness()<0 && Public.DeliveryWitness()==0);
    assert(Quiet.DeliveryReport()<0 && Public.DeliveryReport()==0);
    for (Worker Who:{Pell,Sedge}) assert(Listen(Quiet,Who)!=Listen(Public,Who));

    // A lost turn must also roll back its news, including the pending courier.
    Journal J;
    LocalSlots Disk;
    J.Open(Disk);
    for (Order Action:{Order::Haul,Order::Deliver,Order::Rest})
    {
        auto Next=J.View();
        Act(Next,Action);
        assert(J.Commit(Disk,Next));
    }
    assert(J.View().DeliveryReport()==0);
    Disk.Files[1].Bytes.pop_back();
    J.Open(Disk);
    assert(J.State()==Recovery::Fallback && J.View().DeliveryReport()<0);
    assert(J.View().DeliveryWitness()==0);
    auto Next=J.View();
    Act(Next,Order::Rest);
    assert(J.Commit(Disk,Next) && J.View().DeliveryReport()==0);
}
