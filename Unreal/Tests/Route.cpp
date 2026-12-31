#include <initializer_list>
#include "../Source/Stillwater/Route.h"
#include <cassert>
int main()
{
    auto A = StillwaterRoute::Demo;
    auto B = A;
    assert(A.Stops[0].HousesPerSide != A.Stops[1].HousesPerSide);
    assert(A.Stops[0].GuideId == A.Stops[1].GuideId);
    A.Cast[0] = {1, 75};
    for (int i : {0, 1})
    {
        assert(A.Guide(i).Face == 1 && A.Guide(i).HatWidth == 75);
        assert(B.Guide(i).Face == 0 && B.Guide(i).HatWidth == 95);
    }
    B.Stops[1].GuideId = 1;
    assert(B.Guide(1).HatWidth == 55 && B.Guide(0).HatWidth == 95);
}
