#include "../Source/Stillwater/CrossingHost.h"
#include <cassert>
using namespace Expedition;
int main()
{
    for (unsigned Seed=1;Seed<=1000;++Seed)
    {
        Hero H{"Finch",Kin(Seed%3),Calling((Seed/3)%3),Past((Seed/9)%3)};
        Run Original;
        assert(Original.Start(H,Seed));
        for (int Step=0;Step<150 && !Original.Board().Over();++Step)
        {
            auto Choice=Decide(Original.Board(),Stance::Advance);
            assert(Original.Apply(Choice));
        }
        assert(Original.Board().Over());
        Run Replay;
        assert(Replay.Load(Original.Save()));
        for (int I=0;I<3;++I)
        {
            const auto& A=Replay.Board().Units[I];
            const auto& B=Original.Board().Units[I];
            assert(A.Hp==B.Hp && A.X==B.X && A.Y==B.Y);
        }
        assert(Original.Board().Seed==Replay.Board().Seed);
        assert(Original.World().Status(1).Current.Kind==Replay.World().Status(1).Current.Kind);
    }
}
