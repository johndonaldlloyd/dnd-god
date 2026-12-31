#include "../Source/Stillwater/Narration.h"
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
    auto Battle=Court();
    assert(Battle.Explore(1) && !Battle.Explore(8) && !Battle.Explore(9));
    assert(Battle.Explore(10) && Battle.Explore(11));
    assert(Battle.RegionWar().Duel.Foe==4 && Battle.RegionWar().Duel.Enemy!=8);
    assert(Copy.Load(Battle.Save()) && RoadView(Copy).Nodes==RoadView(Battle).Nodes);
    assert(Battle.Explore(12) && Battle.Explore(10) && Battle.Explore(11));
    assert(!Battle.RegionWar().Duel.Foe && !Battle.Explore(1) && Battle.RegionWar().Gear.Ore==2);
    auto Dead=Court();
    assert(Dead.Explore(1));
    for(int I=0;I<24 && Dead.RegionWar().Duel.Playing;++I) assert(Dead.Explore(12));
    assert(!Dead.RegionWar().Duel.Life && Copy.Load(Dead.Save()) && !Copy.Explore(10));
    Skirmish Field;
    assert(Field.Strike(2,0,5)==5 && Field.Strike(2,3,5)==7);
    auto War=Court();
    assert(War.Explore(2));
    const auto& A=War.RegionWar().Army;
    int Goal=A.Target;
    assert(Goal>0 && Goal%4 && War.RegionWar().Owner[Goal]!=0);
    assert(!War.Explore(10));
    while(A.InField) assert(War.Explore((A.Tactic()+1)%3));
    assert(A.Won && War.RegionWar().Owner[Goal]==0 && A.Soldiers<360 && !War.Explore(2));
    assert(Copy.Load(War.Save()) && Copy.RegionWar().Army.Soldiers==A.Soldiers);
    Regiment Cold;
    int Food=2;
    assert(!Cold.Muster(2,Food,false));
    Food=3;
    assert(Cold.Muster(2,Food,true) && Food==0 && Cold.Order(3) && !Cold.InField);
    Food=3;
    assert(Cold.Muster(2,Food,false));
    Cold.Provisions=0;
    assert(Cold.Order(2) && Cold.Morale<55);
    auto City=Court();
    assert(City.Explore(3) && City.Explore(1) && !City.Explore(1));
    assert(City.Explore(4) && !City.Explore(5) && City.Explore(6));
    const auto& Town=City.RegionWar().Estate;
    assert(Town.Harvests==1 && Town.Approval==62 && Town.Treasury>6);
    assert(City.Explore(2) && City.Explore(0) && City.Explore(0));
    assert(City.Explore(10) && !Town.Open);
    for(int I=0;I<16;++I) assert(City.Explore(0));
    assert(Town.Approval<25 && !Town.Partner && Town.Harvests==65);
    assert(Copy.Load(City.Save()) && Copy.RegionWar().Estate.Treasury==Town.Treasury);
    Narration N;
    auto Save=City.Save();
    assert(N.Request(City.RegionWar(),City.Revision()).empty());
    for(const std::string Alias:{"Opus 5.6","Neon 4","Astra 6.3"})
    {
        auto Previous=N.Ticket;
        N.Switch(Alias);
        auto Text=N.Request(City.RegionWar(),City.Revision());
        assert(Text.find(Alias)==0 && Text.find("succession")!=std::string::npos);
        assert(!N.Accept(Previous,City.Revision(),"1") && !N.Accept(N.Ticket,City.Revision()+1,"1"));
        assert(!N.Accept(N.Ticket,City.Revision(),"erase") && N.Accept(N.Ticket,City.Revision(),"1"));
        assert(!N.Line.empty() && !N.Accept(N.Ticket,City.Revision(),"0") && City.Save()==Save);
    }
    N.Switch("test");
    assert(N.Request(Dead.RegionWar(),Dead.Revision()).empty());
}
