#pragma once
#include "Homecoming.h"

namespace Expedition
{
    struct Frontier
    {
        std::vector<int> Orders;
        std::array<int,9> Owner{},Guard{};
        std::array<int,3> Supply{{4,4,4}};
        int Day=0,Truce=0,Changes=0,Last=-1;
        bool Active() const { return !Orders.empty(); }
        static bool Ready(const Homecoming& Camp)
        {
            return Camp.Task.Status==Commission::State::Done || Camp.Task.Status==Commission::State::Declined;
        }
        void Begin(const Atlas& Map,const StillwaterPeople::BackgroundWorld& W)
        {
            for (int I=0;I<9;++I)
            {
                Owner[I]=Map.Sites[I].Faction;
                Guard[I]=1+Map.Sites[I].Height/2;
            }
            Supply[0]+=int(W.Status(1).Store.Food/5);
            Supply[2]+=int(W.Metrics().Raids);
            Day=W.CompletedDay();
        }
        // Rotate initiative. A banner can take at most one adjacent outpost a day.
        void Advance(const Atlas& Map)
        {
            ++Day;
            Last=-1;
            for (int N=0;N<3;++N)
            {
                const int F=(Day+N)%3;
                int Income=0,Target=-1,Best=-100;
                for (int I=0;I<9;++I)
                {
                    if (Owner[I]==F) { Income+=1+(Map.Sites[I].Stores>=5); continue; }
                    if (I%4==0 || Truce) continue;
                    int Friends=0;
                    for (int J=0;J<9;++J) if (Owner[J]==F && Map.Linked(I,J)) ++Friends;
                    int Score=Friends*3+Map.Sites[I].Stores-Guard[I]*2;
                    if (Friends && Score>Best) { Target=I; Best=Score; }
                }
                Supply[F]=std::min(20,Supply[F]+Income);
                if (Target<0 || Supply[F]<4) continue;
                Supply[F]-=4;
                if (--Guard[Target]==0)
                {
                    Owner[Target]=F;
                    Guard[Target]=3;
                    ++Changes;
                    Last=Target;
                }
            }
            if (Truce) --Truce;
        }
        bool Act(int Key,const Atlas& Map,const Homecoming& Camp,StillwaterPeople::BackgroundWorld& W)
        {
            if (Orders.size()>=2048) return false;
            if (!Active())
            {
                if (Key!=26 || !Ready(Camp)) return false;
                Begin(Map,W);
            }
            else
            {
                if (Key==1)
                {
                    if (Supply[0]<2) return false;
                    int Weak=-1;
                    for (int I=1;I<8;++I)
                        if (Owner[I]==0 && Guard[I]<5 && (Weak<0 || Guard[I]<Guard[Weak])) Weak=I;
                    if (Weak<0) return false;
                    Supply[0]-=2;
                    Guard[Weak]+=2;
                }
                else if (Key==2)
                {
                    if (Truce || Supply[0]<6) return false;
                    Supply[0]-=6;
                    Truce=3;
                }
                else if (Key!=0) return false;
                Advance(Map);
            }
            Orders.push_back(Key);
            return true;
        }
        std::vector<std::string> Describe(const Atlas& Map) const
        {
            using std::to_string;
            return {"Border council   /   Day "+to_string(Day)+"   /   Supplies "+to_string(Supply[0])+"   /   Truce "+to_string(Truce),
                std::string("A  ")+Map.Banner(0)+"     B  "+Map.Banner(1)+"     C  "+Map.Banner(2)+"     Number = guard",
                Last<0 ? "No flags changed at last light." : Map.Sites[Last].Name+" fell to the "+Map.Banner(Owner[Last])+".",
                "1   Wait     2   Reinforce weakest outpost (-2)     3   Buy three days of peace (-6)"};
        }
    };
}
