#include "../Source/Stillwater/BackgroundWorld.h"
#include <algorithm>
#include <chrono>
#include <iostream>
using namespace StillwaterPeople;
using Clock=std::chrono::steady_clock;

int main()
{
    constexpr int Days=120, Homes=100;
    constexpr std::size_t Budget=128;
    for (int Count : {1000,10000,50000})
    {
        BackgroundWorld W;
        for (int i=1;i<=Homes;++i) W.SetNeeds(i,{5000,5000,5000});
        for (int i=1;i<=Count;++i)
        {
            if (!W.Commands()->Add(i,3,{}) ||
                !W.Register(i,1+(i-1)%Homes,static_cast<Craft>((i-1)/Homes%4))) return 1;
        }
        std::size_t Total=0;
        std::vector<double> Samples;
        Samples.reserve(Days*((Count+Budget-1)/Budget));
        const auto Start=Clock::now();
        while (W.CompletedDay()<Days)
        {
            const auto Before=Clock::now();
            auto Done=W.Pump(Days,Budget);
            const auto After=Clock::now();
            if (!Done || Done>Budget) return 2;
            Total+=Done;
            Samples.push_back(std::chrono::duration<double,std::micro>(After-Before).count());
        }
        const double Seconds=std::chrono::duration<double>(Clock::now()-Start).count();
        if (Total!=static_cast<std::size_t>(Count)*Days) return 3;
        std::sort(Samples.begin(),Samples.end());
        std::cout << Count << " residents, " << Total << " updates, " << Seconds
                  << " s total, " << Seconds*1000/Days << " ms/day, us per pump p50 "
                  << Samples[Samples.size()/2] << " p95 " << Samples[Samples.size()*95/100]
                  << " p99 " << Samples[Samples.size()*99/100] << " max " << Samples.back() << '\n';
    }
}
