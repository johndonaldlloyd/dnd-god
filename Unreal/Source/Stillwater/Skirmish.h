#pragma once
#include <algorithm>
#include <array>
#include <cstdlib>
#include <string>
#include <vector>

namespace Expedition
{
    struct Skirmish
    {
        int Hero=0,Enemy=8,Life=16,Foe=14,Mana=3,Wet=0,Round=0,Damage=0;
        bool Playing=false,Escaped=false;
        std::array<int,9> Ridge{{0,1,2,0,1,2,0,0,1}};
        std::array<bool,9> Cover{{true,false,true,false,true,false,true,false,false}};
        static int Range(int A,int B) { return std::abs(A%3-B%3)+std::abs(A/3-B/3); }
        int Strike(int From,int To,int Power) const
        {
            return std::max(1,Power+(Ridge[From]>Ridge[To]?2:0)-(Cover[To]?2:0));
        }
        void Reply(int Mail,bool Guarded)
        {
            Damage=0;
            if (Range(Hero,Enemy)>2 || (Range(Hero,Enemy)==2 && Foe<=6 && !Cover[Enemy]))
            {
                int Best=-100,Next=Enemy;
                for(int I=0;I<9;++I)
                {
                    if (I==Hero || Range(I,Enemy)!=1) continue;
                    int Score=-4*Range(I,Hero)+Ridge[I]+(Cover[I]?(Foe<=6?7:2):0);
                    if (Score>Best) { Next=I; Best=Score; }
                }
                Enemy=Next;
                return;
            }
            Damage=std::max(1,Strike(Enemy,Hero,5)-Mail-(Guarded?3:0));
            Life=std::max(0,Life-Damage);
            Cover[Hero]=false;
            if (!Life) Playing=false;
        }
        bool Act(int Key,int Blade,int Mail)
        {
            if (!Playing) return false;
            if (Key==13) { Escaped=true; Playing=false; return true; }
            if (Key>=0 && Key<9)
            {
                if (Range(Key,Hero)!=1 || Key==Enemy) return false;
                Hero=Key;
            }
            else if (Key==9)
            {
                if (Range(Hero,Enemy)>2) return false;
                Foe=std::max(0,Foe-Strike(Hero,Enemy,4+Blade));
                Cover[Enemy]=false;
            }
            else if (Key==10 && Mana && !Wet) { --Mana; Wet=3; }
            else if (Key==11 && Mana)
            {
                --Mana;
                Foe=std::max(0,Foe-(Wet?10:3));
                Wet=0;
            }
            else if (Key==12) Mana=std::min(3,Mana+1);
            else return false;
            ++Round;
            if (Wet) --Wet;
            if (!Foe) Playing=false;
            else Reply(Mail,Key==12);
            return true;
        }
        std::string Tile(int I) const
        {
            return std::to_string(I+1)+(Hero==I?"  YOU":Enemy==I?"  FOE":"")+"  h"+std::to_string(Ridge[I])+(Cover[I]?"  cover":"");
        }
        std::vector<std::string> Report() const
        {
            using std::to_string;
            return {"Ridge duel    HP "+to_string(Life)+"    Foe "+to_string(Foe)+"    Mana "+to_string(Mana)+"    Wet "+to_string(Wet),
                "1-9   Move adjacent     Q   Shoot within two tiles     F   Brace and regain mana",
                "G   Rain     T   Lightning (3 dry, 10 wet)     L   Withdraw",
                "High ground +2. Cover absorbs 2 on the first shot. Zero HP ends the campaign.",
                "Incoming risk up to 7 HP. Last hit "+to_string(Damage)+" HP."};
        }
    };
}
