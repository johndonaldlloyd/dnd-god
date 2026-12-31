#pragma once
#include "Mentorship.h"
#include <map>
#include <set>

namespace StillwaterCoop
{
    // Trusted simulation thread only. Never accept progress events from clients.
    enum class Contribution { Rescue, Negotiation, Combat };
    struct Session { int Player; int World; unsigned long long Ticket; };
    struct Profile
    {
        int Level;
        int Credits = 0;
        bool HasBanner() const { return Credits >= 3; }
    };
    class Party
    {
        struct Objective
        {
            std::set<int> Helpers;
            bool Done = false;
            int Challenge = 0;
            Skill Field = Skill::AnimalHandling;
            std::map<int, Teacher> Pending;
        };
        struct Realm
        {
            int Manager;
            std::set<int> Allowed;
            std::map<int, Objective> Goals;
            int LootOwner = 0;
            std::map<int, std::set<Skill>> Tutors{};
        };
        std::map<int, Journal> Journals;
        std::map<int, std::set<Skill>> Proficiencies;
        std::map<int, Profile> Profiles;
        std::map<int, Realm> Worlds;
        std::map<int, Session> Active;
        unsigned long long Next = 0;
        bool Current(Session S) const
        {
            auto It = Active.find(S.Player);
            return It != Active.end() && It->second.Ticket == S.Ticket && It->second.World == S.World;
        }
    public:
        bool Register(int Id, int Level, const std::set<Skill>& Skills = {})
        {
            if (Id <= 0 || Level <= 0 || !Profiles.emplace(Id, Profile{Level}).second) return false;
            Proficiencies.emplace(Id, Skills);
            Journals.emplace(Id, Journal{});
            return true;
        }
        bool Create(int World, int Manager, const std::set<int>& Guests, const std::set<int>& Goals)
        {
            if (World <= 0 || !Profiles.count(Manager)) return false;
            Realm R{Manager, Guests, {}};
            R.Allowed.insert(Manager);
            for (int Id : Goals) R.Goals.emplace(Id, Objective{});
            return Worlds.emplace(World, R).second;
        }
        Session Join(int Player, int World)
        {
            auto It = Worlds.find(World);
            if (!Profiles.count(Player) || It == Worlds.end() || !It->second.Allowed.count(Player))
                return {};
            return Active[Player] = Session{Player, World, ++Next};
        }
        void Leave(Session S) { if (Current(S)) Active.erase(S.Player); }
        int Level(Session S) const
        {
            return Current(S) ? Profiles.at(Worlds.at(S.World).Manager).Level : 0;
        }
        bool BannerAvailable(Session S) const { return Current(S) && (Profiles.at(S.Player).HasBanner() || Journals.at(S.Player).LessonCount() >= 3); }
        Profile Home(int Player) const { return Profiles.at(Player); }
        bool Claim(Session S)
        {
            if (!Current(S)) return false;
            auto& Owner = Worlds.at(S.World).LootOwner;
            if (Owner) return false;
            Owner = S.Player;
            return true;
        }
        bool HoldsItem(Session S) const
        {
            return Current(S) && Worlds.at(S.World).LootOwner == S.Player;
        }
        bool Contribute(Session S, int Goal, Contribution Kind)
        {
            if (!Current(S)) return false;
            switch (Kind)
            {
                case Contribution::Rescue:
                case Contribution::Negotiation:
                case Contribution::Combat: break;
                default: return false;
            }
            auto& R = Worlds.at(S.World);
            auto It = R.Goals.find(Goal);
            return S.Player != R.Manager && It != R.Goals.end() && !It->second.Done
                && It->second.Helpers.insert(S.Player).second;
        }
        // Trusted content setup. A challenge is the same lesson across worlds.
        bool Lesson(int World, int Goal, int Challenge, Skill Field)
        {
            if (!Worlds.count(World) || Challenge <= 0) return false;
            auto& Goals = Worlds.at(World).Goals;
            if (!Goals.count(Goal)) return false;
            auto& O = Goals.at(Goal);
            if (O.Done || O.Challenge) return false;
            O.Challenge = Challenge;
            O.Field = Field;
            return true;
        }
        bool Tutor(int World, int Npc, const std::set<Skill>& Fields)
        {
            return Npc > 0 && Worlds.count(World) && Worlds.at(World).Tutors.emplace(Npc, Fields).second;
        }
        // World rules emit this only after witnessing both participants use the skill.
        // A human teacher must have a live session. NPCs are local to this realm.
        bool Practice(Session Student, int Goal, Skill Field, Session Mentor, int Npc = 0)
        {
            if (!Current(Student)) return false;
            auto& R = Worlds.at(Student.World);
            if (!R.Goals.count(Goal)) return false;
            auto& O = R.Goals.at(Goal);
            if (O.Done || !O.Challenge || O.Field != Field) return false;
            if (Npc)
            {
                if (Mentor.Ticket || Mentor.Player || Mentor.World || !R.Tutors.count(Npc)
                    || !R.Tutors.at(Npc).count(Field)) return false;
            }
            else if (!Current(Mentor) || Mentor.World != Student.World
                     || Student.Player == Mentor.Player || !Proficiencies.at(Mentor.Player).count(Field))
                return false;
            if (Journals.at(Student.Player).Read(Field).Lessons.count(O.Challenge)) return false;
            return O.Pending.emplace(Student.Player, Teacher{Npc != 0, Npc ? Npc : Mentor.Player}).second;
        }
        Record Progress(int Player, Skill Field) const { return Journals.at(Player).Read(Field); }
        bool Equip(Session S, const std::set<Skill>& Picks)
        {
            return Current(S) && Journals.at(S.Player).Equip(Picks);
        }
        int Bonus(Session S, Skill Field) const
        {
            return Current(S) && Journals.at(S.Player).Equipped.count(Field) ? 1 : 0;
        }
        // Called by the world rules when an objective actually succeeds.
        bool Complete(int World, int Goal)
        {
            auto W = Worlds.find(World);
            if (W == Worlds.end()) return false;
            auto& R = W->second;
            auto It = R.Goals.find(Goal);
            if (It == R.Goals.end() || It->second.Done) return false;
            It->second.Done = true;
            const auto& O = It->second;
            for (const auto& Pair : O.Pending)
                Journals.at(Pair.first).History[O.Field].Lessons.emplace(O.Challenge, Pair.second);
            for (int Id : It->second.Helpers) ++Profiles.at(Id).Credits;
            return true;
        }
    };
}
