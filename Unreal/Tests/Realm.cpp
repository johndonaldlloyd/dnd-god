#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
using namespace Expedition;
static Run Court()
{
    Draft D;
    D.Screen=Page::Review;
    Run R;
    assert(D.Build(R,42));
    for(int Key:{1,4,5,8,9,10,14,15,16,19,20,20,20,22,23,26,10}) assert(R.Explore(Key));
    return R;
}
int main()
{
    auto R=Court();
    for(int I=0;I<32;++I) assert(R.Explore(0));
    const auto& C=R.RegionWar().Record;
    assert(C.Today==32*120 && C.Births>0 && C.Deaths>0 && C.Successions>=3);
    for(int Id:C.Ruler) assert(Id && C.Alive(Id) && C.Age(Id)>=18);
    for(auto P:C.Family) if (P.Parent) assert(C.Family[P.Parent-1].Born<P.Born);
    Run Copy;
    assert(Copy.Load(R.Save()) && Copy.RegionWar().Record.History==C.History && RoadView(Copy).Lines==RoadView(R).Lines);
    Host Server;
    assert(Server.Restore(Copy.Save()));
    int Guest=Server.Connect(1);
    assert(!Server.Travel(Guest,Copy.Revision(),0));
}
