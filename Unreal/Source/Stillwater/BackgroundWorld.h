#pragma once
#include "People.h"
#include "LivingWorld.h"
#include <array>
#include <unordered_map>
#include <algorithm>
#include <cstdint>

namespace StillwaterPeople
{
    // One unit is one shift of useful work. No individual pathfinding or combat here.
    struct District
    {
        unsigned Wounded=0, Threat=0, Unmapped=0;
        Market Store{};
        Council Faction{};
        Report Current{};
        std::map<Craft,int> Unpaired{};
    };
    enum class Activity { Idle, Treat, Patrol, Survey, Train, Rest, Reserved, Forage, Shelter, Harvest };
    struct Routine
    {
        int Home;
        Craft Goal;
        unsigned Fatigue=0;
        Activity Last=Activity::Idle;
        int LastDay=0;
        bool Reserved=false;
        Life Personal{};
    };
    // Single writer. Submit player orders and district changes between days.
    class BackgroundWorld
    {
        Layer Enabled=Layer::Base;
        Measures Stats;
        Population Residents;
        std::map<int,District> Districts;
        // Lookup only. Iteration order comes from Shifts, never from the hash table.
        std::unordered_map<int,Routine> Routines;
        std::array<std::vector<int>,24> Shifts;
        std::vector<int> Homes;
        std::size_t Shift=0, Offset=0, Closing=0;
        bool Running=false;

        // Each district governs one faction and evaluates one neighboring route per day.
        void Govern(int Home)
        {
            auto& D=Districts.at(Home);
            auto& C=D.Faction;
            auto& M=D.Store;
            const auto Previous=C.Last;
            C.Last=Order::Hold;
            if (Previous!=Order::Mobilize && Previous!=Order::Raid && Previous!=Order::Blocked)
                C.Muster=0;
            if (M.Food>=M.Reserve)
            {
                C.ShortDays=0;
                return;
            }
            ++C.ShortDays;
            if (!C.Neighbor) return;
            auto& Target=Districts.at(C.Neighbor);
            auto& Stock=Target.Store;
            if (Stock.Food<=Stock.Reserve) return;
            auto Amount=std::min<std::uint64_t>(32,std::min(M.Reserve-M.Food,Stock.Food-Stock.Reserve));
            if (C.Stance==Policy::Cooperative)
            {
                Amount=std::min(Amount,M.Treasury);
                if (!Amount) return;
                M.Treasury-=Amount;
                Stock.Treasury+=Amount;
                C.Last=Order::Import;
                ++Stats.Trades;
            }
            else
            {
                if (++C.Muster<3) { C.Last=Order::Mobilize; return; }
                if (!Target.Threat) { C.Last=Order::Blocked; return; }
                C.Last=Order::Raid;
                ++Stats.Raids;
            }
            Stock.Food-=Amount;
            M.Food+=Amount;
        }

        // One current signal per district. Repeated conditions retain their original date.
        void Publish(int Home)
        {
            auto& D=Districts.at(Home);
            auto& Notice=D.Current;
            const auto& M=D.Store;
            const auto& C=D.Faction;
            const auto Gap=M.Food<M.Reserve ? M.Reserve-M.Food : 0;
            Incident Next=Incident::Clear;
            if (C.Last==Order::Mobilize) Next=Incident::RaidWarning;
            else if (C.Last==Order::Raid) Next=Incident::Plunder;
            else if (C.Last==Order::Blocked) Next=Incident::Repelled;
            else if (Gap && C.ShortDays>=2) Next=Incident::Shortage;
            if (Next!=Notice.Kind || Notice.Neighbor!=C.Neighbor)
            {
                if (Notice.Kind!=Incident::Clear) ++Stats.Resolved;
                if (Next!=Incident::Clear) ++Stats.Opened;
                Notice={Next,Residents.Day,C.Neighbor,Gap};
            }
            Notice.Deficit=Gap;
        }

