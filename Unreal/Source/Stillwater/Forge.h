#pragma once
#include <algorithm>
#include <string>

namespace Expedition
{
    struct Forge
    {
        int Ore=0,Coins=6,Stock=6,Till=18,Blade=0,Mail=0,Reputation=0;
        int Price() const { return (Stock<3 ? 5 : 3)-(Reputation>=3); }
        int Bid() const { return Stock<2 ? 3 : 2; }
        void Salvage(int Room,bool Keeper)
        {
            Ore+=1+Room%2;
            if (Keeper) { Coins+=4; ++Reputation; }
        }
        bool Act(int Key)
        {
            if (Key==6 || Key==7)
            {
                int& Tier=Key==6 ? Blade : Mail;
                if (Tier>=3 || Ore<2+Tier || Coins<1+Tier) return false;
                Ore-=2+Tier;
                Coins-=1+Tier;
                ++Tier;
            }
            else if (Key==8)
            {
                int Pay=Bid();
                if (!Ore || Till<Pay) return false;
                --Ore; ++Stock; Till-=Pay; Coins+=Pay;
            }
            else if (Key==9)
            {
                int Pay=Price();
                if (!Stock || Coins<Pay) return false;
                ++Ore; --Stock; Till+=Pay; Coins-=Pay;
            }
            else return false;
            return true;
        }
        std::string Summary() const
        {
            using std::to_string;
            return "Ore "+to_string(Ore)+"   Gold "+to_string(Coins)+"   Blade "+to_string(Blade)+
                "   Mail "+to_string(Mail)+"   Merchant stock "+to_string(Stock)+"   Renown "+to_string(Reputation);
        }
    };
}
