#pragma once
#include <algorithm>
#include <cmath>

namespace Expedition
{
    struct View
    {
        bool Tactical=false;
        float Blend=0;
        void Update(float Seconds)
        {
            const float Step=std::clamp(Seconds,0.f,0.25f)*4;
            Blend=std::clamp(Blend+(Tactical ? Step : -Step),0.f,1.f);
        }
        float Distance() const { return 340+860*Blend; }
        float Pitch() const { return -14-50*Blend; }
        static float Scale(float X,float Y) { return 1.f/std::max(1.f,std::sqrt(X*X+Y*Y)); }
    };
}
