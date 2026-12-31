#include "../Source/Stillwater/Coop.h"
#include <cassert>
using namespace StillwaterCoop;

int main()
{
    Party P;
    assert(P.Register(1,5) && P.Register(2,12) && P.Register(3,2));
    assert(P.Create(10,1,{2,3},{1,2,3,4}));
    assert(P.Create(20,2,{},{1}));
    auto Host = P.Join(1,10), Friend = P.Join(2,10), Newcomer = P.Join(3,10);
    assert(P.Level(Friend)==5 && P.Level(Newcomer)==5);
    assert(!P.Join(3,20).Ticket && P.Level(Newcomer)==5);
    assert(P.Claim(Friend) && !P.Claim(Host) && !P.HoldsItem(Host));
    assert(!P.Contribute(Host,1,Contribution::Combat));
    assert(P.Contribute(Friend,1,Contribution::Rescue));
    assert(!P.Contribute(Friend,1,Contribution::Combat));
    P.Leave(Friend);
    assert(!P.Contribute(Friend,2,Contribution::Rescue));
    assert(P.Home(2).Credits==0 && P.Complete(10,1));
    assert(!P.Complete(10,1) && P.Home(2).Credits==1 && P.Home(3).Credits==0);
    auto Back = P.Join(2,20);
    assert(P.Level(Back)==12 && !P.HoldsItem(Back));
    auto Visit = P.Join(2,10);
    P.Leave(Friend);
    assert(!P.Level(Back) && P.HoldsItem(Visit) && !P.Home(2).HasBanner());
    assert(!P.Contribute(Visit,1,Contribution::Combat));
    assert(P.Contribute(Visit,2,Contribution::Negotiation) && P.Complete(10,2));
    assert(!P.Home(2).HasBanner());
    assert(P.Contribute(Visit,3,Contribution::Combat) && P.Complete(10,3));
    assert(P.Home(2).HasBanner() && P.Home(2).Level==12);
    assert(P.Complete(10,4) && P.Home(2).Credits==3 && P.Home(1).Credits==0);
    assert(P.BannerAvailable(Visit) && !P.BannerAvailable(Host));
    assert(P.BannerAvailable(P.Join(2,20)) && !P.BannerAvailable(Visit));
    assert(P.Create(30,3,{2},{1}));
    auto Next = P.Join(2,30);
    assert(P.Level(Next)==2 && P.BannerAvailable(Next) && !P.HoldsItem(Next));
}
