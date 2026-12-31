#include "../Source/Stillwater/ValleyJournal.h"
#include <cassert>
using namespace StillwaterValley;

struct MemoryDisk
{
    Slot Files[2];
    int Writes=0;
    bool Torn=false, Fail=false;
    Slot Read(int Index) const { return Files[Index]; }
    bool Write(int Index, const std::string& Bytes)
    {
        ++Writes;
        Files[Index]={FileState::Present,Torn ? Bytes.substr(0,5) : Bytes};
        return !Fail;
    }
};

static Valley Step(Valley V, Order Choice)
{
    assert(V.Apply(Choice,0,V.Revision())==Result::Applied);
    return V;
}

int main()
{
    MemoryDisk Disk;
    Journal J;
    J.Open(Disk);
    const auto First=Step({},Order::Share);
    const auto Second=Step(First,Order::Restore);
    const auto Third=Step(Second,Order::Rest);
    assert(Third.Save()=="valley-v1:sr.#118535731"); // Original v1 byte format
    assert(J.Writable() && !J.Commit(Disk,Second) && Disk.Writes==0);
    assert(J.Commit(Disk,First) && J.Commit(Disk,Second));
    J.Open(Disk);
    assert(J.View().Save()==Second.Save() && J.Commit(Disk,Third));
    J.Open(Disk);
    assert(J.View().Save()==Third.Save());
    const auto Good=Disk;
    const auto Fourth=Step(Third,Order::Haul);
    for (const auto& Bad : {std::string(),std::string("valley-"),Second.Save()+"x",
                            Second.Save()+std::string("\0xyz",4)})
    {
        Disk=Good;
        Disk.Files[0].Bytes=Bad;
        J.Open(Disk);
        assert(J.State()==Recovery::Fallback && J.Commit(Disk,Fourth));
        assert(J.State()==Recovery::Ready && Disk.Files[1]==Good.Files[1]);
    }

    auto Blocked=[&](Slot Other, Recovery Why)
    {
        Disk=Good;
        Disk.Files[0]=Other;
        J.Open(Disk);
        assert(J.State()==Why && !J.Writable() && !J.Commit(Disk,Fourth));
        assert(Disk.Writes==Good.Writes);
    };
    Blocked({FileState::Present,"valley-v2:future"},Recovery::Incompatible);
    Blocked({FileState::Unreadable,{}},Recovery::Unreadable);
    Blocked({FileState::Present,First.Save()},Recovery::Conflict);
    Blocked({FileState::Present,Step(Step({},Order::Rest),Order::Rest).Save()},Recovery::Conflict);
    Disk.Files[0]=Disk.Files[1]={FileState::Present,"valley-v1:"};
    J.Open(Disk);
    assert(J.State()==Recovery::Damaged && !J.Writable());

    Disk=Good;
    J.Open(Disk);
    Disk.Files[0].Bytes="valley-v2:future";
    assert(!J.Commit(Disk,Fourth) && J.State()==Recovery::Changed && Disk.Writes==Good.Writes);
    for (bool Tear : {true,false})
    {
        Disk=Good;
        J.Open(Disk);
        Disk.Torn=Tear;
        Disk.Fail=!Tear;
        assert(!J.Commit(Disk,Fourth) && J.State()==Recovery::Unverified);
        assert(J.View().Save()==Third.Save() && !J.Commit(Disk,Fourth));
        assert(Disk.Files[1]==Good.Files[1] && Disk.Writes==Good.Writes+1);
        J.Open(Disk);
        assert(J.View().Save()==(Tear ? Third : Fourth).Save());
    }
}
