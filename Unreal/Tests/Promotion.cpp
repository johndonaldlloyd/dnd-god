#include "../Source/Stillwater/People.h"
#include <cassert>
using namespace StillwaterPeople;
using StillwaterReputation::Deed;
int main()
{
    Population W;
    for (int Id : {1,2,3,4}) assert(W.Add(Id,3,{2,true,false}));
    W.News.Witness(1,9,Deed::GiveQuarter,{1,2,3});
    W.News.Witness(2,9,Deed::KeepPromise,{1,2,3});
    assert(!W.Promote(2,9,"  ") && !W.Get(2).Commander);
    assert(!W.Promote(4,9,"Vale") && W.Get(4).Name.empty());
    assert(W.Promote(2,9,"Ash") && !W.Get(2).CombatDuty);
    assert(W.Enlist(1,9) && W.Enlist(3,9));
    const auto& P=W.Get(1);
    assert(W.Equip(1,9,"bow") && W.AssignCombat(1,9,true));
    assert(P.Name.empty() && !P.FullRecruit && P.Loadout.Gear=="bow");
    assert(W.Name(1,"Finch") && !P.FullRecruit);
    assert(W.Customize(1,9,{"hood","archer","bow","cover"}));
    assert(!W.Equip(1,8,"axe") && !W.AssignCombat(1,8,false) && !W.Promote(1,8));
    assert(W.Roster(9,true,false)==std::vector<int>{2});
    assert(W.Roster(9,false,true)==std::vector<int>{1});
    for(int i=1;i<=120;++i) { W.Advance(i); assert(W.Resolve(i,1,Craft::Guard,3)); }
    assert(W.Promote(1,9) && !W.Promote(1,9,"Other"));
    assert(P.FullRecruit && P.CombatDuty && P.Name=="Finch" && P.Promoted==120);
    assert(P.Loadout.Gear=="bow" && P.Loadout.Tactics=="cover" && W.Service(1)==120);
    assert(P.Bonds.at(3)==120 && P.Mastery(Craft::Guard)==12 && P.OriginCR==3);
    assert(W.Roster(9,false,false).size()==3 && W.Roster(9,true,true)==std::vector<int>{1});
    assert(W.AssignCombat(1,9,false) && P.FullRecruit && P.Loadout.Gear=="bow");
    assert(W.Promote(3,9,"Kite") && !W.Get(3).CombatDuty);
}
