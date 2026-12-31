#include "../Source/Stillwater/CrossingHost.h"
#include "../Source/Stillwater/FieldView.h"
#include <cassert>

using namespace Expedition;
int main()
{
    View V;
    assert(V.Distance()==340 && V.Pitch()==-14 && View::Scale(1,1)<0.71f);
    V.Tactical=true;
    V.Update(0.125f);
    assert(V.Distance()==770);
    V.Update(1);
    assert(V.Distance()==1200 && V.Pitch()==-64);
    V.Tactical=false;
    V.Update(.25f);
    assert(!V.Blend);

    Crossing C;
    C.Units[2].Speed=9;
    C.Begin(42);
    assert(C.Turn()==2 && !C.Act(Move::Strike,2) && !C.Act(Move::Strike,1));
    assert(C.Act(Move::West) && C.Act(Move::West) && !C.Act(Move::West));
    assert(C.Act(Move::Wait) && C.Turn()==0);
    assert(!C.Act(Move::West) && !C.Act(Move::South));
    C.Wire=true;
    C.Units[0].Hp=5;
    assert(C.Act(Move::East) && !C.Units[0].Hp && C.Turn()==1);
    assert(C.Act(Move::Brace) && C.Turn()==2 && !C.Act(Move::Strike,0));

    Hero H{"Sable",Kin::Dwarf,Calling::Warden,Past::Keeper,5,4};
    assert(H.Create(C,17) && C.Units[0].Hp==14 && C.Units[1].Hp==12);
    Hero Invalid=H;
    Invalid.Dye=8;
    assert(!Invalid.Create(C,8));
    Invalid=H;
    Invalid.Name="\n";
    assert(!Invalid.Valid());
    assert(C.Act(Move::Disarm) && C.Act(Move::Shade) && C.Hidden());
    assert(C.Act(Move::Wait) && C.Act(Move::East) && !C.Hidden());
    assert(!C.Act(Move::East) && C.Act(Move::BreakGate) && C.Gate);
    assert(C.Act(Move::Wait) && C.Act(Move::Wait) && C.Act(Move::BreakGate) && !C.Gate);
    assert(Decide(C,Stance::Hold).Action==Move::Brace);

    Run Game;
    assert(Game.Start(H,23) && Game.Apply({Move::Disarm}));
    const auto Bytes=Game.Save();
    Run Other;
    assert(Other.Load(Bytes) && Other.Player().Name=="Sable" && Other.Player().Face==5);
    for (auto Bad:{Bytes+"x",Bytes.substr(0,Bytes.size()/2),std::string("SW2"),std::string(33000,'a')})
        assert(!Other.Load(Bad) && Other.Save()==Bytes);
    for (int n=0;n<150 && !Game.Board().Over();++n)
    {
        auto I=Decide(Game.Board(),Stance::Advance);
        assert(Game.Apply(I) && Other.Apply(I));
        assert(Game.Save()==Other.Save() && Game.Board().LastRoll==Other.Board().LastRoll);
    }
    assert(Game.Board().Over() && Game.World().CompletedDay()==3);
    assert(!Game.Apply({Move::Wait}) && Other.Load(Game.Save()) && Other.World().CompletedDay()==3);
    assert(Game.World().Status(2).Store.Food==Other.World().Status(2).Store.Food);

    Host S;
    assert(S.Open(H,3));
    const int Lead=S.Connect(0),Guest=S.Connect(1);
    assert(Lead && Guest && !S.Connect(1) && !S.Submit(Guest,0,Move::Wait));
    assert(S.Controls(Lead) && !S.Controls(Guest) && S.Choose(Lead,H) && !S.Choose(Guest,H));
    assert(!S.Direct(Guest,Stance::Hold) && S.Direct(Lead,Stance::Hold));
    assert(S.Submit(Lead,0,Move::Disarm) && !S.Submit(Lead,0,Move::Disarm));
    assert(!S.Choose(Lead,H));
    S.Disconnect(Guest);
    assert(S.State().Board().Turn()==0);
    int New=S.Connect(1);
    assert(New!=Guest && !S.Submit(Guest,S.State().Revision(),Move::Wait));
    assert(!S.Restore(Bytes));
    // Keep both players passive until the lead dies, then disconnect the survivor.
    Host Fall;
    assert(Fall.Open(H,17));
    int A=Fall.Connect(0),B=Fall.Connect(1);
    for (int n=0;n<100 && Fall.State().Board().Units[0].Hp;++n)
    {
        const auto& R=Fall.State();
        assert(Fall.Submit(R.Board().Turn()==0 ? A : B,R.Revision(),Move::Wait));
    }
    assert(!Fall.State().Board().Units[0].Hp && Fall.State().Board().Units[1].Hp);
    Fall.Disconnect(B);
    assert(Fall.Submit(A,Fall.State().Revision(),Move::Brace));
}
