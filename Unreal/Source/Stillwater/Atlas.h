#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <algorithm>

namespace Expedition
{
    enum class Terrain { Orchard, Ridge, Grove, Salt, Dune, Glass, Tundra, Glacier, Pines };
    struct Site
    {
        std::string Name;
        Terrain Ground{};
        int Height=0, Faction=0, Stores=0, Roads=0;
    };
    struct Atlas
    {
        static constexpr int Count=9, Camp=0, Pass=8;
        std::array<Site,Count> Sites{};
        int Climate=0;
        static const char* Landscape(Terrain Value)
        {
            constexpr const char* Labels[]={"Orchard","Ridge","Grove","Salt flat","Dunes","Black glass","Tundra","Glacier","Pines"};
            return Labels[int(Value)];
        }
        const char* Banner(int Faction) const
        {
            constexpr const char* Groups[]={"Pilgrims","Millers","Toll Guard","Caravans","Free Wells","Ash Riders",
                "Keepers","Frost Kin","Ice Wardens"};
            return Groups[Climate*3+Faction];
        }
        bool Linked(int A,int B) const
        {
            return A>=0 && A<Count && B>=0 && B<Count && (Sites[A].Roads&(1<<B));
        }
        int Cost(int A,int B) const
        {
            if (!Linked(A,B)) return 0;
            return 1+(Sites[B].Height>Sites[A].Height+1);
        }
        bool Generate(std::uint32_t Seed,int Realm)
        {
            if (Realm<1 || Realm>3) return false;
            Climate=Realm-1;
            Seed^=0x9e3779b9u*Realm;
            auto Roll=[&](unsigned Bound)
            {
                Seed=1664525u*Seed+1013904223u;
                return int((Seed>>8)%Bound);
            };
            constexpr const char* Roots[]={"Amber","Thorn","West","Hare","Briar","Wren","Elder","Rush","Clay",
                "Cinder","Burnt","Sun","Copper","Spine","Ash","Dusk","Ember","Red",
                "Winter","White","Pale","Iron","Storm","Cold","Wolf","Hail","Snow"};
            constexpr const char* Ends[]={"watch","ford","fall","gate","stead","market","haven","rest","pass"};
            Sites={};
            auto Road=[this](int I,int J)
            {
                Sites[I].Roads|=1<<J;
                Sites[J].Roads|=1<<I;
            };
            for (int I=0;I<Count;++I)
            {
                auto& S=Sites[I];
                S.Name=std::string(Roots[9*Climate+Roll(9)])+Ends[I];
                const int Parent=I<3 ? I-1 : (I%3 && Roll(2) ? I-1 : I-3);
                S.Height=I ? std::clamp(Sites[Parent].Height+Roll(5)-2,0,5) : 1;
                S.Ground=Terrain(Climate*3+(S.Height>=4 ? 1 : Roll(3)));
                S.Faction=I==Camp ? 0 : I==Pass ? 2 : I==4 ? 1 : Roll(3);
                S.Stores=I==Camp ? 0 : I==Pass ? 25 : 1+Roll(9);
                if (I) Road(I,Parent);
                if (I%3 && I>=3 && Roll(2)) Road(I,Parent==I-1 ? I-3 : I-1);
            }
            Road(0,3);
            Road(4,5);
            Road(5,8);
            Road(7,8);
            return true;
        }
    };
}
