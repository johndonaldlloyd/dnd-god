#pragma once
#include "Reputation.h"
#include <string>

namespace StillwaterPeople
{
    enum class Craft { Medicine, Command, Scouting, Guard };
    struct Kit
    {
        std::string Look, Role, Gear, Tactics;
    };
    struct Person
    {
        int OriginCR = 0;
        StillwaterReputation::Observer Outlook{};
        std::string Name;
        Kit Loadout;
        int Commander = 0;
        int Joined = -1;
        std::map<Craft,int> Practice;
        std::map<int,int> Bonds;
        int Mastery(Craft Skill) const
        {
            auto It = Practice.find(Skill);
            return It == Practice.end() ? 0 : It->second / 10;
        }
    };
    // Owned by one world's trusted simulation. IDs are stable through every career change.
    class Population
    {
        int Day = 0;
        std::map<int,Person> People;
        std::set<int> Completed;
    public:
        StillwaterReputation::Ledger News;
        bool Add(int Id, int CR, StillwaterReputation::Observer Outlook)
        {
            if (Id<=0 || CR<0 || People.count(Id)) return false;
            auto& P=People[Id];
            P.OriginCR=CR;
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
            if (!People.count(Id) || Value.empty() || Value.size()>80) return false;
            People.at(Id).Name=Value;
            return true;
        }
        // Report once per resolved task. A skilled partner trains a less practiced NPC.
        bool Resolve(int Event, int Id, Craft Skill, int Partner=0)
        {
            if (!People.count(Id) || Partner==Id || (Partner && !People.count(Partner))
                || Event<=0 || !Completed.insert(Event).second) return false;
            auto& A=People.at(Id);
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
        bool Customize(int Id, int Leader, const Kit& Choice)
        {
            if (!People.count(Id) || Leader<=0 || Get(Id).Commander!=Leader || Get(Id).Name.empty())
                return false;
            People.at(Id).Loadout=Choice;
            return true;
        }
    };
}
