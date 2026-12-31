#include "../Source/Stillwater/Narration.h"
#include "../Source/Stillwater/RoadPassport.h"
#include "../Source/Stillwater/Settlement.h"
#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/Atlas.h"
#include "../Source/Stillwater/Figure.h"
#include "../Source/Stillwater/CrossingHost.h"
#include "../Source/Stillwater/ExpeditionLog.h"
#include "../Source/Stillwater/Origin.h"
#include "../Source/Stillwater/Tactics.h"
#include "../Source/Stillwater/Crossing.h"
#include "Trial.h"
#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/FieldView.h"
using namespace Expedition;
int main(int argc,char** argv)
{
    const int Stage=argc>1 ? std::stoi(argv[1]) : 31;
    if (Stage<0 || Stage>31) return 12;
    Trial T;
    if (!T.Seed(5)) return 1;
    View V;
    Chronicle Census;
    if (Stage>=22) Census.Found(42,Count);
    volatile int Sum=0;
    const auto Start=Clock::now();
    for(int Day=1;Day<=Days;++Day)
    {
        if (!T.RunDay(Day)) return 2;
        if (!Stage) continue;
        for (int i=0;i<600;++i)
        {
            V.Tactical=i%120<60;
            V.Update(1.f/60);
            Sum+=int(V.Distance());
        }
        if (Stage==1) continue;
        Crossing C;
        C.Begin(Day);
        if (!C.Act(Move::East) || !C.Act(Move::East) || !C.Act(Move::Brace)
            || !C.Act(Move::Wait) || !C.Act(Move::West) || !C.Act(Move::Strike,0)) return 4;
        Sum+=C.Units[0].Hp;
        if (Stage==2) continue;
        Crossing Gate;
        Gate.Begin(Day);
        Gate.Gate=Gate.Wire=true;
        if (!Gate.Act(Move::Disarm) || !Gate.Act(Move::Shade) || !Gate.Act(Move::Wait)
            || !Gate.Act(Move::East) || !Gate.Act(Move::Unlock)) return 5;
        Sum+=Gate.Lit+Gate.Round;
        if (Stage==3) continue;
        for (int I=0;I<24 && !C.Over();++I)
        {
            auto Aim=Decide(C,Stance::Advance);
            if (!C.Act(Aim.Action,Aim.Target)) return 6;
        }
        Sum+=C.Units[2].Hp;
        if (Stage==4) continue;
        Hero H{"Reed",Kin::Elf,Calling::Scout,Past::Courier,Day%16,Day%8};
        Crossing Fight;
        if (!H.Create(Fight,Day)) return 7;
        Sum+=Fight.Units[0].Speed;
        if (Stage==5) continue;
        Run Saved,Restored;
        if (!Saved.Start(H,Day) || !Saved.Apply({Move::Disarm}) ||
            !Restored.Load(Saved.Save()) || Restored.Save()!=Saved.Save()) return 8;
        Sum+=Restored.Revision();
        if (Stage==6) continue;
        Host Server;
        if (!Server.Open(H,Day)) return 9;
        int Owner=Server.Connect(0),Guest=Server.Connect(1);
        if (!Server.Submit(Owner,0,Move::Disarm) || Server.Submit(Owner,0,Move::Wait)) return 10;
        Server.Disconnect(Guest);
        if (!Server.Connect(1) || Server.Submit(Guest,Server.State().Revision(),Move::Wait)) return 11;
        Sum+=Server.State().Revision();
        if (Stage==7) continue;
        Draft Setup;
        Setup.Forward();
        Setup.Pick(Day%3);
        Setup.Forward();
        Setup.Pick(Day%3);
        while (Setup.Screen!=Page::Review) Setup.Forward();
        Run Created;
        if (!Setup.Build(Created,Day) || !Restored.Load(Created.Save())) return 13;
        Sum+=Restored.Realm();
        if (Stage==8) continue;
        auto Avatar=Figure::From(Restored.Player());
        Sum+=int(Avatar.Parts().size())+Avatar.Code();
        if (Stage==9) continue;
        Atlas Region;
        if (!Region.Generate(Day,Restored.Realm())) return 14;
        Sum+=Region.Sites[4].Roads;
        if (Stage==10) continue;
        for (int Choice:{Created.Road().Map.Linked(1,4) ? 1 : 3,4,5,8,Journey::Ask,Journey::Give})
            if (!Created.Explore(Choice)) return 15;
        if (!Restored.Load(Created.Save())) return 16;
        Sum+=Restored.Revision();
        if (Stage==11) continue;
        if (!Created.Explore(14) || !Created.Explore(15) || !Restored.Load(Created.Save())) return 17;
        Sum+=int(RoadView(Restored).Lines.back().size());
        if (Stage==12) continue;
        for (const auto& Town:Settlement::Build(Restored.Road().Map)) Sum+=int(Town.Lots.size());
        if (Stage==13) continue;
        for (int I:{16,18,20,20,20,17,21}) if (!Created.Explore(I)) return 18;
        if (!Restored.Load(Created.Save())) return 19;
        Sum+=int(Restored.World().People().Roster(9,false,false).size());
        if (Stage==14) continue;
        if (!Created.Explore(22) || !Created.Explore(23) || !Restored.Load(Created.Save())) return 20;
        Sum+=Restored.World().CompletedDay();
        for (int I=1;I<=Homes;++I) Sum+=int(Commission::Detect(T.World.Status(I)));
        if (Stage==15) continue;
        Run Invite;
        if (!Setup.Build(Invite,Day)) return 21;
        for (int I:{Invite.Road().Map.Linked(1,4) ? 1 : 3,4,5,8,Journey::Buy,14,22})
            if (!Invite.Explore(I)) return 22;
        Host Visit;
        if (!Visit.Restore(Invite.Save())) return 23;
        int A=Visit.Connect(0),B=Visit.Connect(1);
        if (!Visit.Assist(B,Invite.Revision()) || !Visit.Travel(A,Invite.Revision(),23)) return 24;
        RoadPassport Book;
        Book.Credit(RoadPassport::Challenge(Invite.Realm(),Invite.Return().Task.Job));
        Sum+=Book.Visit(16,5).Credits;
        if (Stage==16) continue;
        if (!Created.Explore(26)) return 25;
        for (int K=0;K<12;++K) if (!Created.Explore(0)) return 26;
        Sum+=Created.RegionWar().Changes;
        if (Stage==17) continue;
        if (!Created.Explore(3) || !Created.Explore(4) || !Restored.Load(Created.Save())) return 27;
        Sum+=int(Restored.RegionWar().Party.Miri.Card().size());
        if (Stage==18) continue;
        if (!Created.Explore(5) || !Created.Explore(1)) return 28;
        if (Created.RegionWar().Dungeon.Pending() && !Created.Explore(9)) return 29;
        if (!Restored.Load(Created.Save()) || !Created.Explore(11)) return 30;
        Sum+=Restored.RegionWar().Dungeon.Paths[4];
        if (Stage==19) continue;
        if (!Created.Explore(9) || !Created.Explore(8) || !Restored.Load(Created.Save())) return 31;
        Sum+=Restored.RegionWar().Gear.Coins;
        if (Stage==20) continue;
        if (!Created.Explore(5) || !Created.Explore(1)) return 32;
        if (Created.RegionWar().Dungeon.Pending() && !Created.Explore(9)) return 33;
        if (!Restored.Load(Created.Save()) || RoadView(Created).Lines!=RoadView(Restored).Lines) return 34;
        Sum+=int(Restored.RegionWar().Narrator.Line.size());
        if (Stage==21) continue;
        Census.Tick();
        if (!Invite.Explore(23) || !Invite.Explore(26) || !Invite.Explore(10) || !Invite.Explore(0)) return 35;
        Sum+=Census.Living()+Invite.RegionWar().Record.Living();
        if (Stage==22) continue;
        for (int Key:{1,10,11,12,10,11}) if (!Invite.Explore(Key)) return 36;
        Sum+=Invite.RegionWar().Duel.Life;
        if (Stage==23) continue;
        Regiment Army;
        int Rations=3;
        if (!Army.Muster(1+Day%3,Rations,Day%2)) return 37;
        while(Army.InField) if (!Army.Order((Army.Tactic()+1)%3)) return 38;
        Sum+=Army.Soldiers;
        if (Stage==24) continue;
        for(int Key:{3,1,4,6}) if (!Invite.Explore(Key)) return 39;
        Sum+=Invite.RegionWar().Estate.Treasury;
        if (Stage==25) continue;
        Narration Channel;
        Channel.Switch("fixture");
        auto Prompt=Channel.Request(Invite.RegionWar(),Invite.Revision());
        if (Prompt.empty() || !Channel.Accept(Channel.Ticket,Invite.Revision(),"1")) return 40;
        Sum+=int(Channel.Line.size());
        if (Stage==26) continue;
        for(int Key:{10,10,11,0,2,2,2,3,4,6,12,13,14,10})
            if (!Invite.Explore(Key)) return 41;
        Sum+=Invite.RegionWar().Build.Spells;
        if (Stage==27) continue;
        for(int Key:{1,2,10}) if (!Invite.Explore(Key)) return 42;
        Sum+=Invite.RegionWar().Pack.Boost(2);
        if (Stage==28) continue;
        for(int Key:{2,1,9,0,10}) if (!Invite.Explore(Key)) return 43;
        Sum+=Invite.RegionWar().Land.Seen;
        if (Stage==29) continue;
        for(int Key:{3,1,2,1,3,4,10}) if (!Invite.Explore(Key)) return 44;
        Sum+=int(Invite.RegionWar().Diplomacy.Memory.size());
        if (Stage==30) continue;
        if (!Invite.Explore(4)) return 45;
        Channel.Switch("author");
        if (Channel.Request(Invite.RegionWar(),Invite.Revision()).empty() ||
            !Channel.Accept(Channel.Ticket,Invite.Revision(),"2|The keeper is waiting.") ||
            !Invite.Explore(1) || !Restored.Load(Invite.Save())) return 46;
        Sum+=int(Restored.RegionWar().Jobs.Journal.size());
    }
    auto Elapsed=std::chrono::duration<double>(Clock::now()-Start).count();
    std::cout << Stage << ',' << Elapsed << ',' << Sum << ',';
    return T.Print(5) ? 0 : 3;
}
