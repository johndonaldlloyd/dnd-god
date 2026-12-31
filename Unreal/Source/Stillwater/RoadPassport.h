#pragma once
#include "Coop.h"
#include "Commission.h"
#include <string>

namespace Expedition
{
    // One stamped objective per climate and contract kind. Replaying a seed
    // or loading an older slot cannot create an additional stamp.
    class RoadPassport
    {
        unsigned Marks=0;
    public:
        static int Challenge(int Region,Need Job)
        {
            return Region>=1 && Region<=3 && Job>=Need::Restitution && Job<=Need::Patrol ?
                (Region-1)*4+int(Job)+1 : 0;
        }
        bool Credit(int Id)
        {
            if (Id<1 || Id>12 || (Marks&(1u<<(Id-1)))) return false;
            Marks|=1u<<(Id-1);
            return true;
        }
        std::string Save() const { return "ROAD1 "+std::to_string(Marks); }
        bool Load(const std::string& Data)
        {
            if (Data.size()<7 || Data.size()>10 || Data.substr(0,6)!="ROAD1 ") return false;
            unsigned Value=0;
            for (auto C:Data.substr(6))
            {
                if (C<'0' || C>'9') return false;
                Value=Value*10+(C-'0');
            }
            if (Value>=4096 || Data.substr(6)!=std::to_string(Value)) return false;
            Marks=Value;
            return true;
        }
        struct Benefits { int Level,Credits; bool Banner; int Survival; };
        Benefits Visit(int HomeLevel,int HostLevel) const
        {
            using namespace StillwaterCoop;
            Party P;
            P.Register(1,HostLevel);
            P.Register(2,HomeLevel);
            std::set<int> Goals;
            for(int I=1;I<=12;++I) if (Marks&(1u<<(I-1))) Goals.insert(I);
            P.Create(1,1,{2},Goals);
            P.Tutor(1,1,{Skill::Survival});
            auto Visitor=P.Join(2,1);
            for(int I:Goals)
            {
                P.Lesson(1,I,I,Skill::Survival);
                P.Practice(Visitor,I,Skill::Survival,{},1);
                P.Contribute(Visitor,I,Contribution::Rescue);
                P.Complete(1,I);
            }
            P.Equip(Visitor,{Skill::Survival});
            return {P.Level(Visitor),P.Home(2).Credits,P.BannerAvailable(Visitor),P.Bonus(Visitor,Skill::Survival)};
        }
    };
}
