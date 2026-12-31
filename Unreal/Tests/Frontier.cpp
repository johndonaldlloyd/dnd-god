#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
using namespace Expedition;
static Run Begin(int Seed=42)
{
    Draft D;
    D.Screen=Page::Review;
    D.Region=Seed%3;
    Run R;
    assert(D.Build(R,Seed) && !R.Explore(26));
    for (int I:{R.Road().Map.Linked(1,4) ? 1 : 3,4,5,8,9,10,14,15,16,19,20,20,20,22,23}) assert(R.Explore(I));
    auto Old=R.Save();
    Run Copy;
    assert(Copy.Load(Old) && Copy.Save()==Old && Copy.Explore(26));
    return Copy;
}
int main()
{
    for (int Seed=0;Seed<90;++Seed)
    {
        auto R=Begin(Seed);
        auto Before=R.RegionWar().Owner;
        assert(R.Explore(2) && !R.Explore(2) && R.Explore(0) && R.Explore(0));
        assert(R.RegionWar().Owner==Before);
        for(int I=0;I<30;++I) assert(R.Explore(0));
        auto& F=R.RegionWar();
        assert(F.Changes>0 && F.Owner[0]==0 && F.Owner[4]==1 && F.Owner[8]==2);
        Run Copy;
        assert(Copy.Load(R.Save()) && RoadView(Copy).Nodes==RoadView(R).Nodes && Copy.World().CompletedDay()==F.Day);
        Host H;
        assert(H.Restore(R.Save()));
        int Lead=H.Connect(0),Guest=H.Connect(1);
        assert(!H.Travel(Guest,R.Revision(),0) && H.Travel(Lead,R.Revision(),0) && !H.Travel(Lead,R.Revision(),0));
    }
    auto C=Begin();
    assert(C.Explore(3) && !C.Explore(3) && C.Explore(4));
    assert(C.RegionWar().Day==4 && C.RegionWar().Party.Miri.Confided);
    assert(C.Explore(2) && C.Explore(0));
    assert(C.RegionWar().Party.Miri.Fulfilled && C.RegionWar().Party.Bond==3);
    Run Again;
    assert(Again.Load(C.Save()) && RoadView(Again).Lines==RoadView(C).Lines);
    Companions Solo;
    assert(!Solo.Talk(3) && !Solo.Talk(4));
    Solo.Finch.Joined=true;
    Solo.Night(false,true,0);
    Solo.Night(false,true,1);
    assert(Solo.Finch.Fulfilled && Solo.Finch.Loyal() && !Solo.Miri.Fulfilled);
    std::set<int> Shapes;
    for(int Seed=0;Seed<300;++Seed)
    {
        Vault V;
        V.Open(Seed,1);
        int Found=1;
        for(int I=0;I<9;++I)
        {
            assert(Found&(1<<I));
            Found|=V.Paths[I];
            for(int J=0;J<9;++J) assert(bool(V.Paths[I]&(1<<J))==bool(V.Paths[J]&(1<<I)));
        }
        Shapes.insert(V.Paths[4]);
    }
    assert(Shapes.size()>3);
    auto Delve=Begin();
    assert(Delve.Explore(5) && !Delve.Explore(8));
    for(int Goal:{1,2})
    {
        assert(Delve.Explore(Goal));
        if(Delve.RegionWar().Dungeon.Pending()) assert(Delve.Explore(10));
    }
    assert(Again.Load(Delve.Save()) && RoadView(Again).Nodes==RoadView(Delve).Nodes);
    assert(Delve.Explore(11) && !Delve.RegionWar().Dungeon.Inside);
    assert(Delve.Explore(5) && Delve.RegionWar().Dungeon.Depth==2);
    Forge Shop;
    assert(!Shop.Act(6) && !Shop.Act(8));
    for (int N=1;N<=6;++N)
    {
        Shop.Stock=N;
        Shop.Coins=8;
        int Gold=Shop.Coins+Shop.Till;
        assert(Shop.Act(9) && Shop.Act(8) && Shop.Coins<=8 && Shop.Coins+Shop.Till==Gold);
    }
    auto Smith=Begin();
    assert(Smith.Explore(9) && Smith.Explore(9) && !Smith.Explore(6));
    assert(Smith.Explore(8) && Smith.Explore(5) && Smith.Explore(1));
    if(Smith.RegionWar().Dungeon.Pending()) assert(Smith.Explore(10));
    assert(Smith.Explore(0) && Smith.Explore(1));
    int Ore=Smith.RegionWar().Gear.Ore;
    assert(Smith.Explore(0) && Smith.Explore(1) && Smith.RegionWar().Gear.Ore==Ore);
    assert(Smith.Explore(11) && Again.Load(Smith.Save()) && Again.RegionWar().Gear.Ore==Ore);
    Forge Bench;
    Bench.Salvage(1,false);
    assert(Bench.Act(6) && Bench.Blade==1 && !Bench.Act(6));
    for(int I=0;I<12;++I) Bench.Salvage(1,true);
    for(int I:{6,6,7,7,7}) assert(Bench.Act(I));
    assert(!Bench.Act(6) && !Bench.Act(7));
    Director DM;
    SceneFacts Scene;
    assert(DM.Select(Scene,{Beat::Victory,Beat::Loss,Beat(700)})==Beat::Still);
    Scene.Miri=Scene.Rest=true;
    DM.Resolve(Scene);
    assert(DM.Last==Beat::SistersRoad);
    Scene.Lethal=true;
    assert(DM.Select(Scene,{Beat::Peace})==Beat::Warning);
    Scene.Dead=true;
    assert(DM.Select(Scene,{Beat::Victory})==Beat::Loss);
    bool Fallen=false,Won=false;
    for (int Seed=0;Seed<500 && !(Fallen && Won);++Seed)
    {
        auto R=Begin(Seed);
        assert(R.Explore(3) && R.Explore(4) && R.Explore(5));
        const auto& D=R.RegionWar().Dungeon;
        std::vector<int> Path;
        for (int At=8;At>0;)
        {
            Path.push_back(At);
            int Parent=0;
            while (Parent<At && !(D.Paths[At]&(1<<Parent))) ++Parent;
            assert(Parent<At);
            At=Parent;
        }
        for(auto I=Path.rbegin();I!=Path.rend() && !D.Dead;++I)
        {
            assert(R.Explore(*I));
            while (D.Pending())
            {
                if (D.Hp<=D.Harm()) assert(R.RegionWar().Narrator.Last==Beat::Warning);
                assert(R.Explore(9));
            }
        }
        assert(Again.Load(R.Save()) && RoadView(R).Lines==RoadView(Again).Lines);
        if (D.Dead)
        {
            Fallen=true;
            assert(R.RegionWar().Narrator.Last==Beat::Loss && !R.Explore(0) && !Again.Explore(5));
        }
        else
        {
            Won=true;
            assert(D.Wins==1 && R.RegionWar().Narrator.Last==Beat::Victory && R.RegionWar().Gear.Reputation==1);
        }
    }
    assert(Fallen && Won);
}
