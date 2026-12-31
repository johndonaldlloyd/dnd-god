#include "../Source/Stillwater/Coop.h"
#include <cassert>
using namespace StillwaterCoop;

int main()
{
    constexpr auto A = Skill::AnimalHandling, B = Skill::Survival, C = Skill::Persuasion;
    Party P;
    std::set<int> Goals;
    for (int i=1; i<=71; ++i) Goals.insert(i);
    assert(P.Register(1,12) && P.Register(2,5,{A}) && P.Register(3,4));
    assert(P.Create(1,1,{},Goals) && P.Create(2,2,{1,3},Goals));
    assert(P.Tutor(1,7,{A,B,C}) && P.Tutor(2,8,{A}));
    auto Mentor = P.Join(2,2), Other = P.Join(3,2);
    auto Solo = P.Join(1,1);
    assert(!P.Equip(Solo,{A}));
    for (int i=1; i<=70; ++i)
    {
        Skill Field = i<=50 ? A : i<=60 ? B : C;
        assert(P.Lesson(1,i,i,Field) && P.Lesson(2,i,i,Field));
        assert(!P.Practice(Solo,i,Field,Mentor));
        assert(!P.Practice(Solo,i,Field,{},8));
        assert(P.Practice(Solo,i,Field,{},7));
        assert(!P.Practice(Solo,i,Field,{},7));
        assert(P.Complete(1,i) && !P.Complete(1,i));
        assert(P.BannerAvailable(Solo) == (i>=3));
        if (i<=50)
        {
            auto R = P.Progress(1,A);
            assert(R.Recognized()==(i>=5) && R.Trained()==(i>=10));
            assert(R.Interaction()==(i>=25) && R.Title()==(i>=50));
        }
    }
    assert(P.Equip(Solo,{A,B}) && !P.Equip(Solo,{A,B,C}));
    assert(P.Bonus(Solo,A)==1 && P.Bonus(Solo,B)==1 && !P.Bonus(Solo,C));
    auto Guest = P.Join(1,2);
    assert(!P.Bonus(Solo,A) && P.Bonus(Guest,A)==1);
    assert(!P.Practice(Guest,1,A,Mentor));
    assert(!P.Practice(Mentor,1,A,Mentor));
    assert(!P.Practice(Other,1,B,Mentor));
    assert(P.Lesson(2,71,71,A));
    assert(!P.Practice(Guest,71,A,Other));
    assert(P.Practice(Guest,71,A,Mentor));
    assert(!P.Practice(Guest,71,A,{},8));
    P.Leave(Guest);
    assert(P.Progress(1,A).Lessons.size()==50);
    assert(P.Complete(2,71));
    assert(P.Progress(1,A).With({true,7})==50 && P.Progress(1,A).With({false,2})==1);
    assert(P.Bonus(P.Join(1,1),A)==1);
    for(int i=1; i<=50; ++i)
    {
        if (i<=25) assert(P.Practice(Other,i,A,Mentor));
        else assert(P.Practice(Other,i,A,{},8));
        assert(P.Complete(2,i));
    }
    assert(P.Progress(3,A).Title() && P.Progress(3,A).With({false,2})==25);
    assert(P.Equip(Other,{A}) && P.Bonus(Other,A)==1 && !P.Bonus(Mentor,A));
}
