#pragma once
#include "People.h"
#include <array>
#include <cstdint>

namespace StillwaterPeople
{
    // One unit is one shift of useful work. No individual pathfinding or combat here.
    struct District
    {
        unsigned Wounded=0, Threat=0, Unmapped=0;
    };
    enum class Activity { Idle, Treat, Patrol, Survey, Train, Rest, Reserved };
    struct Routine
    {
        int Home;
        Craft Goal;
        unsigned Fatigue=0;
        Activity Last=Activity::Idle;
        int LastDay=0;
        bool Reserved=false;
    };
    // Single writer. Submit player orders and district changes between days.
    class BackgroundWorld
    {
        Population Residents;
        std::map<int,District> Districts;
        std::map<int,Routine> Routines;
        std::array<std::vector<int>,24> Shifts;
        std::size_t Shift=0, Offset=0;
        bool Running=false;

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
            if (R.Fatigue>=3)
            {
                R.Fatigue=0;
                R.Last=Activity::Rest;
                return;
            }
            auto& D=Districts.at(R.Home);
            auto Can=[&](Craft Skill){ return R.Goal==Skill || P.Mastery(Skill)>0; };
            Craft Used=R.Goal;
            if (D.Wounded && Can(Craft::Medicine))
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
        const Population& People() const { return Residents; }
        // Borrow only for immediate commands. Never advance the population clock externally.
        Population* Commands() { return Running ? nullptr : &Residents; }
        const District& Status(int Home) const { return Districts.at(Home); }
        const Routine& Inspect(int Id) const { return Routines.at(Id); }
        bool SetNeeds(int Home, District Needs)
        {
            if (Running || Home<=0) return false;
            Districts[Home]=Needs;
            return true;
        }
        bool Register(int Id, int Home, Craft Goal)
        {
            if (Running || !Residents.People.count(Id) || !Districts.count(Home)
                || !Routines.emplace(Id,Routine{Home,Goal}).second) return false;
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
            Shift=0;
            Running=false;
            return Count;
        }
    };
}
