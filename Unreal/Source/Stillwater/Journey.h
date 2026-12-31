#pragma once
#include "Atlas.h"
#include "BackgroundWorld.h"
#include <vector>

namespace Expedition
{
    enum class Phase { Travel, Parley, Battle, Gift, Deal, Victory, Defeat, Abandoned, Late };
    struct Journey
    {
        Atlas Map;
        int Position=0, Watches=10, Visited=1;
        bool Receipt=false, Heard=false;
        Phase Step=Phase::Travel;
        std::vector<int> Route;
        bool Finished() const { return Step>=Phase::Gift; }
        static constexpr int Ask=9, Give=10, Buy=11, Fight=12, Leave=13;
        bool Can(int Choice) const
        {
            if (Step==Phase::Travel) return Map.Linked(Position,Choice);
            if (Step!=Phase::Parley) return false;
            if (Choice==Ask) return !Heard;
            if (Choice==Give) return Receipt && Heard;
            return Choice==Buy || Choice==Fight || Choice==Leave;
        }
        bool Take(int Choice,StillwaterPeople::BackgroundWorld& W)
        {
            if (!Can(Choice)) return false;
            if (Step==Phase::Travel)
            {
                Watches-=Map.Cost(Position,Choice);
                Position=Choice;
                if (Watches<0 || (!Watches && Position!=Atlas::Pass))
                {
                    Watches=0;
                    Step=Phase::Late;
                }
                else if (Choice==Atlas::Pass) Step=Phase::Parley;
                else if (!(Visited&(1<<Choice)))
                {
                    const auto& S=Map.Sites[Choice];
                    if (S.Faction==1) Receipt=true;
                    if (S.Stores>=7) { --Map.Sites[Choice].Stores; ++Watches; }
                }
                Visited|=1<<Choice;
            }
            else if (Choice==Ask) Heard=true;
            else if (Choice==Give)
            {
                if (!W.Relief(2,1,10)) return false;
                Step=Phase::Gift;
            }
            else if (Choice==Buy)
            {
                if (!W.Link(1,2,StillwaterPeople::Policy::Cooperative)) return false;
                Step=Phase::Deal;
            }
            else Step=Choice==Fight ? Phase::Battle : Phase::Abandoned;
            Route.push_back(Choice);
            return true;
        }
        void Record(StillwaterPeople::BackgroundWorld& W)
        {
            using StillwaterReputation::Deed;
            if (Step==Phase::Gift || Step==Phase::Deal)
                W.Commands()->News.Witness(1,9,Deed::KeepPromise,{1});
            else if (Step==Phase::Victory)
                W.Commands()->News.Witness(1,9,Deed::ShowForce,{1});
            else W.Commands()->News.Witness(1,10,Deed::ShowForce,{1});
            Map.Sites[0].Stores=int(W.Status(1).Store.Food);
            Map.Sites[8].Stores=int(W.Status(2).Store.Food);
        }
    };
}
