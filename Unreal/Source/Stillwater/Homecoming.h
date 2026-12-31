#pragma once
#include "Journey.h"

namespace Expedition
{
    struct Homecoming
    {
        std::vector<int> Orders;
        bool Spoke=false, Shared=false;
        static constexpr int Listen=14, Shelter=15;
        bool Act(int Choice,StillwaterPeople::BackgroundWorld& W)
        {
            using StillwaterReputation::Deed;
            auto& News=W.Commands()->News;
            if (Choice==Listen && !Spoke) Spoke=true;
            else if (Choice==Shelter && Spoke && !Shared)
            {
                // The driver and the witness both see the offer of sanctuary.
                if (!News.Witness(2,9,Deed::GiveQuarter,{1,2})) return false;
                Shared=true;
            }
            else return false;
            Orders.push_back(Choice);
            return true;
        }
        std::string Reply(const StillwaterReputation::Ledger& News,int Person) const
        {
            auto S=News.View(Person,9);
            if (S.Mercy && S.Trust>=2) return "Miri | You kept your word twice. I would take the road with you.";
            if (S.Mercy) return "Driver | You gave me a bed. I can finally sleep.";
            if (S.Trust) return "Miri | He came home with both hands on the reins. Thank you.";
            if (S.Fear) return "Miri | I saw you fight. Leave the blade outside.";
            if (News.View(Person,10).Fear) return "Miri | Those are my brother's sacks. Who drove his wagon back?";
            return "Driver | Nobody has told me what happened at the pass.";
        }
        void Describe(std::vector<std::string>& Lines,const StillwaterPeople::BackgroundWorld& W) const
        {
            if (!Spoke) { Lines.push_back("R   Speak to Miri at camp     /     B   Walk"); return; }
            Lines.push_back(Reply(W.People().News,Shared ? 2 : 1));
            Lines.push_back(Shared ? Reply(W.People().News,1) : "H   Give the driver sanctuary     /     B   Walk");
        }
    };
}
