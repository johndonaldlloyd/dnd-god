#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
#include "../Source/Stillwater/RoadView.h"
using namespace Expedition;
static void Walk(Run& R,int Goal)
{
    const auto& M=R.Road().Map;
    int From[9]={},Cost[9];
    for (int& C:Cost) C=100;
    int Begin=R.Road().Position;
    Cost[Begin]=0;
    for (int K=0;K<9;++K) for (int A=0;A<8;++A) for (int B=0;B<9;++B)
        if (M.Linked(A,B) && Cost[A]+M.Cost(A,B)<Cost[B])
        {
            Cost[B]=Cost[A]+M.Cost(A,B);
            From[B]=A;
        }
    std::vector<int> Path;
    assert(Cost[Goal]<100);
    for (int I=Goal;I!=Begin;I=From[I]) Path.push_back(I);
    while(!Path.empty()) { assert(R.Explore(Path.back())); Path.pop_back(); }
}
int main()
{
    using namespace StillwaterPeople;
    Draft D;
    D.Screen=Page::Review;
    for(int Seed=0;Seed<300;++Seed)
    {
        D.Region=Seed%3;
        Run R;
        assert(D.Build(R,Seed) && R.World().CompletedDay()==2);
        RoadView Start(R);
        assert(Start.Nodes.size()==9 && Start.Lines.size()==5 && Start.Position==0);
        auto Delivery=R;
        for(int I:{Delivery.Road().Map.Linked(1,4) ? 1 : 3,4,5,8,Journey::Ask,Journey::Give})
        {
            assert(Delivery.Explore(I));
            Run Resume;
            assert(Resume.Load(Delivery.Save()) && RoadView(Resume).Lines==RoadView(Delivery).Lines);
        }
        assert(Delivery.Road().Step==Phase::Gift && !Delivery.World().Metrics().Raids);
        Host S;
        assert(S.Restore(R.Save()));
        int Lead=S.Connect(0),Guest=S.Connect(1);
        assert(!S.Travel(Guest,0,1) && !S.Travel(Lead,0,8) && !S.Submit(Lead,0,Move::Brace));
        assert(S.Travel(Lead,0,1) && !S.Travel(Lead,0,1));
        auto Late=R;
        for (int I=0;I<14 && !Late.Road().Finished();++I) assert(Late.Explore(I%2 ? 0 : 1));
        assert(Late.Road().Step==Phase::Late && Late.World().Metrics().Raids==1);
        Walk(R,8);
        assert(R.Road().Step==Phase::Parley && !R.Explore(Journey::Give));
        assert(R.Explore(Journey::Ask) && !R.Explore(Journey::Ask));
        for (int Choice:{Journey::Buy,Journey::Leave,Journey::Fight})
        {
            auto End=R;
            assert(End.Explore(Choice));
            assert(RoadView(End).Nodes.empty()==(Choice==Journey::Fight));
            for(int N=0;N<200 && End.InCombat();++N) assert(End.Apply(Decide(End.Board(),Stance::Advance)));
            assert(End.Road().Finished() && End.World().CompletedDay()==3 && !End.Explore(Choice));
            if (Choice==Journey::Buy) assert(End.World().Metrics().Trades==1);
            if (Choice==Journey::Leave) assert(End.World().Metrics().Raids==1);
            Run Replay;
            assert(Replay.Load(End.Save()) && Replay.Save()==End.Save());
            assert(Replay.Road().Step==End.Road().Step && Replay.World().Status(2).Store.Food==End.World().Status(2).Store.Food);
        }
    }
    Run Gift;
    assert(D.Build(Gift,42));
    Walk(Gift,4);
    assert(Gift.Road().Receipt);
    Walk(Gift,8);
    assert(Gift.Explore(Journey::Ask) && Gift.Explore(Journey::Give));
    assert(Gift.World().Status(1).Store.Food==10 && Gift.World().Status(1).Store.Treasury==10);
    assert(Gift.World().People().News.View(1,9).Trust==1);
    Run Old;
    assert(Old.Start(Hero{},1,2,1) && Old.Save().substr(0,3)=="SW2");
    assert(Old.Save()=="SW2 2 1 \"Ash\" 0 0 0 0 0 1 0\n2748056949");
    assert(Gift.Load(Old.Save()) && !Gift.HasJourney() && Gift.Apply({Move::Brace}));
}
