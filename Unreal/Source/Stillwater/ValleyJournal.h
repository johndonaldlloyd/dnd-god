#pragma once
#include "Waterworks.h"
#include <array>

namespace StillwaterValley
{
    enum class FileState { Missing, Present, Unreadable };
    struct Slot
    {
        FileState State = FileState::Missing;
        std::string Bytes;

        bool operator==(const Slot& Other) const
        {
            return State==Other.State && Bytes==Other.Bytes;
        }
    };
    enum class Recovery { Ready, Fallback, Damaged, Incompatible, Conflict, Unreadable, Changed, Unverified };

    // Single local writer. Keep the exact startup bytes so a restore or edit
    // between turns cannot silently be replaced by an old session.
    class Journal
    {
        std::array<Slot,2> Snapshot;
        Valley Current;
        Recovery Status = Recovery::Damaged;

        Recovery Select()
        {
            bool Damaged=false;
            bool Loaded=false;
            const std::string Prefix="valley-v1:";
            for (int I=0; I<2; ++I)
            {
                const auto& File=Snapshot[I];
                if (File.State==FileState::Missing) continue;
                if (File.State==FileState::Unreadable) return Recovery::Unreadable;
                const auto& Data=File.Bytes;
                // Only a known v1 record or a torn prefix is safe to rotate over.
                if (Data.compare(0,Prefix.size(),Prefix)!=0 && Prefix.compare(0,Data.size(),Data)!=0)
                    return Recovery::Incompatible;
                Valley Candidate;
                if (!Candidate.Load(Data))
                {
                    Damaged=true;
                    continue;
                }
                if (Candidate.Revision()%2!=I) return Recovery::Conflict;
                if (Loaded && !Current.IsSuccessorOf(Candidate) && !Candidate.IsSuccessorOf(Current))
                    return Recovery::Conflict;
                if (!Loaded || Candidate.Revision()>Current.Revision()) Current=Candidate;
                Loaded=true;
            }
            if (!Damaged) return Recovery::Ready;
            return Loaded ? Recovery::Fallback : Recovery::Damaged;
        }
    public:
        const Valley& View() const { return Current; }
        Recovery State() const { return Status; }
        bool Writable() const { return Status==Recovery::Ready || Status==Recovery::Fallback; }

        template<class Storage>
        void Open(Storage& Disk)
        {
            Current=Valley{};
            Snapshot={Disk.Read(0),Disk.Read(1)};
            Status=Select();
        }

        template<class Storage>
        bool Commit(Storage& Disk, const Valley& Next)
        {
            if (!Writable() || !Next.IsSuccessorOf(Current)) return false;
            for (int I=0; I<2; ++I)
                if (!(Disk.Read(I)==Snapshot[I]))
                {
                    Status=Recovery::Changed;
                    return false;
                }
            const int Index=Next.Revision()%2;
            const Slot Expected{FileState::Present,Next.Save()};
            if (!Disk.Write(Index,Expected.Bytes) || !(Disk.Read(Index)==Expected))
            {
                // A failed readback does not prove that the write was lost.
                Status=Recovery::Unverified;
                return false;
            }
            Snapshot[Index]=Expected;
            Current=Next;
            Status=Recovery::Ready;
            return true;
        }
    };
}
