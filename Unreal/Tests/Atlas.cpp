#include "../Source/Stillwater/Atlas.h"
#include <cassert>
#include <set>
using namespace Expedition;
int main()
{
    Atlas A,B;
    assert(!A.Generate(5,0));
    std::set<int> Networks;
    for (int Seed=0;Seed<1000;++Seed) for (int Realm=1;Realm<=3;++Realm)
    {
        assert(A.Generate(Seed,Realm) && B.Generate(Seed,Realm));
        std::set<std::string> Names;
        int Reached=1;
        for (int I=0;I<9;++I)
        {
            const auto& S=A.Sites[I];
            assert((Reached&(1<<I)) && S.Name==B.Sites[I].Name && S.Roads==B.Sites[I].Roads);
            assert(Names.insert(S.Name).second && int(S.Ground)/3==Realm-1);
            assert(!A.Linked(I,I) && !A.Linked(I,9));
            Reached|=S.Roads;
            for (int J=0;J<9;++J)
            {
                assert(A.Linked(I,J)==A.Linked(J,I));
                if (A.Linked(I,J)) assert(A.Cost(I,J)>0 && A.Cost(I,J)<=2);
            }
        }
        Networks.insert(A.Sites[4].Roads);
    }
    assert(Networks.size()>3);
}
