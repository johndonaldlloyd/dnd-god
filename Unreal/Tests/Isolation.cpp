#include "../Source/Stillwater/Route.h"
#include <array>
#include <cassert>

int main()
{
    std::array<StillwaterRoute::World, 1000> worlds;
    worlds.fill(StillwaterRoute::Demo);
    for (int i = 0; i < 1000; ++i)
        worlds[i].Cast[0] = {i % 2, 50 + i % 50};

    for (int changed = 0; changed < 1000; ++changed)
    {
        const auto original = worlds[changed].Cast[0];
        worlds[changed].Cast[0] = {1, 120};
        for (int i = 0; i < 1000; ++i)
        {
            for (int town = 0; town < 2; ++town)
            {
                const auto look = worlds[i].Guide(town);
                assert(look.Face == (changed == i ? 1 : i % 2));
                assert(look.HatWidth == (changed == i ? 120 : 50 + i % 50));
            }
        }
        worlds[changed].Cast[0] = original;
    }
}
