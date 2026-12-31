#include "../Source/Stillwater/People.h"
#include <cassert>
using namespace StillwaterPeople;
using StillwaterReputation::Deed;
int main()
{
    Population W;
    assert(W.Add(1,3,{2,false,true}) && W.Add(2,1,{2,true,false}));
    assert(!W.Add(1,9,{}));
    const auto& Scout=W.Get(1);
    assert(W.Name(1,"Fen") && !Scout.Commander);
    W.News.Witness(1,9,Deed::ShowForce,{1});
    W.News.Witness(2,9,Deed::GiveQuarter,{1,2});
    assert(!W.Enlist(1,9));
    W.News.Witness(3,9,Deed::KeepPromise,{1,2});
    assert(W.Enlist(1,9) && !W.Enlist(1,9));
    assert(!W.Customize(1,8,{}));
    assert(W.Customize(1,9,{"grey cloak","recruit","bow","screen"}));
    for(int Day=1;Day<=120;++Day)
    {
        W.Advance(Day);
        assert(W.Resolve(Day,2,Craft::Medicine));
        if(Day%3==0) assert(W.Resolve(200+Day,1,Craft::Scouting,2));
    }
    assert(!W.Resolve(120,2,Craft::Medicine));
    assert(W.Service(1)==120 && Scout.OriginCR==3 && Scout.Loadout.Role=="recruit");
    assert(Scout.Mastery(Craft::Scouting)==4 && !Scout.Mastery(Craft::Command));
    assert(Scout.Bonds.at(2)==40 && W.Get(2).Bonds.at(1)==40);
    assert(W.Service(2)==0 && W.Get(2).Mastery(Craft::Medicine)==12);
    assert(W.Resolve(500,1,Craft::Medicine,2) && Scout.Practice.at(Craft::Medicine)==2);
    assert(W.Enlist(2,9) && W.Get(2).Mastery(Craft::Medicine)==12);
    assert(W.News.View(1,9).Trust==2);
    W.Advance(160);
    assert(W.Service(1)==160 && Scout.Mastery(Craft::Scouting)==4);
}
