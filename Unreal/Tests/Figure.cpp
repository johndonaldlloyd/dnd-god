#include "../Source/Stillwater/Figure.h"
#include "../Source/Stillwater/CampaignDraft.h"
#include <cassert>
using namespace Expedition;
int main()
{
    for(int N=1;N<=1536;++N)
    {
        auto F=Figure::Decode(N);
        assert(F.Code()==N && F.Parts().size()>=20);
        for (auto Part:F.Parts())
            assert(Part.W>0 && Part.D>0 && Part.H>0 && F.Color(Part.Surface));
    }
    Draft D;
    D.Screen=Page::Review;
    D.Jaw=3; D.Hair=2; D.Dye=1; D.Line=1;
    Run A,B;
    assert(D.Build(A,17) && B.Load(A.Save()));
    assert(B.Player().Face==11 && Figure::From(A.Player()).Code()==Figure::From(B.Player()).Code());
    D.Jaw=4;
    assert(!D.Build(A,17));
}
