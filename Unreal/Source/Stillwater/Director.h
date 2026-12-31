#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace Expedition
{
    // Only the public facts of an accepted order reach the storyteller.
    struct SceneFacts
    {
        bool Dead=false,Lethal=false,Wounded=false,Won=false,Quiet=false;
        bool Rest=false,Raided=false,Escaped=false,BetterGear=false;
        bool Miri=false,Finch=false,Lost=false,Confided=false;
        int Climate=0;
        bool Underground=false;
    };
    enum class Beat { Still,Loss,Warning,Blow,Victory,Peace,Regret,Retreat,ForgeFire,SistersRoad,DriversRoad,Fall,Listen };
    struct Director
    {
        Beat Last=Beat::Still;
        int Tension=0,Turns=0;
        std::array<int,13> Played{};
        std::string Line;

        // Ranked proposals are hints. Reject stale, invented or unsafe beats
        // before rendering. A model cannot supply free text or world commands.
        bool Eligible(Beat B,const SceneFacts& F) const
        {
            if (F.Dead) return B==Beat::Loss;
            if (F.Lethal) return B==Beat::Warning;
            if (F.Won) return B==Beat::Victory;
            if (F.Confided) return B==Beat::Listen;
            switch(B)
            {
                case Beat::Still: return true;
                case Beat::Blow: return F.Wounded;
                case Beat::Peace: return F.Quiet;
                case Beat::Regret: return F.Raided && F.Rest;
                case Beat::Retreat: return F.Escaped;
                case Beat::ForgeFire: return F.BetterGear;
                case Beat::SistersRoad: return F.Miri && F.Rest;
                case Beat::DriversRoad: return F.Finch && F.Rest;
                case Beat::Fall: return F.Lost;
                default: return false;
            }
        }
        Beat Select(const SceneFacts& F,const std::vector<Beat>& Proposals={}) const
        {
            constexpr int Priority[]={1,100,99,88,95,39,35,90,86,44,43,60,95};
            int Best=-1000;
            Beat Pick=Beat::Still;
            for (int I=0;I<int(Played.size());++I)
            {
                auto B=Beat(I);
                if (!Eligible(B,F)) continue;
                int Score=Priority[I];
                if (Played[I] && Turns-Played[I]<3) Score-=36;
                if (Tension>=3 && F.Rest && (B==Beat::Peace || B==Beat::SistersRoad || B==Beat::DriversRoad)) Score+=40;
                if (std::find(Proposals.begin(),Proposals.end(),B)!=Proposals.end()) Score+=15;
                if (Score>Best) { Best=Score; Pick=B; }
            }
            return Pick;
        }
        void Resolve(const SceneFacts& F)
        {
            const Beat Chosen=Select(F);
            constexpr const char* Lines[]={"","A torch burns down beside an empty pack. The expedition is over.",
                "Another miss can kill you. T still leads out.",
                "A red handprint stays on the stone where you caught yourself.",
                "The keeper yields the stair. Bells carry the news above ground.",
                "For once the sentries let the cookfire burn past dark.",
                "A wagon goes by with the old raid marks still cut into its wheels.",
                "The crew counts heads on the stair. The vault can wait.",
                "The smith strikes a maker's mark beside the old scratches.",
                "Miri sets a second cup by the fire and leaves room for her brother.",
                "Finch runs a thumb along the reins before he hangs them up.",
                "A rider arrives carrying a flag folded inside out.",
                "The others step away from the fire to give you both a minute."};
            constexpr const char* Weather[]={"Rain ticks on the orchard leaves.","Ash settles in the grooves of the road.","Frost whitens the ropes."};
            Line=Chosen==Beat::Still ? Weather[std::clamp(F.Climate,0,2)] : Lines[int(Chosen)];
            if (Chosen==Beat::Still && F.Underground)
            {
                constexpr const char* Echoes[]={"A draft stirs the dust along the stair.",
                    "Water drips through the ceiling in uneven pairs.","Somewhere below, a chain comes taut."};
                Line=Echoes[Turns%3];
            }
            Last=Chosen;
            Played[int(Chosen)]=++Turns;
            Tension=std::clamp(Tension+((F.Lost || F.Wounded || F.Lethal) ? 2 : -1),0,6);
        }
    };
}
