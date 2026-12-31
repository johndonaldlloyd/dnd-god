#pragma once
#include "Reputation.h"
#include <string>
#include <optional>

namespace StillwaterPeople
{
    enum class Craft { Medicine, Command, Scouting, Guard };
    struct Kit
    {
        std::string Look, Role, Gear, Tactics;
    };
    using ClassBuild = std::map<std::string,int>;
    struct CareerRules
    {
        // World-authored event IDs. Only the primary actor earns the milestone.
        std::set<int> Milestones;
        int VeteranCeiling = 0;
        int CompanionLevels = 0;
        std::set<std::string> AllowedClasses;
        bool AllowMulticlass = false;
    };
    struct Person
    {
        int OriginCR = 0;
        int VeteranCR = 0;
        ClassBuild Classes;
        // An empty rating selects the class sheet exclusively.
        std::optional<int> ActiveCR() const
        {
            if (!Classes.empty()) return std::nullopt;
            return VeteranCR;
        }
        StillwaterReputation::Observer Outlook{};
        std::string Name;
        Kit Loadout;
        int Commander = 0;
        int Joined = -1;
        bool FullRecruit = false;
        bool CombatDuty = false;
        int Promoted = -1;
        std::map<Craft,int> Practice;
        std::map<int,int> Bonds;
        int Mastery(Craft Skill) const
        {
            auto It = Practice.find(Skill);
            return It == Practice.end() ? 0 : It->second / 10;
        }
    };
    // Owned by one world's trusted simulation. IDs are stable through every career change.
    class BackgroundWorld;
    class Population
    {
        friend class BackgroundWorld;
        CareerRules Rules;
        int Day = 0;
        std::map<int,Person> People;
        std::set<int> Completed;
    public:
        Population() = default;
        explicit Population(const CareerRules& Config) : Rules(Config) {}
        StillwaterReputation::Ledger News;
        bool Add(int Id, int CR, StillwaterReputation::Observer Outlook)
        {
            if (Id<=0 || CR<0 || People.count(Id)) return false;
            auto& P=People[Id];
            P.OriginCR=P.VeteranCR=CR;
            P.Outlook=Outlook;
            return true;
        }
        const Person& Get(int Id) const { return People.at(Id); }
        void Advance(int Date)
        {
            if (Date<=Day) return;
            Day=Date;
            News.Advance(Date);
        }
        int Service(int Id) const
        {
            int Since=Get(Id).Joined;
            return Since<0 ? 0 : Day-Since;
        }
        bool Name(int Id, const std::string& Value)
        {
            if (!People.count(Id) || Value.find_first_not_of(" \t\r\n")==std::string::npos || Value.size()>80) return false;
            People.at(Id).Name=Value;
            return true;
        }
        // Report once per resolved task. A skilled partner trains a less practiced NPC.
        bool Resolve(int Event, int Id, Craft Skill, int Partner=0)
        {
            if (!People.count(Id) || Partner==Id || (Partner && !People.count(Partner))
                || Event<=0 || !Completed.insert(Event).second) return false;
            auto& A=People.at(Id);
            if (A.Classes.empty() && A.VeteranCR<Rules.VeteranCeiling && Rules.Milestones.count(Event))
                ++A.VeteranCR;
            if (!Partner) { ++A.Practice[Skill]; return true; }
            auto& B=People.at(Partner);
            const int Gap=A.Mastery(Skill)-B.Mastery(Skill);
            A.Practice[Skill]+=Gap<0 ? 2 : 1;
            B.Practice[Skill]+=Gap>0 ? 2 : 1;
            ++A.Bonds[Partner];
            ++B.Bonds[Id];
            return true;
        }
        bool Enlist(int Id, int Leader)
        {
            if (!People.count(Id) || Leader<=0 || Leader==Id) return false;
            auto& P=People.at(Id);
            if (P.Commander) return false;
            const auto S=News.View(Id,Leader);
            const bool Willing=P.Outlook.Civilian ? S.Mercy>0 && S.Trust>=2 :
                News.Respond(Id,Leader,P.Outlook)==StillwaterReputation::Reaction::Volunteer;
            if (!Willing) return false;
            P.Commander=Leader;
            P.Joined=Day;
            return true;
        }
        // Orders for enlisted NPCs. Gear is descriptive until inventory integration.
        bool Equip(int Id, int Leader, const std::string& Gear)
        {
            if (!People.count(Id) || Leader<=0 || Get(Id).Commander!=Leader) return false;
            People.at(Id).Loadout.Gear=Gear;
            return true;
        }
        bool AssignCombat(int Id, int Leader, bool OnDuty)
        {
            if (!People.count(Id) || Leader<=0 || Get(Id).Commander!=Leader) return false;
            People.at(Id).CombatDuty=OnDuty;
            return true;
        }
        // Direct named recruitment and later promotion share one transition.
        bool Promote(int Id, int Leader, const std::string& ChosenName = {})
        {
            if (!People.count(Id) || Leader<=0 || Leader==Id) return false;
            auto& P=People.at(Id);
            const auto& Label=ChosenName.empty() ? P.Name : ChosenName;
            if (P.FullRecruit || Label.size()>80 || Label.find_first_not_of(" \t\r\n")==std::string::npos)
                return false;
            if (P.Commander && P.Commander!=Leader) return false;
            if (!P.Commander && !Enlist(Id,Leader)) return false;
            P.Name=Label;
            P.FullRecruit=true;
            P.Promoted=Day;
            return true;
        }
        // Validate before enlisting or promoting. Existing full recruits may opt in too.
        bool AdoptClasses(int Id, int Leader, const ClassBuild& Build)
        {
            if (!People.count(Id) || Leader<=0 || Build.empty() ||
                (!Rules.AllowMulticlass && Build.size()>1)) return false;
            auto& P=People.at(Id);
            if (!P.Classes.empty() || (P.Commander && P.Commander!=Leader)) return false;
            int Remaining=Rules.CompanionLevels;
            for (const auto& Choice : Build)
            {
                if (Choice.first.empty() || !Rules.AllowedClasses.count(Choice.first) ||
                    Choice.second<=0 || Choice.second>Remaining) return false;
                Remaining-=Choice.second;
            }
            if (Remaining || (!P.FullRecruit && !Promote(Id,Leader))) return false;
            P.Classes=Build;
            return true;
        }
        std::vector<int> Roster(int Leader, bool FullOnly, bool CombatOnly) const
        {
            std::vector<int> Result;
            for (const auto& Entry : People)
            {
                const auto& P=Entry.second;
                if (Leader>0 && P.Commander==Leader && (!FullOnly || P.FullRecruit)
                    && (!CombatOnly || P.CombatDuty)) Result.push_back(Entry.first);
            }
            return Result;
        }
        bool Customize(int Id, int Leader, const Kit& Choice)
        {
            if (!People.count(Id) || Leader<=0 || Get(Id).Commander!=Leader)
                return false;
            People.at(Id).Loadout=Choice;
            return true;
        }
    };
}
