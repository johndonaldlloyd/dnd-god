#pragma once
#include "Atlas.h"
#include <vector>

namespace Expedition
{
    struct Lot
    {
        int X,Y,Height,Width,Resident;
    };
    struct Settlement
    {
        static constexpr int Start=6750,Length=4300;
        int SiteId,Center;
        std::vector<Lot> Lots;
        static std::vector<Settlement> Build(const Atlas& Map)
        {
            std::vector<Settlement> Result;
            for (int Id:{0,4,8})
            {
                const auto& S=Map.Sites[Id];
                int Center=Start+Length*int(Result.size())+Length/2;
                Settlement Town{Id,Center,{}};
                unsigned Seed=unsigned(Map.Climate+1);
                for (unsigned char C:S.Name) Seed=Seed*33+C;
                auto Draw=[&](unsigned N){ Seed=1664525u*Seed+1013904223u; return int((Seed>>8)%N); };
                // Stable footprints even when supplies change after a raid.
                int Rows=2+Draw(3);
                for (int I=0;I<Rows;++I) for (int Side:{-1,1})
                {
                    int X=Center+(2*I-Rows+1)*460+Draw(121)-60;
                    int Person=100+Id*10+2*I+(Side>0);
                    Town.Lots.push_back({X,Side*(805+Draw(85)),295+S.Height*12+Draw(60),520+Draw(140),Person});
                }
                Result.push_back(Town);
            }
            return Result;
        }
    };
}
