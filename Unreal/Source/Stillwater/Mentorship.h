#pragma once
#include <map>
#include <set>

namespace StillwaterCoop
{
    enum class Skill { AnimalHandling, Survival, Persuasion };
    struct Teacher
    {
        bool IsNpc;
        int Id;
        bool operator<(const Teacher& Other) const
        {
            return IsNpc != Other.IsNpc ? IsNpc < Other.IsNpc : Id < Other.Id;
        }
    };
    struct Record
    {
        // Stable content IDs survive replays, cloned worlds and mentor changes.
        std::map<int, Teacher> Lessons;
        bool Recognized() const { return Lessons.size() >= 5; }
        bool Trained() const { return Lessons.size() >= 10; }
        bool Interaction() const { return Lessons.size() >= 25; }
        bool Title() const { return Lessons.size() >= 50; }
        int With(Teacher Source) const
        {
            int Count = 0;
            for (const auto& Entry : Lessons)
                if (Entry.second.Id == Source.Id && Entry.second.IsNpc == Source.IsNpc) ++Count;
            return Count;
        }
    };
    struct Journal
    {
        std::map<Skill, Record> History;
        std::set<Skill> Equipped;
        int LessonCount() const
        {
            int Total = 0;
            for (const auto& Line : History) Total += static_cast<int>(Line.second.Lessons.size());
            return Total;
        }
        Record Read(Skill Field) const
        {
            auto It = History.find(Field);
            return It == History.end() ? Record{} : It->second;
        }
        bool Equip(const std::set<Skill>& Picks)
        {
            if (Picks.size() > 2) return false;
            for (Skill Field : Picks)
                if (!Read(Field).Trained()) return false;
            Equipped = Picks;
            return true;
        }
    };
}
