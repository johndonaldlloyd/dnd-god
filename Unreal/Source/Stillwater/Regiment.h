#pragma once
#include <algorithm>
#include <string>
#include <vector>

namespace Expedition
{
    struct Regiment
    {
        int Soldiers=360,Opposition=400,Morale=75,EnemyWill=75,Provisions=0;
        int Round=0,Target=-1,Loss=0,Inflicted=0;
        bool InField=false,Won=false,Officer=false;
        bool Muster(int Site,int& Supply,bool Veteran)
        {
            if (InField || Won || Soldiers<60 || Supply<3 || Site<0 || Site>=9) return false;
            Target=Site;
            Officer=Veteran;
            Supply-=3;
            Provisions=3;
            InField=true;
            Morale=std::max(40,Morale);
            return true;
        }
        int Tactic() const { return (Round+Target)%3; }
        bool Order(int Key)
        {
            if (!InField || Key<0 || Key>3) return false;
            if (Key==3) { InField=false; return true; }
            const bool Starved=Provisions==0;
            int Advantage=(Key+3-Tactic())%3;
            int Attack=Soldiers/12+Morale/4+(Officer?12:0)+(Advantage==1?35:0);
            int Incoming=Opposition/13+EnemyWill/5+(Advantage==2?25:0);
            Loss=std::min(Soldiers,std::max(1,Incoming-(Key==0?15:0)-(Officer?7:0)));
            Inflicted=std::min(Opposition,Starved?Attack/2:Attack);
            Soldiers-=Loss;
            Opposition-=Inflicted;
            Morale=std::max(0,Morale-Loss/5-(Starved?20:0));
            EnemyWill=std::max(0,EnemyWill-Inflicted/4);
            Provisions=std::max(0,Provisions-1);
            ++Round;
            Won=Soldiers && Morale && (!EnemyWill || !Opposition);
            InField=!Won && Soldiers>0 && Morale>0;
            return true;
        }
        std::vector<std::string> Report() const
        {
            using std::to_string;
            constexpr const char* Names[]={"shield wall","flank","charge"};
            return {"Field command    Soldiers "+to_string(Soldiers)+"    Morale "+to_string(Morale)+"    Rations "+to_string(Provisions),
                "Opposition "+to_string(Opposition)+"    Resolve "+to_string(EnemyWill)+"    Intent "+Names[Tactic()],
                Officer ? "Finch commands the vanguard." : "No veteran officer assigned.",
                "1   Wall beats charge    2   Flank beats wall    3   Charge beats flank    4   Withdraw",
                "Losses "+to_string(Loss)+"    Enemy losses "+to_string(Inflicted)+"    No rations halves attack and costs 20 morale."};
        }
    };
}
