#include "../Source/Stillwater/CrossingHost.h"
#include "../Source/Stillwater/CampaignWrite.h"
#include <cassert>

using namespace Expedition;

struct Disk
{
    enum class Fault { None, Write, Torn, Changed, Move, Readback };
    Fault Failure=Fault::None;
    std::string Bytes,Temp;
    int Writes=0,Promotions=0;
    bool Exists() const { return !Bytes.empty(); }
    bool Read(std::string& Data) const
    {
        if (!Exists() || (Failure==Fault::Readback && Promotions)) return false;
        Data=Bytes;
        return true;
    }
    bool Stage(const std::string& Data)
    {
        ++Writes;
        Temp=Data;
        if (Failure==Fault::Torn) Temp.pop_back();
        if (Failure==Fault::Changed) Bytes.append("\0external",9);
        return Failure!=Fault::Write;
    }
    bool ReadStage(std::string& Data) const { Data=Temp; return true; }
    bool Promote(bool Replace)
    {
        if ((!Replace && Exists()) || Failure==Fault::Move) return false;
        ++Promotions;
        Bytes=Temp;
        Temp.clear();
        return true;
    }
};

static Run Battle(unsigned Seed)
{
    Run R;
    assert(R.Start(Hero{},Seed,1,1,true));
    for (int Choice:{R.Road().Map.Linked(1,4) ? 1 : 3,4,5,8,Journey::Fight})
        assert(R.Explore(Choice));
    assert(R.InCombat());
    return R;
}

