#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
using namespace Expedition;
static Run Begin(int Seed=42)
{
    Draft D;
    D.Screen=Page::Review;
    D.Region=Seed%3;
    Run R;
    assert(D.Build(R,Seed) && !R.Explore(26));
    for (int I:{R.Road().Map.Linked(1,4) ? 1 : 3,4,5,8,9,10,14,15,16,19,20,20,20,22,23}) assert(R.Explore(I));
    auto Old=R.Save();
    Run Copy;
    assert(Copy.Load(Old) && Copy.Save()==Old && Copy.Explore(26));
    return Copy;
}
int main()
{
    for (int Seed=0;Seed<90;++Seed)
    {
        auto R=Begin(Seed);
        auto Before=R.RegionWar().Owner;
        assert(R.Explore(2) && !R.Explore(2) && R.Explore(0) && R.Explore(0));
        assert(R.RegionWar().Owner==Before);
        for(int I=0;I<30;++I) assert(R.Explore(0));
        auto& F=R.RegionWar();
        assert(F.Changes>0 && F.Owner[0]==0 && F.Owner[4]==1 && F.Owner[8]==2);
        Run Copy;
        assert(Copy.Load(R.Save()) && RoadView(Copy).Nodes==RoadView(R).Nodes && Copy.World().CompletedDay()==F.Day);
        Host H;
        assert(H.Restore(R.Save()));
        int Lead=H.Connect(0),Guest=H.Connect(1);
        assert(!H.Travel(Guest,R.Revision(),0) && H.Travel(Lead,R.Revision(),0) && !H.Travel(Lead,R.Revision(),0));
    }
    auto C=Begin();
    assert(C.Explore(3) && !C.Explore(3) && C.Explore(4));
    assert(C.RegionWar().Day==4 && C.RegionWar().Party.Miri.Confided);
    assert(C.Explore(2) && C.Explore(0));
    assert(C.RegionWar().Party.Miri.Fulfilled && C.RegionWar().Party.Bond==3);
    Run Again;
    assert(Again.Load(C.Save()) && RoadView(Again).Lines==RoadView(C).Lines);
    Companions Solo;
    assert(!Solo.Talk(3) && !Solo.Talk(4));
    Solo.Finch.Joined=true;
    Solo.Night(false,true,0);
    Solo.Night(false,true,1);
    assert(Solo.Finch.Fulfilled && Solo.Finch.Loyal() && !Solo.Miri.Fulfilled);
}
