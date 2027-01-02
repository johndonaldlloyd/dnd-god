#include "../Source/Stillwater/Granary.h"
#include <cassert>

using namespace Expedition;

static Run Arrive(int Choice,unsigned Seed=42)
{
    Run R;
    assert(R.Start(Hero{},Seed,1+int(Seed%3),1,true));
    for (int Step:{R.Road().Map.Linked(1,4) ? 1 : 3,4,5,8,Journey::Ask,Choice})
        assert(R.Explore(Step));
    return R;
}

int main()
{
    using G=Granary;
    const int X=G::Center(0),Y=G::Roadside;
    assert(G::Nearby(X,Y-220,95)==0 && G::Nearby(X,Y-221,95)<0);
    assert(G::Nearby(X,Y,320)<0);
    Run Old;
    assert(Old.Start(Hero{},7) && G::Read(Old,0).Title.empty());
    for (unsigned Seed=0;Seed<100;++Seed)
    {
        Run R;
        assert(R.Start(Hero{},Seed,1+int(Seed%3),1,true));
        auto Towns=Settlement::Build(R.Road().Map);
        for (int I=0;I<3;++I)
        {
            assert(G::Center(I)==Towns[I].Center && Towns[I].SiteId==4*I);
            assert(G::Nearby(G::Center(I),Y,95)==I);
        }
        assert(G::Read(R,0).Scarce && G::Read(R,2).Stock==25);
        const auto Save=R.Save();
        const auto Market=G::Read(R,1);
        assert(!Market.Notice.empty() && R.Save()==Save);
        assert(R.Explore(R.Road().Map.Linked(1,4) ? 1 : 3) && R.Explore(4));
        assert(G::Read(R,1).Stock==Market.Stock-(Market.Stock>=7));
        assert(G::Read(R,1).Notice.empty());
    }
    auto Gift=Arrive(Journey::Give),Raid=Arrive(Journey::Leave);
    assert(G::Read(Gift,0).Stock==10 && !G::Read(Gift,0).Scarce);
    assert(G::Read(Raid,2).Stock==G::Read(Gift,2).Stock);
    assert(G::Read(Raid,2).Plundered && !G::Read(Gift,2).Plundered);
    assert(!G::Read(Raid,0).LeadAction);
    assert(Raid.Explore(Homecoming::Listen));
    auto Solo=Raid;
    assert(Solo.Explore(22) && Solo.Explore(23));
    assert(Solo.World().Status(1).Store.Treasury==6 && !G::Read(Solo,2).Plundered);
    Host S;
    assert(S.Restore(Raid.Save()));
    const int Lead=S.Connect(0),Guest=S.Connect(1);
    auto Order=[&](int Ticket,int Action)
    {
        return G::BoardOrder(S,Ticket,S.State().Revision(),Action,X,Y,95);
    };
    int Before=S.State().Revision();
    assert(Order(Guest,G::Accept)<0 && Order(0,G::Accept)<0);
    assert(Order(Lead,G::Complete)<0 && Order(Guest,G::Assist)<0);
    assert(G::BoardOrder(S,Lead,Before,G::Accept,G::Center(1),Y,95)<0);
    assert(G::BoardOrder(S,Lead,Before-1,G::Accept,X,Y,95)<0);
    const int Accept=Order(Lead,G::Accept);
    assert(Accept==42 && S.Travel(Lead,Before,Accept-20));
    assert(Order(Lead,G::Accept)<0 && Order(Guest,G::Complete)<0);
    assert(Order(Lead,G::Assist)<0 && Order(Guest,G::Assist)==45);
    assert(S.Assist(Guest,S.State().Revision()) && Order(Guest,G::Assist)<0);
    S.Disconnect(Guest);
    const int Replacement=S.Connect(1);
    assert(Replacement && Replacement!=Guest && Order(Guest,G::Assist)<0);
    assert(!S.Helping() && Order(Replacement,G::Assist)==45);
    assert(S.Assist(Replacement,S.State().Revision()));
    assert(G::BoardOrder(S,Lead,Before,G::Complete,X,Y,95)<0);
    const int Finish=Order(Lead,G::Complete);
    assert(Finish==43 && S.Travel(Lead,S.State().Revision(),Finish-20));
    assert(Order(Lead,G::Complete)<0 && !G::Read(S.State(),2).Plundered);
    assert(S.State().World().CompletedDay()==4 && S.State().World().Status(1).Store.Treasury==7);
    Run Replay;
    assert(Replay.Load(S.State().Save()));
    for (int I=0;I<3;++I)
    {
        const auto A=G::Read(S.State(),I),B=G::Read(Replay,I);
        assert(A.Title==B.Title && A.Notice==B.Notice && A.Stock==B.Stock);
        assert(A.Plundered==B.Plundered && A.Scarce==B.Scarce);
    }
    assert(Raid.Explore(24) && G::Read(Raid,2).Plundered && !G::Read(Raid,0).LeadAction);
    assert(Gift.Explore(14) && Gift.Explore(22) && Gift.Explore(23));
    assert(G::Read(Gift,2).Notice.empty() && Gift.World().CompletedDay()==4);
    assert(Gift.Explore(26) && !G::Read(Gift,0).LeadAction);
    assert(Replay.Load(Gift.Save()) && G::Read(Replay,0).Title==G::Read(Gift,0).Title);
}
