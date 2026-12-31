#pragma once
#include "ExpeditionLog.h"

namespace Expedition
{
    struct RoadView
    {
        std::vector<std::string> Lines,Nodes;
        std::vector<int> Links;
        int Position=-1;
        explicit RoadView(const Run& R)
        {
            if (!R.HasJourney() || R.InCombat()) return;
            using std::to_string;
            const auto& J=R.Road();
            const auto& M=J.Map;
            Position=J.Position;
            for (int I=0;I<Atlas::Count;++I)
            {
                const auto& S=M.Sites[I];
                Links.push_back(S.Roads);
                auto Label=to_string(I+1)+"   "+S.Name;
                if (J.Can(I)) Label+="   -"+to_string(M.Cost(Position,I));
                Nodes.push_back(Label);
            }
            const auto& War=R.RegionWar();
            if (War.Active())
            {
                for (int I=0;I<9;++I)
                    Nodes[I]=std::string(1,char('A'+War.Owner[I]))+to_string(War.Guard[I])+"   "+M.Sites[I].Name;
                if (War.Dungeon.Inside)
                {
                    Position=War.Dungeon.Here;
                    for(int I=0;I<9;++I)
                    {
                        Links[I]=War.Dungeon.Paths[I];
                        Nodes[I]=to_string(I+1)+"   "+War.Dungeon.Name(I)+((War.Dungeon.Clear&(1<<I)) ? "   +" : "");
                    }
                }
                if (War.Duel.Playing)
                {
                    Position=War.Duel.Hero;
                    for(int I=0;I<9;++I)
                    {
                        Nodes[I]=War.Duel.Tile(I);
                        Links[I]=0;
                        for(int K=0;K<9;++K) if (Skirmish::Range(I,K)==1) Links[I]|=1<<K;
                    }
                }
                if (War.Page==Frontier::Panel::Explore)
                {
                    const auto& L=War.Land;
                    Position=L.Here;
                    for(int I=0;I<9;++I)
                    {
                        bool Visible=(L.Seen&(1<<I))!=0;
                        Links[I]=Visible ? L.Trail.Sites[I].Roads&L.Seen : 0;
                        Nodes[I]=to_string(I+1)+" "+(Visible ? L.Trail.Sites[I].Name : "???");
                        if (L.Camps&(1<<I)) Nodes[I]+=" *";
                        if (L.Reach(I) && !L.Danger)
                            Nodes[I]+=" ("+to_string(std::max(1,L.Trail.Cost(L.Here,I)))+")";
                    }
                }
                Lines=War.Describe(M);
                if (!War.Duel.Playing && War.Duel.Life) Lines.push_back(War.Narrator.Line);
                return;
            }
            const auto& Here=M.Sites[Position];
            Lines.push_back(R.Player().Name+"    /    "+Here.Name+"    /    "+to_string(J.Watches)+" watches left");
            Lines.push_back(std::string(M.Banner(Here.Faction))+"   /   "+Atlas::Landscape(Here.Ground)+
                "   /   Elevation "+to_string(Here.Height)+"   /   Stores "+to_string(Here.Stores));
            if (J.Step==Phase::Travel)
            {
                Lines.push_back("Stop your camp raiding 9. Select a linked site by number. Uphill roads can cost two watches.");
                Lines.push_back(J.Receipt ? "You carry the missing convoy ledger. Ask the captain who signed for the grain." :
                    std::string("The ")+M.Banner(1)+" at 5 keep a ledger that could stop the raid.");
                Lines.push_back("A fresh cache of seven or more stores restores one watch on arrival.");
            }
            else if (J.Step==Phase::Parley)
            {
                constexpr const char* Words[]={"The mill took its share. My children got the husks.",
                    "We buried three drivers in the ash. The broker says the wagons never left.",
                    "There are forty mouths behind this gate. The ice road opens in spring."};
                Lines.push_back(J.Heard ? Words[M.Climate] : "The captain grips the reins. 'Give me a reason to turn my riders around.'");
                Lines.push_back(!J.Heard ? "Q   Ask about the convoy" : J.Receipt ?
                    "G   Show the ledger and reclaim ten stores for camp" : "Without a ledger you cannot prove the claim.");
                Lines.push_back("T   Pay 10 for food      F   Fight to stop the raid      L   Let camp raid the pass");
            }
            else
            {
                constexpr const char* Ends[]={"The captain honors the ledger. Ten stores return to camp.",
                    "The caravan trades with your camp. The riders stand down.",
                    "You hold the pass. The raid fails. Camp still needs food.", "Your party falls. Your camp raids the pass.",
                    "You step aside. Your camp raids the pass.", "Too late. Smoke rises from camp."};
                Lines.push_back(Ends[int(J.Step)-int(Phase::Gift)]);
                const auto& W=R.World();
                Lines.push_back("Day "+to_string(W.CompletedDay())+"    /    Camp food "+to_string(W.Status(1).Store.Food)+
                    "    /    Treasury "+to_string(W.Status(1).Store.Treasury)+"    /    Raids "+to_string(W.Metrics().Raids));
                R.Return().Describe(Lines,W);
                if (Frontier::Ready(R.Return())) Lines.push_back("U   Leave camp for the border council (finish recruitment first)");
                else if (R.Return().Spoke) Lines.push_back(R.Return().Task.Label(W));
            }
        }
    };
}
