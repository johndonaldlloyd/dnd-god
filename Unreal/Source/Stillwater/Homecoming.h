#pragma once
#include "Commission.h"
#include "Journey.h"

namespace Expedition
{
    struct Homecoming
    {
        std::vector<int> Orders;
        bool Spoke=false, Shared=false;
        static constexpr int Listen=14, Shelter=15;
        Commission Task;
        int Drills=0;
        static constexpr int Enlist=16,Promote=17,Shield=18,Bow=19,Train=20,Classes=21;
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
            else if (Choice==Enlist && Shared)
            {
                if (!W.Commands()->Enlist(1,9)) return false;
            }
            else if (Choice==Promote)
            {
                if (!W.People().Get(1).Commander || !W.Commands()->Promote(1,9)) return false;
            }
            else if (Choice==Shield || Choice==Bow)
            {
                const bool Heavy=Choice==Shield;
                const auto& P=W.People().Get(1);
                if (!P.Commander || P.Loadout.Gear==(Heavy ? "shield" : "bow")) return false;
                if (!W.Commands()->Customize(1,9,Heavy ?
                    StillwaterPeople::Kit{"brass","guard","shield","hold"} :
                    StillwaterPeople::Kit{"hood","scout","bow","cover"})) return false;
                W.Commands()->AssignCombat(1,9,true);
            }
            else if (Choice==Train)
            {
                if (!W.People().Get(1).CombatDuty || Drills>=3) return false;
                if (!W.Commands()->Resolve(100+Drills,1,StillwaterPeople::Craft::Guard)) return false;
                ++Drills;
                if (Drills==3)
                {
                    W.Commands()->News.Witness(3,9,Deed::KeepPromise,{2});
                    W.Commands()->Enlist(2,9);
                }
            }
            else if (Choice==Classes)
            {
                if (Drills<3 || !W.People().Get(1).FullRecruit ||
                    !W.Commands()->AdoptClasses(1,9,{{"Warden",2},{"Scout",1}})) return false;
            }
            else if (Choice>=22 && Choice<=25 && Spoke)
            {
                if (!Task.Act(Choice,W)) return false;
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
            const auto& P=W.People().Get(1);
            if (P.Commander)
            {
                auto Rank=P.Classes.empty() ? "CR "+std::to_string(P.VeteranCR) : std::string("Warden 2 / Scout 1");
                Lines.push_back(std::string("Miri   |   ")+(P.FullRecruit ? "Companion" : "Recruit")+"   /   "+Rank+
                    "   /   "+P.Loadout.Gear+"   /   Army "+std::to_string(W.People().Roster(9,false,false).size()));
                Lines.push_back("Z   Shield    X   Bow    V   Drill "+std::to_string(Drills)+"/3    "+
                    (!P.FullRecruit ? "P   Promote" : Drills==3 && P.Classes.empty() ? "M   Adopt classes" : ""));
                return;
            }
            Lines.push_back(Reply(W.People().News,Shared ? 2 : 1));
            Lines.push_back(Shared ? (W.People().News.View(1,9).Trust>=2 ? "N   Invite Miri to join your army" : Reply(W.People().News,1)) : "H   Give the driver sanctuary     /     B   Walk");
        }
    };
}
