#pragma once
#include "Origin.h"
#include "Frontier.h"
#include <iomanip>
#include <sstream>
#include <vector>
namespace Expedition
{
    // Version one freezes the encounter, two districts and command semantics together.
    class Run
    {
        Hero Lead;
        int Region=0, Difficulty=1;
        std::uint32_t Seed=1;
        Crossing Fight;
        Journey Story;
        Homecoming Camp;
        Frontier Border;
        bool WithRoad=false;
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
        static constexpr int MaxSaveBytes=32768;
        int Realm() const { return Region; }
        int Risk() const { return Difficulty; }
        bool Start(const Hero& Choice,std::uint32_t Random,int WorldId=0,int RiskLevel=1,bool NewRoad=false)
        {
            if (WorldId<0 || WorldId>3 || RiskLevel<0 || RiskLevel>2) return false;
            if (!WorldId && (RiskLevel!=1 || Choice.Line==Kin::Infernal || Choice.History==Past::Outlaw))
                return false;
            if (NewRoad && !WorldId) return false;
            if (!Choice.Create(Fight,Random)) return false;
            WithRoad=NewRoad;
            Story=Journey{};
            Camp=Homecoming{};
            Border=Frontier{};
            if (WithRoad) Story.Map.Generate(Random,WorldId);
            Region=WorldId;
            Difficulty=RiskLevel;
            if (Region)
            {
                Fight.Units[2].Hp+=(Difficulty-1)*4;
                Fight.Units[0].Hp+=(Choice.Line==Kin::Infernal);
                Fight.Units[1].Hp+=(Choice.History==Past::Outlaw);
                if (Region==1) Fight.Wire=false;
                if (Region==2) Fight.Lit=false;
                if (Region==3) Fight.Integrity=3;
            }
            Lead=Choice;
            Seed=Random;
            History.clear();
            Valley=StillwaterPeople::BackgroundWorld({{100,101,102},6,3,{"Scout","Warden"},true});
            if (WithRoad)
            {
                auto* Cast=Valley.Commands();
                Cast->Add(1,3,{2,true,false});
                Cast->Name(1,"Miri");
                Cast->Add(2,2,{2,true,false});
                Cast->Name(2,"Finch");
            }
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
        const Journey& Road() const { return Story; }
        bool HasJourney() const { return WithRoad; }
        bool InCombat() const { return !WithRoad || Story.Step==Phase::Battle; }
        const Frontier& RegionWar() const { return Border; }
        const Homecoming& Return() const { return Camp; }
        bool Explore(int Choice)
        {
            if (WithRoad && Story.Finished())
            {
                if (Choice==26 || Border.Active())
                {
                    if (!Border.Act(Choice,Story.Map,Camp,Valley,Seed,Difficulty,int(Lead.Role))) return false;
                    while (Valley.CompletedDay()<Border.Day) Dawn();
                    return true;
                }
                if (Camp.Orders.size()>=128 || !Camp.Act(Choice,Valley)) return false;
                if (Choice==23 || Choice==25)
                {
                    Dawn();
                    Story.Map.Sites[0].Stores=int(Valley.Status(1).Store.Food);
                    Story.Map.Sites[8].Stores=int(Valley.Status(2).Store.Food);
                }
                return true;
            }
            if (!WithRoad || !Story.Take(Choice,Valley)) return false;
            if (Story.Finished()) { Dawn(); Story.Record(Valley); }
            return true;
        }
        const Crossing& Board() const { return Fight; }
        const Hero& Player() const { return Lead; }
        const StillwaterPeople::BackgroundWorld& World() const { return Valley; }
        int Revision() const { return static_cast<int>(History.size()+Story.Route.size()+Camp.Orders.size()+Border.Orders.size()); }
        bool Apply(Intent I)
        {
            if (!InCombat() || Valley.CompletedDay()!=2 || History.size()>=4096 || I.Target<0 || I.Target>2 ||
                !Fight.Act(I.Action,I.Target)) return false;
            History.push_back(I);
            if (Fight.Over())
            {
                if (!Fight.Units[2].Hp) Valley.SetNeeds(2,{});
                Dawn();
                if (WithRoad)
                {
                    Story.Step=Fight.Units[2].Hp ? Phase::Defeat : Phase::Victory;
                    Story.Record(Valley);
                }
            }
            return true;
        }
        std::string Save() const
        {
            std::ostringstream Out;
            if (WithRoad)
            {
                Out<<(Border.Active() ? "SW5 " : Camp.Orders.empty() ? "SW3 " : "SW4 ")<<Region<<' '<<Difficulty<<' '<<Story.Route.size()<<' ';
                for (int Entry:Story.Route) Out<<Entry<<' ';
            }
            else if (Region) Out<<"SW2 "<<Region<<' '<<Difficulty<<' ';
            else Out<<"SW1 ";
            Out<<std::quoted(Lead.Name)<<' '<<int(Lead.Line)<<' '<<int(Lead.Role)<<' '
               <<int(Lead.History)<<' '<<Lead.Face<<' '<<Lead.Dye<<' '<<Seed<<' '<<History.size()<<'\n';
            for (auto I:History) Out<<int(I.Action)<<' '<<I.Target<<'\n';
            if (!Camp.Orders.empty())
            {
                Out<<Camp.Orders.size();
                for (int Choice:Camp.Orders) Out<<' '<<Choice;
                Out<<'\n';
            }
            if (Border.Active())
            {
                Out<<Border.Orders.size();
                for (int I:Border.Orders) Out<<' '<<I;
                Out<<'\n';
            }
            const auto Body=Out.str();
            return Body+std::to_string(Stamp(Body));
        }
        bool Load(const std::string& Data)
        {
            if (Data.size()>MaxSaveBytes) return false;
            const auto End=Data.rfind('\n');
            if (End==std::string::npos || Data.substr(End+1)!=std::to_string(Stamp(Data.substr(0,End+1)))) return false;
            std::istringstream In(Data);
            Hero H;
            int K,R,P,N;
            std::uint32_t Value;
            std::string Version;
            int Id=0,RiskLevel=1;
            if (!(In>>Version)) return false;
            std::vector<int> Route;
            const bool Modern=Version=="SW3" || Version=="SW4" || Version=="SW5";
            if (Modern)
            {
                int Count;
                if (!(In>>Id>>RiskLevel>>Count) || Id<1 || Count<0 || Count>32) return false;
                Route.resize(Count);
                for (int& Entry:Route) if (!(In>>Entry)) return false;
            }
            else if (Version=="SW2")
            {
                if (!(In>>Id>>RiskLevel) || Id<1) return false;
            }
            else if (Version!="SW1") return false;
            if (!(In>>std::quoted(H.Name)>>K>>R>>P>>H.Face>>H.Dye>>Value>>N)
                || N<0 || N>4096) return false;
            H.Line=Kin(K);
            H.Role=Calling(R);
            H.History=Past(P);
            Run Candidate;
            if (!Candidate.Start(H,Value,Id,RiskLevel,Modern)) return false;
            for (int Entry:Route) if (!Candidate.Explore(Entry)) return false;
            for (int J=0;J<N;++J)
            {
                int Cmd,Target;
                if (!(In>>Cmd>>Target) || !Candidate.Apply({Move(Cmd),Target})) return false;
            }
            if (Version=="SW4" || Version=="SW5")
            {
                int Count,Choice;
                if (!Candidate.Story.Finished() || !(In>>Count) || Count<1 || Count>128) return false;
                for (int I=0;I<Count;++I)
                    if (!(In>>Choice) || !Candidate.Explore(Choice)) return false;
            }
            if (Version=="SW5")
            {
                int Count,Key;
                if (!(In>>Count) || Count<1 || Count>2048) return false;
                for(int I=0;I<Count;++I)
                    if (!(In>>Key) || (!I && Key!=26) || !Candidate.Explore(Key)) return false;
            }
            if (Candidate.Save()!=Data) return false;
            *this=std::move(Candidate);
            return true;
        }
    };
}
