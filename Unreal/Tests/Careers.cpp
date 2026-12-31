#include "../Source/Stillwater/People.h"
#include <cassert>
using namespace StillwaterPeople;
using StillwaterReputation::Deed;

static Population Start(const CareerRules& Rules)
{
    Population W(Rules);
    assert(W.Add(1,3,{2,true,false}) && W.Add(2,3,{2,true,false}));
    assert(W.Name(1,"Finch"));
    W.News.Witness(1001,9,Deed::GiveQuarter,{1});
    W.News.Witness(1002,9,Deed::KeepPromise,{1});
    assert(W.Enlist(1,9) && W.Equip(1,9,"bow"));
    return W;
}

int main()
{
    CareerRules Epic{{},18,12,{"fighter","ranger"},true};
    for (int i=1;i<=16;++i) Epic.Milestones.insert(i*7);
    auto W=Start(Epic);
    const auto& P=W.Get(1);
    for (int d=1;d<=120;++d)
    {
        W.Advance(d);
        assert(W.Resolve(d,1,Craft::Guard,2));
        assert(!W.Resolve(d,1,Craft::Guard,2));
        if (d==7) assert(P.ActiveCR()==4);
    }
    assert(P.ActiveCR()==18 && P.OriginCR==3 && !P.FullRecruit);
    assert(W.Get(2).ActiveCR()==3 && W.Get(2).Mastery(Craft::Guard)==12);
    const ClassBuild Mix{{"fighter",8},{"ranger",4}};
    assert(!W.AdoptClasses(1,8,Mix));
    assert(!W.AdoptClasses(1,9,{{"fighter",13}}));
    assert(!W.AdoptClasses(1,9,{{"fighter",11}}));
    assert(!W.AdoptClasses(1,9,{{"fighter",12},{"ranger",0}}));
    assert(!W.AdoptClasses(1,9,{{"mage",12}}) && !P.FullRecruit);
    assert(W.AdoptClasses(1,9,Mix) && !P.ActiveCR() && P.Classes==Mix);
    assert(P.FullRecruit && P.Promoted==120 && W.Service(1)==120);
    assert(P.Bonds.at(2)==120 && P.Loadout.Gear=="bow" && P.Name=="Finch");
    assert(!W.AdoptClasses(1,9,{{"ranger",12}}));

    auto Other=Start({{1},6,5,{"fighter","ranger"},false});
    Other.Advance(120);
    assert(Other.Get(1).ActiveCR()==3 && Other.Get(1).Bonds.empty());
    assert(!Other.AdoptClasses(1,9,{{"fighter",3},{"ranger",2}}));
    assert(Other.Promote(1,9) && Other.AdoptClasses(1,9,{{"fighter",5}}));
    assert(Other.Resolve(1,1,Craft::Guard) && Other.Get(1).VeteranCR==3);
    assert(P.Classes==Mix);
}
