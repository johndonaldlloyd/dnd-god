#pragma once
#include <array>
#include <algorithm>
#include <string>
#include <vector>

namespace Expedition
{
    // Campaign rules. Initial role effects are already applied in the crossing.
    struct HeroBook
    {
        std::array<int,3> Levels{},Ability{};
        int Level=1,XP=0,Feats=0,Spells=0,Mana=0;
        void Begin(int Role,bool Completion)
        {
            Levels[Role]=1;
            XP=Completion ? 300 : 100;
        }
        void Earn(int Value) { XP=std::min(1900,XP+Value); }
        bool Choose(int Key)
        {
            if (Key>=0 && Key<3)
            {
                if (XP<100 || Level>=20) return false;
                XP-=100;
                ++Level;
                ++Levels[Key];
            }
            else if (Key>=3 && Key<6)
            {
                int Used=Ability[0]+Ability[1]+Ability[2];
                if (Used>=Level/2 || Ability[Key-3]>=5) return false;
                ++Ability[Key-3];
            }
            else if (Key>=6 && Key<=8)
            {
                int Bit=1<<(Key-6);
                int Used=(Feats&1)+((Feats>>1)&1)+((Feats>>2)&1);
                if (Used>=Level/4 || (Feats&Bit)) return false;
                Feats|=Bit;
            }
            else if (Key>=12 && Key<=14)
            {
                int Bit=1<<(Key-12);
                if (Levels[2]<Key-11 || (Spells&Bit)) return false;
                Spells|=Bit;
            }
            else return false;
            return true;
        }
        int Attack() const { return Levels[1]/3+Ability[1]/2+int(bool(Feats&1)); }
        int Armor() const { return Levels[0]/3+Ability[0]/2+int(bool(Feats&2)); }
        int Capacity() const { return Levels[2]+Ability[2]+2*int(bool(Feats&4)); }
        std::vector<std::string> Report() const
        {
            using std::to_string;
            return {"Level "+to_string(Level)+"   Unspent XP "+to_string(XP)+"   100 per class level",
                "1 Vanguard "+to_string(Levels[0])+"   2 Scout "+to_string(Levels[1])+"   3 Warden "+to_string(Levels[2]),
                "Every two levels   4 Might "+to_string(Ability[0])+"   5 Agility "+to_string(Ability[1])+"   6 Focus "+to_string(Ability[2]),
                "Every four levels   7 Precision   8 Bulwark   9 Channeling",
                std::string("Feats   ")+(Feats&1?"Precision ":"")+(Feats&2?"Bulwark ":"")+(Feats&4?"Channeling":""),
                "Warden ranks 1/2/3   F Learn mend   L Learn ward   R Learn flare",
                std::string("Spellbook   ")+(Spells&1?"Mend ":"")+(Spells&2?"Ward ":"")+(Spells&4?"Flare ":""),
                "Vault bonuses   Hit "+to_string(Attack())+"   Armor "+to_string(Armor())+"   Mana "+to_string(Capacity())+"    G Back"};
        }
    };
}
