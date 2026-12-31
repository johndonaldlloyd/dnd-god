#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
using namespace Expedition;
static Run Arrive(int End)
{
    Draft D;
    D.Screen=Page::Review;
    Run R;
    assert(D.Build(R,42));
    for(int I:{1,4,5,8,9,End}) assert(R.Explore(I));
    return R;
}
int main()
{
    auto Safe=Arrive(Journey::Give),Raid=Arrive(Journey::Leave);
    assert(Safe.World().Status(1).Store.Food==Raid.World().Status(1).Store.Food);
    assert(!Safe.Explore(15) && Safe.Explore(14) && Raid.Explore(14));
    assert(RoadView(Safe).Lines[4]!=RoadView(Raid).Lines[4]);
    assert(Safe.Return().Reply(Safe.World().People().News,2)==Raid.Return().Reply(Raid.World().People().News,2));
    assert(!Safe.Explore(14) && Safe.Explore(15) && !Safe.Explore(15));
    Run Copy;
    assert(Copy.Load(Safe.Save()) && Copy.Save()==Safe.Save() && Copy.World().People().News.View(1,9).Trust==2);
    assert(Copy.World().People().News.View(2,9).Trust==1);
}