int main()
{
    const Run Start=Battle(42);
    Host Pair;
    assert(Pair.Restore(Start.Save()));
    const int Lead=Pair.Connect(0,true),Guest=Pair.Connect(1,true);
    assert(Pair.Submit(Lead,Start.Revision(),Move::Wait));
    assert(Pair.Controls(Guest));
    const auto Before=Pair.State().Save();
    const auto Version=Pair.State().Revision();
    Host Solo;
    assert(Solo.Restore(Start.Save()));
    const int Alone=Solo.Connect(0);
    assert(Solo.Submit(Alone,Start.Revision(),Move::Wait));
    const auto Expected=Solo.State().Save();
    assert(Before!=Expected);

    for (auto Failure:{Disk::Fault::Write,Disk::Fault::Torn,Disk::Fault::Changed,
                       Disk::Fault::Move,Disk::Fault::Readback})
    {
        auto Session=Pair;
        Disk D;
        D.Bytes=Before;
        D.Failure=Failure;
        auto Last=Before;
        const auto Store=[&](const Run& R){ return StoreCampaign(D,R,Last,false); };
        assert(Session.Disconnect(Guest,true) && !Session.Disconnect(Guest,true));
        assert(!Session.ResumeSeatsChecked(Store));
        assert(Session.State().Save()==Before && Last==Before && D.Writes==1);
        assert(!Session.Submit(Guest,Version,Move::Wait));
        D.Failure=Disk::Fault::None;
        if (Failure==Disk::Fault::Changed || Failure==Disk::Fault::Readback)
        {
            // A late edit or uncertain promotion requires reload. Never
            // overwrite a different primary, even if it starts with valid text.
            assert(!Session.ResumeSeatsChecked(Store) && D.Writes==1);
            if (Failure==Disk::Fault::Changed)
            {
                Run Check;
                assert(D.Bytes.size()==Before.size()+9 && !Check.Load(D.Bytes));
            }
            else assert(D.Bytes==Expected);
            continue;
        }
        assert(Session.ResumeSeatsChecked(Store) && D.Writes==2 && D.Promotions==1);
        assert(Session.State().Save()==Expected && D.Bytes==Expected && Last==Expected);
        assert(Session.Controls(Lead) && !Session.Submit(Lead,Version,Move::Wait));
        assert(Session.ResumeSeatsChecked(Store) && D.Writes==2);
    }

    // Rejoining before a retry gives the new ticket the original turn.
    assert(Pair.Disconnect(Guest,true));
    auto Reject=[](const Run&) { return false; };
    assert(!Pair.ResumeSeatsChecked(Reject));
    const int Replacement=Pair.Connect(1,true);
    assert(Replacement && Replacement!=Guest && Pair.ResumeSeatsChecked(Reject));
    assert(Pair.Controls(Replacement) && Pair.State().Save()==Before);
    assert(!Pair.Submit(Guest,Version,Move::Wait) && !Pair.Disconnect(Guest,true));
    assert(Pair.Submit(Replacement,Version,Move::Brace));

    // Restore during the ally turn with only the lead present.
    Disk D;
    std::string Last;
    Host Resume;
    assert(Resume.Restore(Before));
    assert(StoreCampaign(D,Resume.State(),Last,true));
    assert(!StoreCampaign(D,Resume.State(),Last,true) && D.Writes==1);
    assert(Resume.Connect(0,true));
    assert(Resume.ResumeSeatsChecked([&](const Run& R){ return StoreCampaign(D,R,Last,false); }));
    Run Loaded;
    assert(Loaded.Load(D.Bytes) && Loaded.Save()==Expected && D.Promotions==2);

    // The lead can leave on their turn too. A remaining guest keeps their
    // own seat, never receives lead permissions, and sees only saved moves.
    Host Away;
    assert(Away.Restore(Start.Save()));
    const int Owner=Away.Connect(0,true),Visitor=Away.Connect(1,true);
    assert(Away.Disconnect(Owner,true) && !Away.IsLead(Visitor));
    assert(!Away.ResumeSeatsChecked(Reject) && Away.State().Save()==Start.Save());
    assert(!Away.Travel(Visitor,Away.State().Revision(),Journey::Leave));
    assert(!Away.Submit(Owner,Away.State().Revision(),Move::Wait));
    assert(Away.ResumeSeatsChecked([](const Run& R){ Run Copy; return Copy.Load(R.Save()); }));
    assert(Away.Controls(Visitor) && !Away.IsLead(Visitor));
    const int Back=Away.Connect(0,true);
    assert(Back!=Owner && Away.IsLead(Back) && Away.ResumeSeatsChecked(Reject));

    // Disconnect on every ally turn across different rolls. Compare with
    // uninterrupted solo play through the lethal outcome and day transition.
    for (unsigned Seed=1;Seed<=32;++Seed)
    {
        Host Together,Single;
        const auto Opening=Battle(Seed).Save();
        assert(Together.Restore(Opening) && Single.Restore(Opening));
        const int Captain=Together.Connect(0,true),Player=Single.Connect(0);
        for (int Turn=0;Turn<100 && Single.State().InCombat();++Turn)
        {
            const int Ally=Together.Connect(1,true);
            assert(Ally && Together.ResumeSeatsChecked(Reject));
            const auto Action=Decide(Single.State().Board(),Stance::Advance).Action;
            const int At=Single.State().Revision();
            assert(Single.Submit(Player,At,Action) && Together.Submit(Captain,At,Action));
            assert(Together.Disconnect(Ally,true));
            Disk Slot;
            Slot.Bytes=Together.State().Save();
            auto Previous=Slot.Bytes;
            assert(Together.ResumeSeatsChecked([&](const Run& Candidate)
                { return StoreCampaign(Slot,Candidate,Previous,false); }));
            assert(Slot.Bytes==Single.State().Save() && Slot.Bytes==Together.State().Save());
            assert(Slot.Promotions<=1);
        }
        assert(!Single.State().InCombat() && Together.State().World().CompletedDay()==3);
        assert(Together.State().Road().Step==Single.State().Road().Step);
    }

    // No players means no unattended turns. Legacy sessions remain manual.
    Host Empty;
    assert(Empty.Restore(Before));
    assert(Empty.ResumeSeatsChecked(Reject) && Empty.State().Save()==Before);
    Host Legacy;
    assert(Legacy.Open(Hero{},7));
    const int A=Legacy.Connect(0,true),B=Legacy.Connect(1,true);
    assert(Legacy.Submit(A,0,Move::Wait) && Legacy.Disconnect(B,true));
    assert(Legacy.ResumeSeatsChecked(Reject) && Legacy.Controls(A));
}
