#pragma once
#include "Forge.h"
#include <vector>
namespace Expedition
{
    struct Relic
    {
        int Id,Slot,Rarity,Condition=6;
        bool Enchanted=false,Worn=false,Sold=false;
        int Price() const { return 2+Rarity+2*Enchanted; }
        int Bonus() const { return Worn && Condition ? Rarity+Enchanted : 0; }
        std::string Label() const
        {
            constexpr const char* Grades[]={"Common","Rare","Mythic"};
            constexpr const char* Names[]={"Greaves","Bow","Ring"};
            return "#"+std::to_string(Id)+" "+Grades[Rarity-1]+" "+Names[Slot]+(Enchanted?" +rune":"")+
                "   "+std::to_string(Condition)+"/6"+(Sold?"   At shop":Worn?"   Equipped":"");
        }
    };
    struct Satchel
    {
        std::vector<Relic> Items;
        int Pick=0;
        void Find(int Slot,int Rarity)
        {
            Items.push_back({int(Items.size())+1,Slot,Rarity});
            Pick=int(Items.size())-1;
        }
        int Boost(int Slot) const
        {
            for (auto& I:Items) if (I.Slot==Slot && I.Worn) return I.Bonus();
            return 0;
        }
        void Wear()
        {
            for(auto& I:Items) if (I.Worn && I.Condition) --I.Condition;
        }
        bool Choose(int Key,Forge& Market)
        {
            if (Items.empty()) return false;
            auto& I=Items[Pick];
            if (Key==0 || Key==1) Pick=(Pick+int(Items.size())+(Key?1:-1))%int(Items.size());
            else if (Key==2 && !I.Sold && (I.Condition || I.Worn))
            {
                bool Equip=!I.Worn;
                for(auto& Other:Items) if (Other.Slot==I.Slot) Other.Worn=false;
                I.Worn=Equip;
            }
            else if (Key==3 && !I.Sold && Market.Ore>=2 && !I.Enchanted)
            { Market.Ore-=2; I.Enchanted=true; }
            else if (Key==4 && !I.Sold && Market.Coins && I.Condition<6)
            { --Market.Coins; I.Condition=6; }
            else if (Key==5 && !I.Worn && !I.Sold && Market.Till>=I.Price())
            { Market.Till-=I.Price(); Market.Coins+=I.Price(); I.Sold=true; }
            else if (Key==6 && I.Sold && Market.Coins>=I.Price()+1)
            { Market.Till+=I.Price()+1; Market.Coins-=I.Price()+1; I.Sold=false; }
            else return false;
            return true;
        }
        std::vector<std::string> Report(const Forge& Market) const
        {
            const auto& I=Items.at(Pick);
            return {"Pack    "+I.Label(),Market.Summary(),
                "1 Previous   2 Next   3 Equip/remove   4 Rune (-2 ore)   5 Repair (-1 gold)",
                "6 Sell "+std::to_string(I.Price())+"    7 Buy back "+std::to_string(I.Price()+1)+"    G Back",
                "Greaves add armor, bows add accuracy, rings add mana. Vault deployment costs one use."};
        }
    };
}
