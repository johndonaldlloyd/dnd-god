#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/CrossingHost.h"
#include "../Source/Stillwater/RoadView.h"
#include <iostream>
#include "VisitorNarrator.h"
#include "../Source/Stillwater/RoadPassport.h"

int main(int argc,char** argv)
{
    using namespace Expedition;
    Draft D;
    D.Screen=Page::Review;
    Run Start;
    Host Server;
    if (!D.Build(Start,42) || !Server.Restore(Start.Save())) return 1;
    int Lead=Server.Connect(0);
    int Guest=0;
    RoadPassport Book;
    std::string Key;
    VisitorNarrator Bridge;
    const bool Models=argc==2 && std::string(argv[1])=="--bridge";
    while (true)
    {
        const auto& Game=Server.State();
        RoadView V(Game);
        if (Models)
        {
            Bridge.Present(Game,V);
            std::cout<<"O   Narrator   "<<(Bridge.Channel.Model.empty()?"Offline":Bridge.Channel.Model)<<'\n';
        }
        for (int I=0;I<int(V.Nodes.size());++I)
            std::cout<<std::left<<std::setw(24)<<V.Nodes[I]<<(I%3==2 ? "\n" : " ");
        for (const auto& Line:V.Lines) std::cout<<Line<<'\n';
        if (!Game.RegionWar().Duel.Life || Game.RegionWar().Dungeon.Dead) return 0;
        if (Game.RegionWar().Dungeon.Inside && !Game.RegionWar().Dungeon.Pending())
        {
            std::cout<<"Exits ";
            for(int I=0;I<9;++I) if (V.Links[V.Position]&(1<<I)) std::cout<<I+1<<' ';
            std::cout<<'\n';
        }
        if (Game.Road().Finished() && !Game.RegionWar().Active())
        {
            std::cout<<"Y   Simulate guest assistance after accepting a contract. EOF exits.\n";
        }
        if (Game.InCombat())
        {
            auto& C=Game.Board();
            for (int I=0;I<15;++I)
            {
                char Tile=I==7 && C.Gate ? '#' : I==6 && C.Wire ? '!' : '.';
                for(int J=0;J<3;++J)
                {
                    auto& U=C.Units[J];
                    if (U.Hp && U.X+5*U.Y==I) Tile="ABX"[J];
                }
                std::cout<<Tile<<(I%5==4 ? "\n" : " ");
            }
            std::cout<<"Acting "<< "AB"[C.Turn()] <<"   Steps "<<C.Steps<<"   HP ";
            for (auto& U:C.Units) std::cout<<U.Hp<<' ';
            std::cout<<"\nADWS (A left, D right, W up, S down), X hit, G guard, E end, U open, T disarm, K smash, L shade\n";
        }
        if (!(std::cin>>Key)) return 0;
        if (Models && Key=="O") { Bridge.Cycle(); continue; }
        if (Key=="Y" && Game.Road().Finished())
        {
            if (!Guest) Guest=Server.Connect(1);
            std::cout<<(Server.Assist(Guest,Game.Revision()) ? "Aid ready" : "No pending request")<<'\n';
            continue;
        }
        const bool Helping=Server.Helping()!=0;
        const std::string Keys=Game.InCombat() ? "ADWSXGEUTKL" : "123456789QGTFLRHNPZXVMAED_U";
        auto I=Keys.find(Key);
        if (Key.size()!=1 || I==std::string::npos ||
            !(Game.InCombat() ? Server.Submit(Lead,Game.Revision(),Move(I)) : Server.Travel(Lead,Game.Revision(),int(I))))
            std::cout<<"Unavailable. Check the current choices, exits and supplies.\n";
        else if (Helping && Key=="E" && Game.Road().Finished())
        {
            Book.Credit(RoadPassport::Challenge(Game.Realm(),Game.Return().Task.Job));
            std::cout<<"Guest stamps "<<Book.Visit(16,5).Credits<<'\n';
        }
    }
}
