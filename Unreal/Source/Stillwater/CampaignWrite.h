#pragma once
#include "ExpeditionLog.h"

namespace Expedition
{
    // One writer per campaign directory. Recheck after replay validation so a
    // restore made during staging isn't replaced by a stale session.
    template<class Storage>
    bool StoreCampaign(Storage& Disk,const Run& Candidate,std::string& LastSaved,bool Fresh)
    {
        auto Unchanged=[&]()
        {
            if (Fresh) return !Disk.Exists();
            std::string Current;
            return Disk.Read(Current) && Current==LastSaved;
        };
        if (!Unchanged()) return false;
        const auto Bytes=Candidate.Save();
        std::string Verified;
        Run Replay;
        if (!Disk.Stage(Bytes) || !Disk.ReadStage(Verified) || Verified!=Bytes ||
            !Replay.Load(Verified) || !Unchanged() || !Disk.Promote(!Fresh)) return false;
        if (!Disk.Read(Verified) || Verified!=Bytes) return false;
        LastSaved=Bytes;
        return true;
    }
}
