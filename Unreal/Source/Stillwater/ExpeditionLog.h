#pragma once
#include "Origin.h"
#include "BackgroundWorld.h"
#include <iomanip>
#include <sstream>
#include <vector>
namespace Expedition
{
    // Version one freezes the encounter, two districts and command semantics together.
    class Run
    {
        Hero Lead;
        std::uint32_t Seed=1;
        Crossing Fight;
        StillwaterPeople::BackgroundWorld Valley;
        std::vector<Intent> History;
        static std::uint32_t Stamp(const std::string& Bytes)
        {
            std::uint32_t Value=2166136261u;
            for (unsigned char B:Bytes) Value=(Value^B)*16777619u;
            return Value;
        }
        void Dawn()
        {
            const int Day=Valley.CompletedDay()+1;
            while (Valley.CompletedDay()<Day) Valley.Pump(Day,128);
        }
    public:
        bool Start(const Hero& Choice,std::uint32_t Random)
        {
            if (!Choice.Create(Fight,Random)) return false;
            Lead=Choice;
            Seed=Random;
            History.clear();
            Valley=StillwaterPeople::BackgroundWorld{};
            Valley.Enable(StillwaterPeople::Layer::Events);
            Valley.SetNeeds(1,{});
            Valley.SetNeeds(2,{0,1,0});
            Valley.SetMarket(1,{0,10,0,10});
            Valley.SetMarket(2,{25,0,0,10});
            Valley.Link(1,2,StillwaterPeople::Policy::Expansionist);
            Dawn();
            Dawn();
            return true;
        }
        const Crossing& Board() const { return Fight; }
        const Hero& Player() const { return Lead; }
        const StillwaterPeople::BackgroundWorld& World() const { return Valley; }
        int Revision() const { return static_cast<int>(History.size()); }
        bool Apply(Intent I)
        {
            if (Valley.CompletedDay()!=2 || History.size()>=4096 || I.Target<0 || I.Target>2 ||
                !Fight.Act(I.Action,I.Target)) return false;
            History.push_back(I);
            if (Fight.Over())
            {
                if (!Fight.Units[2].Hp) Valley.SetNeeds(2,{});
                Dawn();
            }
            return true;
        }
        std::string Save() const
        {
            std::ostringstream Out;
            Out<<"SW1 "<<std::quoted(Lead.Name)<<' '<<int(Lead.Line)<<' '<<int(Lead.Role)<<' '
               <<int(Lead.History)<<' '<<Lead.Face<<' '<<Lead.Dye<<' '<<Seed<<' '<<Revision()<<'\n';
            for (auto I:History) Out<<int(I.Action)<<' '<<I.Target<<'\n';
            const auto Body=Out.str();
            return Body+std::to_string(Stamp(Body));
        }
        bool Load(const std::string& Data)
        {
            if (Data.size()>32768) return false;
            const auto End=Data.rfind('\n');
            if (End==std::string::npos || Data.substr(End+1)!=std::to_string(Stamp(Data.substr(0,End+1)))) return false;
            std::istringstream In(Data);
            Hero H;
            int K,R,P,N;
            std::uint32_t Value;
            std::string Version;
            if (!(In>>Version>>std::quoted(H.Name)>>K>>R>>P>>H.Face>>H.Dye>>Value>>N)
                || Version!="SW1" || N<0 || N>4096) return false;
            H.Line=Kin(K);
            H.Role=Calling(R);
            H.History=Past(P);
            Run Candidate;
            if (!Candidate.Start(H,Value)) return false;
            for (int J=0;J<N;++J)
            {
                int Cmd,Target;
                if (!(In>>Cmd>>Target) || !Candidate.Apply({Move(Cmd),Target})) return false;
            }
            if (Candidate.Save()!=Data) return false;
            *this=std::move(Candidate);
            return true;
        }
    };
}
