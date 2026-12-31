#pragma once
#include <map>
#include <set>
#include <vector>

namespace StillwaterReputation
{
    enum class Deed { ShowForce, GiveQuarter, KeepPromise, BreakTruce };
    enum class Reaction { Watch, Retreat, OfferTerms, Volunteer, SeekProtection, Hide };
    struct Standing { int Fear=0, Mercy=0, Trust=0; };
    struct Observer { int Resolve=2; bool Civilian=false; bool Disaffected=false; };

    // One ledger per world. Only the simulation records witnessed deeds.
    class Ledger
    {
        struct Event { int Actor; Deed Kind; };
        struct Message { int Recipient, EventId; };
        std::map<int,Event> Events;
        std::map<int,std::set<int>> Known;
        std::multimap<int,Message> Mail;
        int Today=0;
    public:
        bool Witness(int Id, int Actor, Deed Kind, const std::set<int>& Audience)
        {
            if (!Events.emplace(Id, Event{Actor,Kind}).second) return false;
            for (int Person : Audience) Known[Person].insert(Id);
            return true;
        }
        bool Tell(int From, int To, int Id, int Arrival)
        {
            if (Arrival<=Today || !Known.count(From) || !Known.at(From).count(Id)) return false;
            Mail.emplace(Arrival,Message{To,Id});
            return true;
        }
        // Drain only due couriers. Each delivery consumes one scheduler work unit.
        bool Due(int Day) const { return !Mail.empty() && Mail.begin()->first<=Day; }
        std::size_t Deliver(int Day, std::size_t Limit)
        {
            if (Day<Today) return 0;
            Today=Day;
            std::size_t Count=0;
            while (Count<Limit && Due(Day))
            {
                auto It=Mail.begin();
                Known[It->second.Recipient].insert(It->second.EventId);
                Mail.erase(It);
                ++Count;
            }
            return Count;
        }
        void Advance(int Day) { Deliver(Day,Mail.size()); }
        Standing View(int Person, int Actor) const
        {
            Standing S;
            auto It=Known.find(Person);
            if (It==Known.end()) return S;
            for (int Id : It->second)
            {
                const auto& E=Events.at(Id);
                if (E.Actor!=Actor) continue;
                switch (E.Kind)
                {
                    case Deed::ShowForce: S.Fear+=2; break;
                    case Deed::GiveQuarter: ++S.Mercy; ++S.Trust; break;
                    case Deed::KeepPromise: ++S.Trust; break;
                    case Deed::BreakTruce: S.Trust-=3; ++S.Fear; break;
                }
            }
            return S;
        }
        Reaction Respond(int Person, int Actor, Observer Who) const
        {
            const auto S=View(Person,Actor);
            const bool Afraid=S.Fear>=Who.Resolve;
            const bool Safe=S.Mercy>0 && S.Trust>0;
            if (Who.Civilian)
                return Safe ? Reaction::SeekProtection : Afraid ? Reaction::Hide : Reaction::Watch;
            if (Who.Disaffected && Safe && S.Trust>=2) return Reaction::Volunteer;
            if (Afraid) return Safe ? Reaction::OfferTerms : Reaction::Retreat;
            return Reaction::Watch;
        }
    };
}
