#include "../Source/Stillwater/BackgroundWorld.h"
#include "../Source/Stillwater/Chronicle.h"
#include "../Source/Stillwater/Regiment.h"
#include <chrono>
#include <iostream>

using namespace StillwaterPeople;
using Clock=std::chrono::steady_clock;

bool population(int count,int days)
{
    BackgroundWorld world;
    constexpr int homes=100;
    if (!world.Enable(static_cast<Layer>(5))) return false;
    for (int i=1;i<=homes;++i)
        if (!world.SetNeeds(i,{5000,5000,5000}) ||
            !world.SetMarket(i,{250,1000,i%3==0 ? 0u : 2u,250})) return false;
    for (int i=1;i<=homes;++i)
        if (!world.Link(i,1+i%homes,i%2 ? Policy::Cooperative : Policy::Expansionist)) return false;
    for (int i=1;i<=count;++i)
        if (!world.Commands()->Add(i,3,{}) ||
            !world.Register(i,1+(i-1)%homes,static_cast<Craft>((i-1)/homes%4))) return false;
    auto start=Clock::now();
    std::size_t work=0;
    for(int d=1;d<=days;++d)
        while(world.CompletedDay()<d)
        {
            auto n=world.Pump(d,128);
            if (!n || n>128) return false;
            work+=n;
        }
    std::cout<<count<<" NPCs "<<days<<" days "<<work<<" updates "
             <<std::chrono::duration<double>(Clock::now()-start).count()<<" s"<<std::endl;
    return work==std::size_t(count+homes)*days;
}

int main()
{
    Expedition::Regiment battles[100];
    int supply=300;
    for(auto& battle:battles)
    {
        battle.Soldiers=battle.Opposition=10000;
        if (!battle.Muster(2,supply,true)) return 1;
    }
    for(auto& battle:battles)
        if (!battle.Order(0) || !battle.Loss || !battle.Inflicted) return 2;
    Expedition::Chronicle census;
    census.Found(42,50000);
    for(int i=0;i<10*Expedition::Chronicle::Year;++i) census.Tick();
    if (census.Today!=1200 || census.Living()!=50000+census.Births-census.Deaths) return 3;
    std::cout<<"100 aggregate battles, 10-year census "<<census.Living()<<std::endl;
    for(int n:{50000,100000,250000,500000})
        if (!population(n,120)) return 4;
}
