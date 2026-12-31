#pragma once
#include "Wilds.h"
#include "Embassy.h"
#include "Vault.h"

namespace Expedition
{
    // Only a player's explicit acceptance enters the replay log.
    struct StoryBoard
    {
        int Active=-1,Start=0,Completed=0,Target=0;
        std::vector<std::string> Journal;
        void Prepare(unsigned Seed)
        {
            Target=1+int((Seed+unsigned(Completed)*5u)%8);
        }
        std::string Goal(int I,const Wilds&) const
        {
            if (I==0) return "Scout trail "+std::to_string(Target+1)+" and return to the first beacon";
            if (I==1) return "Clear a new vault for the keepers";
            return "Deliver three ore to rebuild the road";
        }
        bool Scouted=false;
        void Observe(const Wilds& Land)
        {
            if (Active==0 && Land.Here==Target && !Land.Danger) Scouted=true;
        }
        bool Ready(const Wilds& Land,const Vault& Dungeon,const Forge& Gear) const
        {
            return (Active==0 && Scouted && Land.Here==0) || (Active==1 && Dungeon.Wins>Start) ||
                (Active==2 && Gear.Ore>=3);
        }
        bool Choose(int Key,const Wilds& Land,const Vault& Dungeon,Forge& Gear,HeroBook& Book,int Day)
        {
            if (Key>=0 && Key<3 && Active<0 && !(Completed&(1<<Key)))
            {
                Active=Key;
                Start=Dungeon.Wins;
                Scouted=false;
                Journal.push_back("Day "+std::to_string(Day)+" accepted "+Goal(Key,Land));
                return true;
            }
            if (Active<0 || (Key!=3 && Key!=4)) return false;
            if (Key==3)
            {
                if (!Ready(Land,Dungeon,Gear)) return false;
                if (Active==2) Gear.Ore-=3;
                Gear.Coins+=5;
                Book.Earn(100);
                Completed|=1<<Active;
            }
            Journal.push_back("Day "+std::to_string(Day)+(Key==3?" completed ":" abandoned ")+Goal(Active,Land));
            Active=-1;
            return true;
        }
        std::vector<std::string> Report(const Wilds& Land,const Vault& Dungeon,const Forge& Gear) const
        {
            std::vector<std::string> Lines{"The notice board    100 XP and 5 gold per job    G Back"};
            if (Active>=0)
            {
                Lines.push_back(Goal(Active,Land));
                Lines.push_back(Ready(Land,Dungeon,Gear)?"4   Collect reward   5   Abandon":"In progress   5   Abandon");
            }
            else for (int I=0;I<3;++I)
                Lines.push_back(std::to_string(I+1)+(Completed&(1<<I)?"   Done   ":"   Accept   ")+Goal(I,Land));
            if (!Journal.empty()) Lines.push_back(Journal.back());
            return Lines;
        }
    };
}
