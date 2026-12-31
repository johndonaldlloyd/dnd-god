#pragma once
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
        };
        struct Realm
        {
            int Manager;
            std::set<int> Allowed;
            std::map<int, Objective> Goals;
            int LootOwner = 0;
        };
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
        bool Register(int Id, int Level)
        {
            return Id > 0 && Level > 0 && Profiles.emplace(Id, Profile{Level}).second;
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
        bool BannerAvailable(Session S) const { return Current(S) && Profiles.at(S.Player).HasBanner(); }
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
        // Called by the world rules when an objective actually succeeds.
        bool Complete(int World, int Goal)
        {
            auto W = Worlds.find(World);
            if (W == Worlds.end()) return false;
            auto& R = W->second;
            auto It = R.Goals.find(Goal);
            if (It == R.Goals.end() || It->second.Done) return false;
            It->second.Done = true;
            for (int Id : It->second.Helpers) ++Profiles.at(Id).Credits;
            return true;
        }
    };
}
