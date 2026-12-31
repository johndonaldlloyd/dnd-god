#include "../Source/Stillwater/BackgroundWorld.h"
#include <iostream>
using namespace StillwaterPeople;

// A portable interaction test. The same warning and outcomes come from the daily scheduler.
int main()
{
    BackgroundWorld W;
    if (!W.Enable(Layer::Events) || !W.SetNeeds(1,{}) || !W.SetNeeds(2,{0,1,0}) ||
        !W.SetMarket(1,{0,10,0,10}) || !W.SetMarket(2,{25,0,0,10}) ||
        !W.Link(1,2,Policy::Expansionist) || !W.Commands()->Add(1,3,{}) ||
        !W.Commands()->Name(1,"Miri") || !W.Register(1,2,Craft::Guard) ||
        !W.Reserve(1,true)) return 1;
    auto Advance=[&](int Day)
    {
        while (W.CompletedDay()<Day) W.Pump(Day,128);
    };
    Advance(2);
    const auto Warning=W.Status(1).Current;
    if (Warning.Kind!=Incident::RaidWarning) return 2;
    std::cout << "THE GRAIN ROAD  /  Dusk, day 2\n"
              << "Beyond the sluice, twelve people tie rags around their wagon wheels.\n"
              << "Miri lowers her spyglass. \"I taught my brother that trick. He is driving the first one.\"\n"
              << "Fen needs " << Warning.Deficit << " sacks. Millbank has " << W.Status(2).Store.Food
              << ". You promised Miri to get food across peacefully. Both councils authorized a deal.\n"
              << "1  Send ten sacks as relief. Millbank gets no payment.\n"
              << "2  Broker a trade. Fen spends its entire treasury.\n"
              << "3  Send Miri to guard the sluice. Fen stays hungry.\n"
              << "4  Leave. The crossing will be unguarded tonight.\n";
    char Choice;
    if (!(std::cin>>Choice)) return 3;
    switch (Choice)
    {
        case '1': if (!W.Relief(2,1,10)) return 4; break;
        case '2': if (!W.Link(1,2,Policy::Cooperative)) return 4; break;
        case '3': if (!W.Reserve(1,false)) return 4; break;
        case '4': break;
        default: return 3;
    }
    Advance(3);
    const auto& Fen=W.Status(1);
    const auto& Mill=W.Status(2);
    // Only witnesses learn what happened. The raiders and the player are different actors.
    auto& News=W.Commands()->News;
    using StillwaterReputation::Deed;
    constexpr int Player=9, Raiders=10;
    if (Fen.Current.Kind==Incident::Plunder) News.Witness(1,Raiders,Deed::ShowForce,{1});
    else if (Fen.Current.Kind==Incident::Clear) News.Witness(1,Player,Deed::KeepPromise,{1});
    std::cout << "Dawn, day 3\n";
    switch (Fen.Current.Kind)
    {
        case Incident::Plunder:
            std::cout << "The storehouse lock hangs open. Miri finds a strip of her brother's coat.\n"; break;
        case Incident::Repelled:
            std::cout << "Miri lights the watch fire. The wagons turn back empty.\n"; break;
        case Incident::Clear:
            std::cout << (W.Metrics().Trades ? "The miller counts out the last coin.\n" :
                "The miller leaves the price column blank.\n"); break;
        default: return 5;
    }
    std::cout << "Fen holds " << Fen.Store.Food << " sacks and " << Fen.Store.Treasury
              << " coins. Millbank holds " << Mill.Store.Food << " sacks and "
              << Mill.Store.Treasury << " coins.\n";
    std::cout << "Miri's trust in you " << News.View(1,Player).Trust
              << " | fear of the raiders " << News.View(1,Raiders).Fear << '\n';
}
