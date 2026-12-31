#include "../Source/Stillwater/Narration.h"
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
    auto I=Journal();
    assert(I.Explore(1) && I.Explore(2) && !I.Explore(5));
    for(int K:{10,10,5,11,11,1}) assert(I.Explore(K));
    assert(I.RegionWar().Pack.Items[1].Condition==5 && I.Explore(4));
    assert(I.Explore(2) && I.Explore(5) && !I.Explore(5) && !I.Explore(2));
    assert(Copy.Load(I.Save()) && Copy.Explore(6) && Copy.RegionWar().Gear.Coins==4);
    Satchel S;
    Forge F;
    F.Ore=2;
    S.Find(1,3);
    assert(S.Choose(3,F) && S.Choose(2,F) && S.Boost(1)==4 && !S.Choose(3,F));
    for(int J=0;J<6;++J) S.Wear();
    assert(!S.Boost(1) && S.Choose(4,F) && S.Boost(1)==4);
    auto Wild=Journal();
    assert(Wild.Explore(2) && RoadView(Wild).Nodes[8].find("???")!=std::string::npos);
    assert(!Wild.Explore(8) && Wild.Explore(1) && !Wild.Explore(10));
    assert(Wild.Explore(13) && Wild.Explore(1) && Wild.Explore(9));
    const auto& L=Wild.RegionWar().Land;
    assert(L.Events==1 && Wild.Explore(0) && Wild.Explore(1) && !L.Danger && L.Events==1);
    assert(Copy.Load(Wild.Save()) && RoadView(Copy).Nodes==RoadView(Wild).Nodes);
    for(int Goal:{4,5,8})
    {
        if(!L.Reach(Goal)) { assert(Wild.Explore(0) && Wild.Explore(3)); if(L.Danger) assert(Wild.Explore(9)); }
        assert(Wild.Explore(Goal));
        if(L.Danger) assert(Wild.Explore(9));
    }
    int Day=Wild.RegionWar().Day;
    assert(Wild.Explore(0) && Wild.RegionWar().Day==Day+1 && Wild.Explore(8));
    auto E=Journal();
    assert(E.Explore(3) && !E.Explore(3) && !E.Explore(2));
    for (int K:{1,2,1,3,4}) assert(E.Explore(K));
    auto& D=E.RegionWar().Diplomacy;
    assert(D.People[0].Married && D.Friendly(1,0) && D.People[1].State()=="Rival");
    assert(E.Explore(0) && !E.Explore(2) && E.Explore(0) && E.Explore(5) && !E.Explore(5));
    assert(E.Explore(6) && !E.Explore(6) && !D.Friendly(0,1) && !D.People[0].Married);
    assert(Copy.Load(E.Save()) && Copy.RegionWar().Diplomacy.Memory==D.Memory);
    auto Q=Journal();
    Narration N;
    N.Switch("mock");
    assert(Q.Explore(4));
    assert(N.Request(Q.RegionWar(),Q.Revision()).find("PITCH")!=std::string::npos);
    auto Before=Q.Save();
    assert(!N.Accept(N.Ticket,Q.Revision(),"3|<unsafe>") && N.Accept(N.Ticket,Q.Revision(),"3|Our road needs iron."));
    assert(Q.Save()==Before && Q.Explore(2) && !Q.Explore(3));
    for(int K:{10,10,9}) assert(Q.Explore(K));
    assert(Q.Explore(11) && Q.Explore(2) && Q.Explore(1));
    if(Q.RegionWar().Build.Levels[1]) assert(Q.Explore(11)); else assert(Q.Explore(9));
    assert(Q.Explore(10) && Q.Explore(4) && Q.Explore(3) && !Q.Explore(3) && !Q.Explore(2));
    assert(Copy.Load(Q.Save()) && Copy.RegionWar().Jobs.Completed==4);
    N.Switch("next");
    assert(N.Request(Copy.RegionWar(),Copy.Revision()).find("completed")!=std::string::npos);
    assert(!N.Accept(N.Ticket,Copy.Revision(),"3|New job here."));
    assert(E.Explore(0) && E.Explore(0));
    N.Switch("next"); // A separate campaign starts a fresh presentation session.
    assert(N.Request(E.RegionWar(),E.Revision()).find("betrayed")!=std::string::npos);
    assert(N.Accept(N.Ticket,E.Revision(),"S|I remember the price of your oath."));
}
