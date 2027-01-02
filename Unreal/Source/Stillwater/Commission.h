#pragma once
#include "BackgroundWorld.h"
namespace Expedition
{
    enum class Need { Restitution, Hunger, Escort, Patrol };
    struct Commission
    {
        enum class State { Offered, Accepted, Done, Declined };
        State Status=State::Offered;
        Need Job=Need::Patrol;
        static Need Detect(const StillwaterPeople::District& D)
        {
            using namespace StillwaterPeople;
            if (D.Current.Kind==Incident::Plunder) return Need::Restitution;
            if (D.Store.Food<D.Store.Reserve) return Need::Hunger;
            if (D.Faction.Last==Order::Import) return Need::Escort;
            return Need::Patrol;
        }
        static const char* Description(Need JobType)
        {
            constexpr const char* Names[]={"Return 4 sacks, buy up to 4 replacements at 1 coin each","Bring 5 relief sacks from the pass",
                "Escort the merchants and clear the threat","Patrol the pass and clear the threat"};
            return Names[int(JobType)];
        }
        std::string Label(const StillwaterPeople::BackgroundWorld& W) const
        {
            if (Status==State::Declined) return "Contract declined. No time spent.";
            auto Current=Status==State::Offered ? Detect(W.Status(1)) : Job;
            if (Status==State::Done) return std::string("Completed   /   ")+Description(Current);
            return std::string(Status==State::Offered ? "A   Accept   /   D   Decline     " : "E   Complete (+1 day)   /   D   Decline     ")+Description(Current);
        }
        bool Act(int Choice,StillwaterPeople::BackgroundWorld& W)
        {
            if (Status==State::Done || Status==State::Declined) return false;
            if (Choice==24) { Status=State::Declined; return true; }
            auto Current=Detect(W.Status(1));
            if (Choice==22 && Status==State::Offered)
            {
                Job=Current;
                Status=State::Accepted;
                return true;
            }
            if ((Choice!=23 && Choice!=25) || Status!=State::Accepted || Current!=Job) return false;
            if (Job==Need::Restitution)
            {
                if (!W.Relief(1,2,4)) return false;
                W.Link(1,2,StillwaterPeople::Policy::Cooperative);
            }
            else if (Job==Need::Hunger)
            {
                if (!W.Relief(2,1,5)) return false;
            }
            else
            {
                auto Needs=W.Status(2);
                Needs.Threat=0;
                W.SetNeeds(2,Needs);
            }
            if (Choice==25) W.Relief(2,1,1); // Guest recovers an extra sack before dawn.
            W.Commands()->News.Witness(4,9,StillwaterReputation::Deed::KeepPromise,{1,2});
            Status=State::Done;
            return true;
        }
    };
}
