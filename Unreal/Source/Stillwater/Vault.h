#pragma once
#include "Companions.h"

namespace Expedition
{
    struct Vault
    {
        enum class Kind { Entry, Snares, Sentries, Crypt, Spring, Keeper };
        std::array<Kind,9> Room{};
        std::array<int,9> Paths{};
        int Blade=0,Mail=0;
        int Depth=0,Here=0,Clear=1,Hp=0,Roll=0,Escapes=0,Wins=0;
        bool Inside=false,Dead=false;
        std::uint32_t Random=0;
        int Draw(int Bound)
        {
            Random=Random*1664525u+1013904223u;
            return int((Random>>8)%unsigned(Bound));
        }
        void Open(std::uint32_t Seed,int Risk)
        {
            Inside=true;
            Here=Roll=0;
            Clear=1;
            Hp=16-2*Risk;
            Random=Seed+unsigned(++Depth)*2654435761u;
            Paths={};
            auto Connect=[this](int A,int B){ Paths[A]|=1<<B; Paths[B]|=1<<A; };
            for(int I=1;I<9;++I)
            {
                Room[I]=I==8 ? Kind::Keeper : Kind(1+Draw(4));
                if (I<3) Connect(I,I-1);
                else if (!(I%3)) Connect(I,I-3);
                else
                {
                    int First=Draw(2) ? 1 : 3;
                    Connect(I,I-First);
                    if (Draw(2)) Connect(I,I-(4-First));
                }
            }
            Connect(5,8);
            Connect(7,8);
        }
        const char* Name(int I) const
        {
            constexpr const char* Labels[]={"Stair","Wire field","Sentries","Crypt","Spring","Keeper"};
            return Labels[int(Room[I])];
        }
        bool Pending() const { return Inside && !(Clear&(1<<Here)); }
        int Harm() const { return std::max(1,(Here==8 ? 9 : 2+int(Room[Here]))-Mail); }
        int Target(const Companions& P) const
        {
            return (Here==8 ? 14 : 10)-Blade-(P.Finch.Loyal() ? 2 : 0)-(P.Bond>=3);
        }
        bool Act(int Key,const Companions& P,int& Supplies)
        {
            if (!Inside || Dead) return false;
            if (Key==11) { Inside=false; ++Escapes; return true; }
            if (!Pending())
            {
                if (Key<0 || Key>8 || !(Paths[Here]&(1<<Key))) return false;
                Here=Key;
                if (Pending() && Room[Here]==Kind::Spring)
                {
                    Hp=std::min(16,Hp+3);
                    Clear|=1<<Here;
                }
                return true;
            }
            if (Key==9)
            {
                Roll=1+Draw(20);
                if (Roll<Target(P))
                {
                    Hp=std::max(0,Hp-Harm());
                    if (!Hp) { Dead=true; Inside=false; }
                    return true;
                }
            }
            else if (Key==10)
            {
                int Price=P.Miri.Loyal() ? 1 : 2;
                if (Supplies<Price) return false;
                Supplies-=Price;
                Roll=0;
            }
            else return false;
            Clear|=1<<Here;
            if (Here==8) { ++Wins; Inside=false; }
            return true;
        }
        std::vector<std::string> Display(const Companions& P,int Supplies) const
        {
            using std::to_string;
            std::vector<std::string> Lines{"The sunken vault   /   "+to_string(Depth)+"    "+Name(Here)+"    HP "+to_string(Hp)+
                "   Supplies "+to_string(Supplies)+"   Last d20 "+to_string(Roll)};
            if (Pending())
            {
                Lines.push_back("Q   Face danger   /   d20 needs "+to_string(Target(P))+"+   /   Miss costs "+to_string(Harm())+
                    (Hp<=Harm() ? " HP. LETHAL." : " HP."));
                Lines.push_back("G   Bypass safely for "+to_string(P.Miri.Loyal()?1:2)+" supplies");
            }
            else Lines.push_back("Choose an adjacent number. Reach the keeper at 9. Springs restore 3 HP once.");
            Lines.push_back("T   Retreat     /     Each move or attempt advances the war one day.");
            return Lines;
        }
    };
}
