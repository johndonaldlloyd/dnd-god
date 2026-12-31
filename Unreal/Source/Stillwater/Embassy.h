#pragma once
#include "Forge.h"
#include "Chronicle.h"

namespace Expedition
{
    struct Envoy
    {
        std::string Name;
        int Trust=0;
        bool Courting=false,Married=false,Alliance=false,Spied=false,Betrayed=false;
        std::string State() const
        {
            return Betrayed ? "Estranged" : Married ? "Married" : Courting ? "Courting" :
                Trust<0 ? "Rival" : Trust>=2 ? "Friend" : "Acquaintance";
        }
    };
    struct Embassy
    {
        // Both adult emissaries hold their own political and personal commitments.
        std::array<Envoy,2> People{{{"Senna",1},{"Oren",0}}};
        int Pick=0;
        std::vector<std::string> Memory;
        bool Act(int Key,Forge& Gear,int Day,int& Terms)
        {
            if (Key==0) { Pick=1-Pick; return true; }
            auto& E=People[Pick];
            auto& Other=People[1-Pick];
            std::string Event;
            if (Key==1 && E.Trust<4 && Gear.Coins>=1 && !E.Betrayed)
            {
                --Gear.Coins;
                ++E.Trust;
                Event="shared a meal";
            }
            else if (Key==2 && !E.Courting && !Other.Courting && E.Trust>=2 && !E.Betrayed)
            {
                E.Courting=true;
                Event="accepted courtship";
            }
            else if (Key==3 && E.Courting && !E.Married && E.Trust>=3)
            {
                E.Married=true;
                Event="exchanged vows";
            }
            else if (Key==4 && !E.Alliance && E.Trust>=2 && !E.Betrayed)
            {
                E.Alliance=true;
                Terms=std::max(Terms,3);
                --Other.Trust;
                Event="signed a pact";
            }
            else if (Key==5 && !E.Spied && Gear.Coins>=1)
            {
                --Gear.Coins;
                E.Spied=true;
                E.Trust-=2;
                Event="discovered a spy";
            }
            else if (Key==6 && !E.Betrayed && (E.Courting || E.Alliance))
            {
                E.Betrayed=true;
                E.Trust=-3;
                E.Married=E.Courting=E.Alliance=false;
                Gear.Coins+=3;
                Terms=0;
                Event="was betrayed";
            }
            else return false;
            Memory.push_back("Day "+std::to_string(Day)+"   "+E.Name+" "+Event);
            return true;
        }
        bool Friendly(int A,int B) const
        {
            return A!=B && (A==0 || B==0) && People[std::max(A,B)-1].Alliance;
        }
        std::vector<std::string> Report(const Forge& Gear,const std::array<int,3>& Supply) const
        {
            const auto& E=People[Pick];
            return {E.Name+"   House "+char('B'+Pick)+"   "+E.State()+"   Trust "+std::to_string(E.Trust)+
                (E.Alliance?"   Allied":"")+"   Gold "+std::to_string(Gear.Coins),
                "1 Switch envoy   2 Share meal (-1)   3 Court (trust 2)   4 Marry (trust 3)",
                "5 Ally (trust 2)   6 Spy (-1 gold, -2 trust)   7 Betray (+3 gold)   G Back",
                E.Spied ? "Intelligence   Their current supplies "+std::to_string(Supply[Pick+1]) : "Their supplies are unknown.",
                E.Betrayed ? "There will be no second oath." : E.Courting ? "Come sit by me before the council." :
                    E.Trust<0 ? "We have nothing to discuss." : "The council waits for your answer.",
                Memory.empty() ? "No agreements yet." : Memory.back()};
        }
    };
}
