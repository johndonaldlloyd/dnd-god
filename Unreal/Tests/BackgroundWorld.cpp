#include "../Source/Stillwater/BackgroundWorld.h"
#include <cassert>
using namespace StillwaterPeople;

int main()
{
    BackgroundWorld W({{1},18,0,{},false});
    assert(W.SetNeeds(1,{1,1,1}) && W.SetNeeds(2,{4,0,0}));
    auto* P=W.Commands();
    assert(!W.Register(1,1,Craft::Guard));
    for (int i=1;i<=7;++i) assert(P->Add(i,3,{2,true,false}));
    using StillwaterReputation::Deed;
    P->News.Witness(1,9,Deed::GiveQuarter,{5,6});
    P->News.Witness(2,9,Deed::KeepPromise,{5,6});
    assert(P->Promote(5,9,"Fern") && P->Enlist(6,9) && P->AssignCombat(6,9,true));
    assert(!W.Register(1,3,Craft::Medicine));
    for (int i=1;i<=7;++i)
        assert(W.Register(i,1,i==2 ? Craft::Guard : i==3 ? Craft::Scouting : Craft::Medicine));
    assert(!W.Register(1,1,Craft::Guard) && W.Reserve(7,true));
    assert(!W.Pump(1,0) && W.CompletedDay()==0);
    assert(W.Pump(1,1)==1 && W.Busy() && !W.Commands() && W.CompletedDay()==0);
    assert(!W.SetNeeds(1,{}) && !W.Reserve(7,false));
    assert(W.Pump(1,100)==6 && !W.Busy() && !W.Pump(1,10));
    assert(!W.Status(1).Wounded && !W.Status(1).Threat && !W.Status(1).Unmapped);
    assert(W.Status(2).Wounded==4);
    assert((W.Inspect(1).Last==Activity::Treat) != (W.Inspect(4).Last==Activity::Treat));
    assert(W.Inspect(2).Last==Activity::Patrol && W.Inspect(3).Last==Activity::Survey);
    for (int i=5;i<=7;++i) assert(W.Inspect(i).Last==Activity::Reserved);
    assert(W.Reserve(7,false) && W.SetNeeds(1,{1000,0,0}));
    auto Fast=W;
    for (int day=2;day<=120;++day)
    {
        for(int step=0;step<7;++step) assert(W.Pump(120,1)==1);
        assert(Fast.Pump(120,100)==7);
        if (day==4) assert(W.Inspect(1).Last==Activity::Rest);
        assert(W.CompletedDay()==day && W.Status(1).Wounded==Fast.Status(1).Wounded);
        for (int i=1;i<=7;++i)
        {
            assert(W.Inspect(i).Last==Fast.Inspect(i).Last && W.Inspect(i).LastDay==day);
            assert(W.People().Get(i).Practice==Fast.People().Get(i).Practice);
            assert(W.People().Get(i).ActiveCR()==3);
        }
    }
    assert(W.People().Get(7).Mastery(Craft::Medicine)==3);
    assert(W.People().Get(2).Mastery(Craft::Guard)==1);
    assert(W.People().Get(5).Practice.empty() && W.People().Get(6).Practice.empty());
    assert(W.Commands()->Resolve(1,1,Craft::Medicine) && W.People().Get(1).ActiveCR()==4);
    BackgroundWorld Mail;
    auto& News=Mail.Commands()->News;
    assert(News.Witness(1,9,Deed::GiveQuarter,{1}));
    for (int i=2;i<=101;++i) assert(News.Tell(1,i,1,1));
    assert(News.Tell(1,102,1,5));
    assert(Mail.Pump(1,10)==10 && Mail.Busy());
    assert(Mail.Pump(1,90)==90 && !Mail.Busy());
    assert(News.View(101,9).Mercy==1 && !News.View(102,9).Mercy);
    BackgroundWorld Empty;
    assert(!Empty.Pump(3,1) && Empty.CompletedDay()==1);
}
