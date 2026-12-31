#pragma once

namespace StillwaterRoute
{
    struct Look { int Face; int HatWidth; };
    struct Stop { int Center; int HousesPerSide; int GuideId; };
    struct World
    {
        Look Cast[2];
        Stop Stops[2];
        constexpr Look Guide(int Town) const { return Cast[Stops[Town].GuideId]; }
    };
    inline constexpr World Demo{{{0, 95}, {1, 55}}, {{0, 2, 0}, {4500, 3, 0}}};
}
