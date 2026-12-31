#include "../Source/Stillwater/RoadPassport.h"
#include "../Source/Stillwater/Settlement.h"
#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
using namespace Expedition;
static Run Arrive(int End)
{
    Draft D;
    D.Screen=Page::Review;
    Run R;
    assert(D.Build(R,42));
    for(int I:{1,4,5,8,9,End}) assert(R.Explore(I));
    return R;
}
int main()
{
    auto Safe=Arrive(Journey::Give),Raid=Arrive(Journey::Leave);
    assert(Safe.World().Status(1).Store.Food==Raid.World().Status(1).Store.Food);
    assert(!Safe.Explore(15) && Safe.Explore(14) && Raid.Explore(14));
    assert(RoadView(Safe).Lines[4]!=RoadView(Raid).Lines[4]);
    assert(Safe.Return().Reply(Safe.World().People().News,2)==Raid.Return().Reply(Raid.World().People().News,2));
    assert(!Safe.Explore(14) && Safe.Explore(15) && !Safe.Explore(15));
    Run Copy;
    assert(Copy.Load(Safe.Save()) && Copy.Save()==Safe.Save() && Copy.World().People().News.View(1,9).Trust==2);
    assert(Copy.World().People().News.View(2,9).Trust==1);
    for (int N=0;N<300;++N)
    {
        Atlas A;
        A.Generate(N,1+N%3);
        auto Towns=Settlement::Build(A);
        std::set<int> Residents;
        assert(Towns.size()==3);
        for (auto& Town:Towns)
        {
            int Previous=Town.Center-Settlement::Length/2;
            for (auto& L:Town.Lots)
            {
                assert(Residents.insert(L.Resident).second && std::abs(L.Y)-400>200);
                assert(L.X+L.Width/2<Town.Center+Settlement::Length/2);
                if (L.Y<0) { assert(L.X-L.Width/2>Previous); Previous=L.X+L.Width/2; }
            }
        }
    }
    assert(Raid.Explore(15) && !Raid.Explore(16));
    assert(!Safe.Explore(17) && Safe.Explore(16) && !Safe.Explore(16));
    assert(!Safe.Explore(20) && Safe.Explore(18) && Safe.Explore(19));
    for(int I=0;I<3;++I) assert(Safe.Explore(20));
    assert(!Safe.Explore(20) && Safe.World().People().Get(1).VeteranCR==6);
    assert(!Safe.Explore(21) && Safe.Explore(17) && Safe.Explore(21) && !Safe.Explore(21));
    assert(Copy.Load(Safe.Save()));
    const auto& M=Copy.World().People().Get(1);
    assert(!M.ActiveCR() && M.Classes.size()==2 && M.Loadout.Gear=="bow");
    assert(Copy.World().People().Roster(9,false,false).size()==2);
    assert(!Raid.Explore(23) && Raid.Explore(22) && !Raid.Explore(22));
    assert(Raid.Return().Task.Job==Need::Restitution);
    assert(Raid.Explore(23) && !Raid.Explore(23) && !Raid.Explore(24));
    assert(Raid.World().CompletedDay()==4 && Raid.World().Status(1).Store.Food==10 && Raid.World().Status(1).Store.Treasury==6);
    assert(Raid.Explore(16) && Copy.Load(Raid.Save()) && Copy.World().CompletedDay()==4);
    assert(Safe.Explore(22) && Safe.Return().Task.Job==Need::Patrol && Safe.Explore(23));
    assert(Safe.World().Status(2).Threat==0 && Copy.Load(Safe.Save()));
    auto Paid=Arrive(Journey::Buy);
    assert(Paid.Explore(14) && Paid.Explore(22) && Paid.Return().Task.Job==Need::Escort);
    assert(Paid.Explore(24) && !Paid.Explore(23) && Paid.World().CompletedDay()==3);
    StillwaterPeople::District Empty{};
    assert(Commission::Detect(Empty)==Need::Hunger);
    auto Trip=Arrive(Journey::Give);
    assert(Trip.Explore(14) && Trip.Explore(22));
    Host Visit;
    assert(Visit.Restore(Trip.Save()));
    int Lead=Visit.Connect(0),Guest=Visit.Connect(1),V=Trip.Revision();
    assert(!Visit.Assist(Lead,V) && !Visit.Assist(Guest,V-1) && Visit.Assist(Guest,V));
    assert(!Visit.Assist(Guest,V) && !Visit.Travel(Lead,V,25));
    Visit.Disconnect(Guest);
    assert(!Visit.Helping() && !Visit.Assist(Guest,V));
    Guest=Visit.Connect(1);
    assert(Visit.Assist(Guest,V) && Visit.Travel(Lead,V,23) && !Visit.Helping());
    assert(Visit.State().World().Status(1).Store.Food==11 && Copy.Load(Visit.State().Save()));
    assert(Copy.World().Status(2).Store.Food==14);
    RoadPassport Book,Loaded;
    for(int I=1;I<=12;++I)
    {
        assert(Book.Credit(I) && !Book.Credit(I) && Loaded.Load(Book.Save()));
        auto B=Loaded.Visit(16,5);
        assert(B.Level==5 && B.Credits==I && B.Banner==(I>=3) && B.Survival==(I>=10));
    }
    assert(!Loaded.Load("ROAD1 4096") && Loaded.Save()==Book.Save() && !Book.Credit(0));
}
