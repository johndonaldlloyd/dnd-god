#pragma once
#include "Satchel.h"
#include "HeroBook.h"
#include "Atlas.h"
namespace Expedition
{
    struct Wilds
    {
        Atlas Trail;
        int Here=0,Seen=1,Visited=1,Camps=1,Events=0,Previous=0;
        bool Danger=false;
        std::string Note="The first beacon marks your route home.";
        void Reveal() { Seen|=Trail.Sites[Here].Roads|(1<<Here); }
        void Begin(unsigned Seed,int Climate)
        {
            Trail.Generate(Seed^0x56392u,Climate+1);
            Reveal();
        }
        bool Reach(int I) const
        {
            return I>=0 && I<9 && Here!=I && (Trail.Linked(Here,I) || ((Camps&(1<<Here)) && (Camps&(1<<I))));
        }
        int Travel(int Key,HeroBook& B,Satchel& Pack,Forge& Gear)
        {
            if (Danger)
            {
                if (Key==13)
                {
                    Here=Previous;
                    Danger=false;
                    Note="You slip away. The trail is still blocked.";
                    return 1;
                }
                if (Key==9 && Gear.Coins>=2) { Gear.Coins-=2; Note="The patrol lets the caravan pass."; }
                else if (Key==11 && B.Levels[1]>=1) Note="You lead the caravan through a hidden ravine.";
                else return 0;
                Danger=false;
                ++Events;
                B.Earn(75);
                Gear.Ore+=2;
                Visited|=1<<Here;
                return 1;
            }
            if (!Reach(Key)) return 0;
            int Days=Trail.Linked(Here,Key) ? Trail.Cost(Here,Key) : 1;
            Previous=Here;
            Here=Key;
            Reveal();
            if (Visited&(1<<Here)) { Note="A familiar trail."; return Days; }
            if (Here==4 || Here==8)
            {
                Camps|=1<<Here;
                Note="Beacon lit. Travel directly between lit beacons.";
            }
            else if (Here==1 || Trail.Sites[Here].Faction==2)
            {
                Danger=true;
                Note="A patrol blocks a caravan. Q pay 2 gold   T scout detour   L retreat";
                return Days;
            }
            else
            {
                Pack.Find(Here%3,Trail.Sites[Here].Stores>=7?2:1);
                Note="You recover an heirloom from the ruins.";
            }
            B.Earn(50);
            Visited|=1<<Here;
            return Days;
        }
        std::vector<std::string> Report(const HeroBook& B,const Forge& Gear) const
        {
            return {"Wilds   "+Trail.Sites[Here].Name+"    Gold "+std::to_string(Gear.Coins)+"    Scout "+std::to_string(B.Levels[1]),
                Note, Danger ? "Detour requires Scout 1. Resolve or retreat before leaving." :
                "1-9   Travel by road or beacon    G   Back to journal",
                "A star marks a lit beacon. Numbers in parentheses are days of travel."};
        }
    };
}
