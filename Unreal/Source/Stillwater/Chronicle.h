#pragma once
#include <array>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

namespace Expedition
{
    struct Chronicle
    {
        static constexpr int Year=120;
        struct Resident
        {
            int Id,House,Parent,Born,End;
        };
        int Today=0,Births=0,Deaths=0,Successions=0;
        std::vector<Resident> Family;
        std::array<int,3> Ruler{};
        std::vector<std::string> History;
        std::array<std::vector<int>,Year> Calendar;
        std::uint32_t Seed=0;
        int Age(int Id) const { return (Today-Family.at(Id-1).Born)/Year; }
        bool Alive(int Id) const { return Family.at(Id-1).End>Today; }
        int Living() const { return int(Family.size())-Deaths; }
        void Add(int House,int Parent,int Born)
        {
            int Id=int(Family.size())+1;
            unsigned Mix=(unsigned(Id)*2654435761u)^Seed;
            int End=Born+(67+int((Mix>>16)%14))*Year;
            Family.push_back({Id,House,Parent,Born,End});
            Calendar[End%Year].push_back(Id);
        }
        void Found(unsigned Value,int Count=60)
        {
            *this=Chronicle{};
            Seed=Value;
            for(int I=0;I<std::max(Count,6);++I)
            {
                int Years=I<3 ? 66 : 1+int((unsigned(I)*37+Seed)%60);
                Add(I%3,0,-Years*Year-int((unsigned(I)*41+Seed)%Year));
                if (I<3) Ruler[I]=I+1;
            }
        }
        void Tick()
        {
            ++Today;
            auto& Batch=Calendar[Today%Year];
            const auto Size=Batch.size();
            bool Vacancy[3]={};
            for(std::size_t I=0;I<Size;++I)
            {
                int Id=Batch[I];
                auto P=Family[Id-1];
                if (P.End<Today) continue;
                if (P.End==Today)
                {
                    ++Deaths;
                    if (Id==Ruler[P.House]) Vacancy[P.House]=true;
                }
                else if (Age(Id)==27 || (Age(Id)==35 && Id%5==0))
                {
                    Add(P.House,Id,Today);
                    ++Births;
                }
            }
            for(int H=0;H<3;++H) if (Vacancy[H])
            {
                int Old=Ruler[H],Heir=0;
                for (const auto& P:Family)
                {
                    if (P.House!=H || !Alive(P.Id) || Age(P.Id)<18) continue;
                    if (!Heir || P.Born<Family[Heir-1].Born) Heir=P.Id;
                    if (P.Parent==Old) { Heir=P.Id; break; }
                }
                Ruler[H]=Heir;
                ++Successions;
                History.push_back("Day "+std::to_string(Today)+"   House "+char('A'+H)+"   #"+std::to_string(Old)+
                    " died. "+(Heir ? "Successor #"+std::to_string(Heir) : "Council regency"));
            }
        }
        std::vector<std::string> Report() const
        {
            using std::to_string;
            std::vector<std::string> Lines{"Chronicle    Year "+to_string(Today/Year+1)+"   Living "+to_string(Living())+
                "   Births "+to_string(Births)+"   Deaths "+to_string(Deaths)};
            for(int H=0;H<3;++H)
            {
                int Id=Ruler[H];
                Lines.push_back(std::string("House ")+char('A'+H)+"   "+(Id ? "Ruler #"+to_string(Id)+
                    "   Age "+to_string(Age(Id)) : "Regency"));
            }
            Lines.push_back(History.empty() ? "All three founding houses still rule." : History.back());
            Lines.push_back("1   Advance 120 days (war continues)      G   Border council");
            return Lines;
        }
    };
}
