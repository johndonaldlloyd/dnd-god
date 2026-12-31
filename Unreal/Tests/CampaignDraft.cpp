#include "../Source/Stillwater/LocalTheme.h"
#include <cassert>
using namespace Expedition;
int main()
{
    Theme T;
    assert(!T.Read("short") && !T.Active());
    assert(T.Read("Dust\nArin\nHook\nRule\nHome\nFriends\n") && T.Active());
    assert(!T.Read("Dust\n!\nHook\nRule\nHome\nFriends\n"));
    assert(std::string(T.Desert().Title)=="Dust");
    Run R;
    Draft D;
    assert(!D.Build(R,17));
    D.Forward();
    D.Pick(2);
    D.Forward();
    D.Pick(1);
    assert(D.Name=="Kael" && D.Line==1 && D.Background==1);
    D.Forward();
    D.Pick(2);
    D.Back();
    D.Pick(0);
    assert(D.Line==2);
    D.Screen=Page::Review;
    for (int I=0;I<3;++I) for (int J=0;J<3;++J) for (int K=0;K<4;++K)
    for (int L=0;L<3;++L) for (int M=0;M<3;++M) for (int N=0;N<4;++N)
    {
        D.Region=I; D.Line=J; D.Background=K; D.Role=L; D.Risk=M; D.Dye=N;
        assert(D.Build(R,42) && R.Board().Units[2].Hp==12+4*M);
        assert(R.Board().Wire==(I!=0) && R.Board().Lit==(I!=1));
        assert(R.Board().Integrity==(I==2 ? 3 : 2));
        assert(!R.Apply({Move::Brace}) && R.Explore(1));
        Run Copy;
        assert(Copy.Load(R.Save()) && Copy.Save()==R.Save());
        assert(Copy.Realm()==I+1 && Copy.Player().Line==Lines[J] && Copy.Player().Dye==N);
    }
    auto Bytes=R.Save();
    D.Region=3;
    assert(!D.Build(R,1));
    D.Region=0;
    D.Name="  ";
    assert(!D.Build(R,1) && Bytes==R.Save());
    assert(R.Start(Hero{},17) && R.Save().substr(0,3)=="SW1");
    const std::string Frozen="SW1 \"Ash\" 0 0 0 0 0 17 1\n8 2\n417447953";
    assert(R.Load(Frozen) && !R.Board().Wire && R.Save()==Frozen);
    assert(!R.Load("SW3") && R.Realm()==0);
}