        // One local contact per resident. Avoid searching the population for partners.
        void Visit(int Id, Routine& R, Person& P, const Market& M)
        {
            auto& L=R.Personal;
            const int Peer=L.Partner;
            if (!Peer) return;
            const bool Hungry=L.Hunger==3 && M.Food && L.Coins<M.Price();
            const bool Study=(Residents.Day+static_cast<unsigned>(Id))%7==0 && P.Mastery(R.Goal)<3;
            if (!Hungry && !Study) return;
            auto& Other=Routines.at(Peer);
            auto& Tutor=Residents.People.at(Peer);
            if (Other.Reserved || Tutor.FullRecruit || Tutor.CombatDuty) return;
            auto& Friend=Other.Personal;
            if (Hungry && Friend.Coins>=M.Price()+1)
            {
                --Friend.Coins;
                ++L.Coins;
                ++Stats.Gifts;
            }
            else if (Study && Tutor.Mastery(R.Goal)>P.Mastery(R.Goal))
            {
                ++P.Practice[R.Goal];
                ++Stats.Lessons;
            }
            else return;
            ++P.Bonds[Peer];
            ++Tutor.Bonds[Id];
        }

        void Act(int Id)
        {
            auto& R=Routines.at(Id);
            auto& P=Residents.People.at(Id);
            R.LastDay=Residents.Day;
            if (R.Reserved || P.FullRecruit || P.CombatDuty)
            {
                R.Last=Activity::Reserved;
                return;
            }
            auto& D=Districts.at(R.Home);
            auto& L=R.Personal;
            if (Enabled>=Layer::Needs)
            {
                auto& M=D.Store;
                ++L.Hunger;
                if (Enabled>=Layer::Social) Visit(Id,R,P,M);
                if (Enabled>=Layer::Economy && L.Hunger>=3)
                {
                    const unsigned Cost=M.Price();
                    if (M.Food && L.Coins>=Cost)
                    {
                        --M.Food;
                        L.Coins-=Cost;
                        M.Treasury+=Cost;
                        L.Hunger=0;
                        ++Stats.Meals;
                    }
                }
                if (L.Hunger>=3)
                {
                    L.Hunger=0;
                    ++Stats.Foraged;
                    R.Last=Activity::Forage;
                    return;
                }
                if (L.Drive==Motive::Safety && D.Threat && R.Goal!=Craft::Guard
                    && (Residents.Day+static_cast<unsigned>(Id))%4==0)
                {
                    R.Last=Activity::Shelter;
                    R.Fatigue=0;
                    ++Stats.Sheltered;
                    return;
                }
            }
            if (R.Fatigue>=3)
            {
                R.Fatigue=0;
                R.Last=Activity::Rest;
                return;
            }
            auto Can=[&](Craft Skill){ return R.Goal==Skill || P.Mastery(Skill)>0; };
            Craft Used=R.Goal;
            auto& Store=D.Store;
            if (Enabled>=Layer::Economy && Store.Yield && Store.Treasury &&
                (L.Coins<2 || (L.Drive==Motive::Prosperity && Store.Food<Store.Reserve)))
            {
                --Store.Treasury;
                ++L.Coins;
                Store.Food+=Store.Yield;
                ++Stats.Jobs;
                ++R.Fatigue;
                R.Last=Activity::Harvest;
                return;
            }
            if (Enabled>=Layer::Needs && L.Drive==Motive::Ambition && !P.Mastery(R.Goal))
                R.Last=Activity::Train;
            else if (D.Wounded && Can(Craft::Medicine))
            {
                --D.Wounded;
                Used=Craft::Medicine;
                R.Last=Activity::Treat;
            }
            else if (D.Threat && Can(Craft::Guard))
            {
                --D.Threat;
                Used=Craft::Guard;
                R.Last=Activity::Patrol;
            }
            else if (D.Unmapped && Can(Craft::Scouting))
            {
                --D.Unmapped;
                Used=Craft::Scouting;
                R.Last=Activity::Survey;
            }
            else if (P.Mastery(R.Goal)<1) R.Last=Activity::Train;
            else
            {
                R.Last=Activity::Idle;
                R.Fatigue=0;
                return;
            }
            ++R.Fatigue;
            // Ordinary shifts never claim authored event IDs or grant veteran CR.
            auto& Points=P.Practice[Used];
            if (Points<30) ++Points;
        }
    public:
        explicit BackgroundWorld(const CareerRules& Rules={}) : Residents(Rules) {}
        bool Enable(Layer Value)
        {
            if (Running || Residents.Day || !Routines.empty() || Value<Layer::Base || Value>Layer::Events)
                return false;
            Enabled=Value;
            return true;
        }
        const Measures& Metrics() const { return Stats; }
        const Population& People() const { return Residents; }
        // Borrow only for immediate commands. Never advance the population clock externally.
        Population* Commands() { return Running ? nullptr : &Residents; }
        const District& Status(int Home) const { return Districts.at(Home); }
        const Routine& Inspect(int Id) const { return Routines.at(Id); }
        bool SetNeeds(int Home, District Needs)
        {
            if (Running || Home<=0) return false;
            if (!Districts.count(Home)) Homes.push_back(Home);
            auto& D=Districts[Home];
            D.Wounded=Needs.Wounded;
            D.Threat=Needs.Threat;
            D.Unmapped=Needs.Unmapped;
            return true;
        }
        bool SetMarket(int Home, Market Value)
        {
            if (Running || !Districts.count(Home) || !Value.Reserve) return false;
            Districts.at(Home).Store=Value;
            return true;
        }
        bool Link(int Home, int Neighbor, Policy Stance)
        {
            if (Running || Home==Neighbor || !Districts.count(Home) || !Districts.count(Neighbor))
                return false;
            Districts.at(Home).Faction=Council{Neighbor,Stance};
            return true;
        }
        // An authorized relief mission debits its source. Consequences publish next day.
        bool Relief(int From, int To, std::uint64_t Units)
        {
            if (Running || From==To || !Units || !Districts.count(From) || !Districts.count(To))
                return false;
            auto& Source=Districts.at(From).Store;
            auto& Destination=Districts.at(To).Store;
            if (Source.Food<Units || Destination.Food>UINT64_MAX-Units) return false;
            Source.Food-=Units;
            Destination.Food+=Units;
            return true;
        }
        bool Register(int Id, int Home, Craft Goal)
        {
            if (Running || !Residents.People.count(Id) || !Districts.count(Home)
                || !Routines.emplace(Id,Routine{Home,Goal}).second) return false;
            auto& L=Routines.at(Id).Personal;
            L.Drive=static_cast<Motive>((static_cast<std::uint32_t>(Id)*2654435761u)>>30);
            L.Hunger=Id%3;
            if (Enabled>=Layer::Social)
            {
                auto& Waiting=Districts.at(Home).Unpaired[Goal];
                if (!Waiting) Waiting=Id;
                else
                {
                    L.Partner=Waiting;
                    Routines.at(Waiting).Personal.Partner=Id;
                    Waiting=0;
                }
            }
            // Stable phase even for sequential IDs. Rotate first pick within each shift.
            Shifts[static_cast<std::uint32_t>(Id)*2654435761u % Shifts.size()].push_back(Id);
            return true;
        }
        bool Reserve(int Id, bool Value)
        {
            if (Running || !Routines.count(Id)) return false;
            Routines.at(Id).Reserved=Value;
            return true;
        }
        bool Busy() const { return Running; }
        int CompletedDay() const { return Residents.Day-(Running ? 1 : 0); }
        // Advance at most one campaign day per call, even during long rests.
        // Publish changes only when Busy() becomes false.
        std::size_t Pump(int TargetDay, std::size_t Budget)
        {
            if (!Budget || TargetDay<=CompletedDay()) return 0;
            if (!Running)
            {
                ++Residents.Day;
                Running=true;
            }
            auto& News=Residents.News;
            std::size_t Count=News.Deliver(Residents.Day,Budget);
            if (News.Due(Residents.Day)) return Count;
            while (Shift<Shifts.size())
            {
                const auto& Batch=Shifts[(Shift+Residents.Day)%Shifts.size()];
                while (Offset<Batch.size())
                {
                    if (Count==Budget) return Count;
                    Act(Batch[(Offset+Residents.Day)%Batch.size()]);
                    ++Offset;
                    ++Count;
                }
                Offset=0;
                ++Shift;
            }
            if (Enabled>=Layer::Factions)
            {
                while (Closing<Homes.size())
                {
                    if (Count==Budget) return Count;
                    const int Home=Homes[(Closing+Residents.Day)%Homes.size()];
                    Govern(Home);
                    if (Enabled>=Layer::Events) Publish(Home);
                    ++Closing;
                    ++Count;
                }
                Closing=0;
            }
            Shift=0;
            Running=false;
            return Count;
        }
    };
}
