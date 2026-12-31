#include "../Source/Stillwater/BackgroundWorld.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <iostream>
using namespace StillwaterPeople;
using Clock=std::chrono::steady_clock;

constexpr int Days=120, Homes=100, Count=50000, Stages=6;
constexpr std::size_t Budget=128;

struct Trial
{
    BackgroundWorld World;
    std::size_t Total=0;
    double Seconds=0, CpuSeconds=0;
    std::vector<double> Samples;

    bool Seed(int Stage)
    {
        if (!World.Enable(static_cast<Layer>(Stage))) return false;
        for (int i=1;i<=Homes;++i)
        {
            if (!World.SetNeeds(i,{5000,5000,5000}) ||
                !World.SetMarket(i,{250,1000,i%3==0 ? 0u : 2u,250})) return false;
        }
        for (int i=1;i<=Homes;++i)
            if (!World.Link(i,1+i%Homes,i%2 ? Policy::Cooperative : Policy::Expansionist)) return false;
        for (int i=1;i<=Count;++i)
            if (!World.Commands()->Add(i,3,{}) ||
                !World.Register(i,1+(i-1)%Homes,static_cast<Craft>((i-1)/Homes%4))) return false;
        Samples.reserve(Days*((Count+Homes+Budget-1)/Budget));
        return true;
    }
    bool RunDay(int Day)
    {
        const auto Cpu=std::clock();
        const auto Start=Clock::now();
        while (World.CompletedDay()<Day)
        {
            const auto Before=Clock::now();
            auto Done=World.Pump(Day,Budget);
            const auto After=Clock::now();
            if (!Done || Done>Budget) return false;
            Total+=Done;
            Samples.push_back(std::chrono::duration<double,std::micro>(After-Before).count());
        }
        Seconds+=std::chrono::duration<double>(Clock::now()-Start).count();
        CpuSeconds+=double(std::clock()-Cpu)/CLOCKS_PER_SEC;
        return true;
    }
    bool Print(int Stage)
    {
        if (Total!=static_cast<std::size_t>(Count+(Stage>=4 ? Homes : 0))*Days) return false;
        std::sort(Samples.begin(),Samples.end());
        std::cout << Stage << ',' << Total << ',' << CpuSeconds << ',' << Seconds << ','
                  << Samples[Samples.size()*95/100] << ',' << Samples[Samples.size()*99/100]
                  << ',' << Samples.back();
        const auto& M=World.Metrics();
        std::cout << ',' << M.Foraged << ',' << M.Sheltered << ',' << M.Meals << ',' << M.Jobs
                  << ',' << M.Gifts << ',' << M.Lessons << ',' << M.Trades << ',' << M.Raids
                  << ',' << M.Opened << ',' << M.Resolved << std::endl;
        return true;
    }
};

int main(int argc, char** argv)
{
    const int Only=argc==2 ? std::stoi(argv[1]) : -1;
    if (Only<-1 || Only>=Stages || argc>2) return 1;
    std::array<Trial,Stages> Trials;
    for (int i=0;i<Stages;++i)
        if ((Only<0 || Only==i) && !Trials[i].Seed(i)) return 2;
    // Rotate the starting stage every day so host scheduling noise is shared.
    for (int Day=1;Day<=Days;++Day)
        for (int j=0;j<Stages;++j)
        {
            int i=(Day+j)%Stages;
            if ((Only<0 || Only==i) && !Trials[i].RunDay(Day)) return 3;
        }
    std::cout << "stage,work,cpu_s,wall_s,p95_us,p99_us,max_us,foraged,sheltered,meals,jobs,gifts,lessons,trades,raids,opened,closed\n";
    for (int i=0;i<Stages;++i)
        if ((Only<0 || Only==i) && !Trials[i].Print(i)) return 4;
}
