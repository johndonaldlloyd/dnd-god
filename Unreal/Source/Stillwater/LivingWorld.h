#pragma once
#include <cstdint>

namespace StillwaterPeople
{
    enum class Layer { Base, Needs, Economy, Social, Factions, Events };
    enum class Motive { Safety, Ambition, Service, Prosperity };
    struct Life
    {
        int Partner=0;
        Motive Drive=Motive::Service;
        unsigned Hunger=0, Coins=3;
    };
    struct Market
    {
        std::uint64_t Food=0, Treasury=0;
        unsigned Yield=2, Reserve=10;
        unsigned Price() const { return Food<Reserve ? 2 : 1; }
    };
    enum class Policy { Cooperative, Expansionist };
    enum class Order { Hold, Import, Mobilize, Raid, Blocked };
    struct Council
    {
        int Neighbor=0;
        Policy Stance=Policy::Cooperative;
        Order Last=Order::Hold;
        unsigned ShortDays=0, Muster=0;
    };
    enum class Incident { Clear, Shortage, RaidWarning, Plunder, Repelled };
    struct Report
    {
        Incident Kind=Incident::Clear;
        int Since=0, Neighbor=0;
        std::uint64_t Deficit=0;
    };
    struct Measures
    {
        std::uint64_t Foraged=0, Sheltered=0;
        std::uint64_t Meals=0, Jobs=0;
        std::uint64_t Gifts=0, Lessons=0;
        std::uint64_t Trades=0, Raids=0;
        std::uint64_t Opened=0, Resolved=0;
    };
}
