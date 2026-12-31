#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
using namespace Expedition;
static Run Journal()
{
    Draft D;
    D.Screen=Page::Review;
    Run R;
    assert(D.Build(R,42));
    for(int Key:{1,4,5,8,9,10,14,15,16,19,20,20,20,22,23,26,11}) assert(R.Explore(Key));
    return R;
}
int main()
{
    auto R=Journal();
    for(int Key:{0,2,2,2,3,4,6,12,13,14}) assert(R.Explore(Key));
    assert(!R.Explore(0) && !R.Explore(6) && !R.Explore(13));
    Run Copy;
    assert(Copy.Load(R.Save()) && Copy.RegionWar().Build.Level==4 && Copy.RegionWar().Build.Spells==7);
    assert(Copy.Explore(10) && Copy.Explore(10) && Copy.Explore(5) && Copy.Explore(13));
    assert(Copy.RegionWar().Build.Mana==2 && Copy.RegionWar().Dungeon.Mail==1);
    HeroBook B;
    B.Begin(1,true);
    B.Earn(5000);
    while(B.Level<20) assert(B.Choose(0));
    assert(!B.Choose(2));
}
