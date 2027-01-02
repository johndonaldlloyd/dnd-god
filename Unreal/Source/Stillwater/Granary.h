#pragma once
#include "CrossingHost.h"
#include "Settlement.h"

namespace Expedition
{
    // The campaign owns all supplies. Field displays never grant travel,
    // drain caches or keep inventory separate from the journey.
    struct Granary
    {
        static constexpr int Count=3, Capacity=25, Roadside=260;
        static constexpr int Accept=48, Complete=49, Assist=50;
        int Stock=0;
        bool Scarce=false, Plundered=false;
        std::string Title,Notice;
        int LeadAction=0;

        static int Center(int Index)
        {
            return Settlement::Start+Settlement::Length/2+Index*Settlement::Length;
        }
        static int Nearby(double X,double Y,double Z)
        {
            for (int I=0;I<Count;++I)
            {
                const double Dx=X-Center(I),Dy=Y-Roadside,Dz=Z-95;
                if (Dx*Dx+Dy*Dy+Dz*Dz<=220*220) return I;
            }
            return -1;
        }
        static Granary Read(const Run& R,int Index)
        {
            Granary View;
            if (!R.HasJourney() || Index<0 || Index>=Count) return View;
            const auto& Site=R.Road().Map.Sites[Index*4];
            const auto& Camp=R.Return();
            const auto& W=R.World();
            if (Index==1)
            {
                View.Stock=Site.Stores;
                View.Title=Site.Name+"   /   Market cache   /   "+std::to_string(View.Stock)+" stores";
                if (R.Road().Step==Phase::Travel && !R.Road().Receipt)
                    View.Notice="Visit site 5 on the board to collect the ledger.";
                return View;
            }
            const auto& District=W.Status(Index==0 ? 1 : 2);
            const auto& Store=District.Store;
            View.Stock=int(Store.Food);
            View.Scarce=Store.Food<Store.Reserve;
            View.Plundered=Index==2 && W.Metrics().Raids>0 &&
                !(Camp.Task.Status==Commission::State::Done && Camp.Task.Job==Need::Restitution);
            View.Title=Site.Name+(Index==0 ? "   /   Camp" : "   /   Pass")+
                "   /   Food "+std::to_string(Store.Food)+"   /   Reserve "+std::to_string(Store.Reserve)+
                "   /   Price "+std::to_string(Store.Price());
            if (Index==2)
            {
                if (View.Plundered) View.Notice="The raiders took grain from this store. Restitution is outstanding.";
                else if (District.Threat) View.Notice="The pass still needs a patrol.";
                return View;
            }
            if (!R.Road().Finished() || R.RegionWar().Active()) return View;
            using State=Commission::State;
            if (!Camp.Spoke) View.Notice="Open the board with B and speak to Miri with R.";
            else if (Camp.Task.Status==State::Offered || Camp.Task.Status==State::Accepted)
            {
                const bool Offered=Camp.Task.Status==State::Offered;
                View.LeadAction=Offered ? Accept : Complete;
                View.Notice=Commission::Description(Offered ? Commission::Detect(District) : Camp.Task.Job);
            }
            else View.Notice=Camp.Task.Status==State::Done ? "Contract completed." : "Contract declined.";
            return View;
        }

        // Translate only the advertised field action, using the authoritative
        // pawn location. Reuse the board's permission, save and reward paths.
        static int BoardOrder(const Host& Session,int Ticket,int Revision,int Action,
                              double X,double Y,double Z)
        {
            if (Revision!=Session.State().Revision() || Nearby(X,Y,Z)!=0) return -1;
            const int Offered=Read(Session.State(),0).LeadAction;
            if (Action==Assist && Offered==Complete && Session.IsGuest(Ticket) && Session.CanHelp()) return 45;
            if (!Session.IsLead(Ticket) || !Offered || Action!=Offered) return -1;
            return Action==Accept ? 42 : 43;
        }
    };
}
