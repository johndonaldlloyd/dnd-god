#pragma once
#include "Frontier.h"
#include <sstream>

namespace Expedition
{
    // UI session state. Keep provider selection, latency and output outside gameplay replay.
    struct Narration
    {
        std::string Model,Line;
        int Revision=-1;
        unsigned Ticket=0;
        int Available=0;
        std::string Speaker;
        static bool ValidSpeech(const std::string& S)
        {
            return S.size()>=5 && S.size()<=58 &&
                S.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz ,.!?'-")==std::string::npos &&
                S.find_first_of("abcdefghijklmnopqrstuvwxyz")!=std::string::npos;
        }
        std::vector<std::string> Allowed;
        void Switch(const std::string& Alias)
        {
            ++Ticket;
            Model=Alias;
            Revision=-1;
            Line.clear();
            Allowed.clear();
        }
        std::string Request(const Frontier& F,int Version)
        {
            if (Revision==Version) return {};
            ++Ticket;
            Revision=Version;
            Line.clear();
            Allowed.clear();
            Available=0;
            Speaker.clear();
            if (Model.empty() || !F.Active() || F.Dungeon.Dead || F.Duel.Playing || !F.Duel.Life ||
                F.Narrator.Last==Beat::Warning || F.Narrator.Last==Beat::Loss) return {};
            Allowed.push_back(F.Narrator.Line);
            if (F.Dungeon.Inside)
                Allowed.push_back("A thin trail of grit falls from the vault ceiling.");
            else if (F.Army.InField)
                Allowed.push_back("The standard-bearer watches for the next signal.");
            else if (F.Estate.Open)
                Allowed.push_back(F.Estate.Approval<25 ? "A tax ledger lies open beside a stack of petitions." :
                    "The clerk pauses with a quill poised above the ledger.");
            else if (F.Duel.Foe==0)
                Allowed.push_back("From the ridge, the road below is clear.");
            else if (F.Truce)
                Allowed.push_back("For now, no one has to carry a white flag across the field.");
            else
                Allowed.push_back("The map curls at the edges where too many hands have touched it.");
            if (F.Party.Miri.Confided && !F.Dungeon.Inside && !F.Army.InField)
                Allowed.push_back(F.Party.Miri.Trust<0 ? "Miri turns her cup slowly, avoiding the map." :
                    "Miri traces the route her brother once drove.");
            std::ostringstream Out;
            Out<<Model<<'\n';
            if (F.Page==Frontier::Panel::Social)
            {
                const auto& E=F.Diplomacy.People[F.Diplomacy.Pick];
                Speaker=E.Name;
                Out<<"SPEAK "<<Speaker<<" "<<E.State()<<" Trust "<<E.Trust<<" allied "<<E.Alliance<<". ";
            }
            if (F.Page==Frontier::Panel::Notices && F.Jobs.Active<0 && F.Jobs.Completed!=7)
            {
                Available=7&~F.Jobs.Completed;
                Out<<"PITCH ";
                for (int I=0;I<3;++I) if (Available&(1<<I)) Out<<I+1<<" "<<F.Jobs.Goal(I,F.Land)<<". ";
            }
            Out<<"Day "<<F.Day<<", tension "<<F.Narrator.Tension<<", truce "<<F.Truce
                <<", territorial changes "<<F.Changes<<", vault wins "<<F.Dungeon.Wins;
            if (F.Party.Miri.Joined) Out<<", Miri trust "<<F.Party.Miri.Trust;
            if (F.Party.Finch.Joined) Out<<", Finch trust "<<F.Party.Finch.Trust;
            Out<<", hero level "<<F.Build.Level<<", patrols helped "<<F.Land.Events;
            if (!F.Jobs.Journal.empty()) Out<<", latest job "<<F.Jobs.Journal.back();
            int Memories=0;
            for(auto I=F.Diplomacy.Memory.rbegin();I!=F.Diplomacy.Memory.rend() && Memories<3;++I)
                if (Speaker.empty() || I->find(Speaker)!=std::string::npos) { Out<<", "<<*I; ++Memories; }
            if (!F.Record.History.empty()) Out<<", latest succession "<<F.Record.History.back();
            Out<<'\n';
            for (auto& Option:Allowed) Out<<Option<<'\n';
            return Out.str();
        }
        bool Accept(unsigned Id,int Current,const std::string& Choice)
        {
            if (Id!=Ticket || Current!=Revision || Allowed.empty()) return false;
            if (Choice.size()>2 && Choice[1]=='|' && ValidSpeech(Choice.substr(2)))
            {
                if (Choice[0]=='S' && !Speaker.empty()) Line=Speaker+" | "+Choice.substr(2);
                else if (Choice[0]>='1' && Choice[0]<='3' && (Available&(1<<(Choice[0]-'1'))))
                    Line="Offer "+Choice.substr(0,1)+" | "+Choice.substr(2);
                else return false;
                Allowed.clear();
                return true;
            }
            if (Choice.size()!=1 || Choice[0]<'0' || Choice[0]>'2') return false;
            std::size_t Index=Choice[0]-'0';
            if (Index>=Allowed.size()) return false;
            Line=Allowed[Index];
            Allowed.clear();
            return true;
        }
    };
}
