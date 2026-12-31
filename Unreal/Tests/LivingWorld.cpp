#include "../Source/Stillwater/BackgroundWorld.h"
#include <cassert>
using namespace StillwaterPeople;

static void Until(BackgroundWorld& W, int Day, std::size_t Budget=128)
{
    while (W.CompletedDay()<Day)
    {
        auto Done=W.Pump(Day,Budget);
        assert(Done && Done<=Budget);
    }
}

static BackgroundWorld Border()
{
    BackgroundWorld W;
    assert(W.Enable(Layer::Events));
    assert(W.SetNeeds(1,{}) && W.SetNeeds(2,{0,4,0}));
    assert(W.SetMarket(1,{0,10,0,10}) && W.SetMarket(2,{25,0,0,10}));
    assert(!W.Link(1,1,Policy::Cooperative));
    assert(W.Link(1,2,Policy::Expansionist));
    return W;
}

int main()
{
    BackgroundWorld W;
    assert(W.Enable(Layer::Needs) && W.SetNeeds(1,{}));
    assert(W.Commands()->Add(2,3,{}) && W.Register(2,1,Craft::Medicine));
    assert(!W.Enable(Layer::Social));
    Until(W,1);
    assert(W.Inspect(2).Last==Activity::Forage && W.Inspect(2).Personal.Hunger==0);

    BackgroundWorld Town;
    assert(Town.Enable(Layer::Social) && Town.SetNeeds(1,{50,0,0}));
    assert(Town.SetMarket(1,{20,0,0,50}));
    for (int Id : {2,3})
        assert(Town.Commands()->Add(Id,3,{}) && Town.Register(Id,1,Craft::Medicine));
    assert(Town.Reserve(3,true));
    Until(Town,3);
    assert(Town.Inspect(2).Personal.Coins==1 && Town.Inspect(3).Personal.Coins==3);
    assert(Town.Reserve(3,false));
    Until(Town,4);
    assert(Town.Metrics().Gifts==1 && Town.Metrics().Meals==2);
    assert(Town.People().Get(2).Bonds.at(3)==1 && Town.People().Get(3).Bonds.at(2)==1);
    assert(Town.Status(1).Store.Treasury==4 && Town.Status(1).Store.Food==18);
    for (int i=1;i<=20;++i) assert(Town.Commands()->Resolve(i,3,Craft::Medicine));
    Until(Town,5);
    assert(Town.Metrics().Lessons==1);

    auto F=Border();
    assert(F.Pump(1,1)==1 && F.Busy() && !F.Relief(2,1,10));
    Until(F,2,1);
    assert(F.Status(1).Current.Kind==Incident::RaidWarning && F.Status(1).Current.Since==1);
    assert(F.Metrics().Opened==1 && !F.Metrics().Raids);
    auto Relief=F, Trade=F, Defend=F;
    Until(F,3);
    assert(F.Status(1).Current.Kind==Incident::Plunder && F.Metrics().Raids==1);
    assert(F.Status(2).Store.Food==15 && F.Status(1).Store.Treasury==10);
    assert(!Relief.Relief(2,1,26) && Relief.Relief(2,1,10));
    Until(Relief,3);
    assert(Relief.Status(1).Current.Kind==Incident::Clear && Relief.Metrics().Resolved==1);
    assert(!Relief.Metrics().Raids && Relief.Status(2).Store.Food==15);
    assert(Trade.Link(1,2,Policy::Cooperative));
    Until(Trade,3);
    assert(Trade.Metrics().Trades==1 && Trade.Status(2).Store.Treasury==10);
    assert(!Trade.Status(1).Store.Treasury && Trade.Status(1).Store.Food==10);
    assert(Defend.SetNeeds(2,{}));
    Until(Defend,3);
    assert(Defend.Status(1).Current.Kind==Incident::Repelled && Defend.Status(2).Store.Food==25);

    auto A=Border();
    assert(A.SetMarket(1,{80,20,2,100}));
    for (int i=1;i<=50;++i)
        assert(A.Commands()->Add(i,3,{}) && A.Register(i,1,Craft::Guard));
    auto B=A;
    Until(A,120,1);
    Until(B,120,128);
    assert(A.Metrics().Jobs && A.Metrics().Jobs==B.Metrics().Jobs);
    assert(A.Status(1).Store.Food==B.Status(1).Store.Food);
    assert(A.Status(1).Store.Food+A.Status(2).Store.Food+A.Metrics().Meals==105+2*A.Metrics().Jobs);
    auto Coins=A.Status(1).Store.Treasury+A.Status(2).Store.Treasury;
    for (int i=1;i<=50;++i)
    {
        Coins+=A.Inspect(i).Personal.Coins;
        assert(A.Inspect(i).Personal.Coins==B.Inspect(i).Personal.Coins);
        assert(A.People().Get(i).Bonds==B.People().Get(i).Bonds);
        assert(A.People().Get(i).Practice==B.People().Get(i).Practice);
    }
    assert(Coins==170 && A.Metrics().Opened==B.Metrics().Opened);
}
