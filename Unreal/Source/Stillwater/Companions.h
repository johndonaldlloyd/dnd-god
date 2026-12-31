#pragma once
#include "Homecoming.h"

namespace Expedition
{
    struct Companion
    {
        std::string Name,Goal;
        int Trust=0,Effort=0;
        bool Joined=false,Confided=false,Fulfilled=false;
        bool Loyal() const { return Joined && Trust>=2; }
        bool Advisor() const { return Confided && Loyal(); }
        std::string Card() const
        {
            if (!Joined) return Name+" stayed behind.";
            return Name+"   "+Goal+"   "+(Fulfilled ? "fulfilled" : std::to_string(Effort)+"/2")+
                "   Trust "+std::to_string(Trust)+(Loyal() ? "   Loyal" : "");
        }
    };
    struct Companions
    {
        Companion Miri{"Miri","Keep the peace"},Finch{"Finch","Hold the road"};
        int Bond=0;
        std::string Voice;
        void Meet(const StillwaterPeople::Population& People)
        {
            for(int Id:{1,2})
            {
                auto& C=Id==1 ? Miri : Finch;
                C.Joined=People.Get(Id).Commander==9;
                auto S=People.News.View(Id,9);
                C.Trust=S.Trust-S.Fear;
            }
            if (Miri.Joined && Finch.Joined) Bond=1;
        }
        static void Progress(Companion& C)
        {
            if (!C.Joined || C.Fulfilled) return;
            if (++C.Effort==2) { C.Fulfilled=true; ++C.Trust; }
        }
        bool Talk(int Key)
        {
            Companion& C=Key==3 ? Miri : Finch;
            if (!C.Joined || C.Confided) return false;
            C.Confided=true;
            ++C.Trust;
            Voice=Key==3 ? "Miri | My brother drove that wagon. Give him two quiet nights." :
                "Finch | Two guarded posts. Then I can take the reins without looking back.";
            return true;
        }
        void Night(bool Peace,bool Fortified,int Captures)
        {
            Voice.clear();
            if (Peace) Progress(Miri);
            if (Fortified) Progress(Finch);
            if (Miri.Joined && Finch.Joined)
            {
                if (Captures && !Fortified) Bond=std::max(-3,Bond-1);
                if (Peace || Fortified) Bond=std::min(5,Bond+1);
                if (Bond<0) Voice="Finch | Every lost flag means another family on the road. Miri won't hear it.";
            }
            if (Captures && Miri.Joined && !Fortified) Miri.Trust=std::max(-3,Miri.Trust-1);
            if (Fortified && Finch.Joined) Finch.Trust=std::min(6,Finch.Trust+1);
        }
    };
}
