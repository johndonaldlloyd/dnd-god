#pragma once
#include <string>
#include <cstdint>

namespace StillwaterValley
{
    enum class Order : char { Rest='.', Restore='r', Divert='d', Share='s', Haul='h', Deliver='g' };
    enum class Result { Applied, Stale, OutOfReach, NoChange, MissingStock, Invalid, JournalFull };
    struct Town
    {
        int Water = 4;
        int ShortageDays = 0;
        int Price() const { return Water==0 ? 6 : Water<3 ? 4 : 2; }
        bool Trading() const { return Water>=3; }
    };
    // A dated observation is distinct from the current state of the works.
    // A negative day means this worker has no source for the claim.
    struct GateAccount
    {
        int FlowDay=-1, RepairDay=-1;
        bool Sharing=false;
    };

    // One writer per valley. Travel and looking around never advance the clock.
    class Valley
    {
        std::string History;
        GateAccount SeenAtGate, HeardAtMarket;
        int SeenDelivery=-1, HeardDelivery=-1;
        static constexpr int Limit = 50000;
        static std::uint32_t Checksum(const std::string& Data)
        {
            std::uint32_t Value=2166136261u;
            for (unsigned char Byte : Data) Value=(Value ^ Byte)*16777619u;
            return Value;
        }
        void Dawn()
        {
            ++Day;
            for (int I=0; I<2; ++I) Towns[I]=AtDawn(I);
            // Couriers visit open destinations at dawn. A delayed report
            // carries the latest observation per topic, never a live view.
            if (Towns[1].Trading()) HeardAtMarket=SeenAtGate;
            if (Towns[0].Trading()) HeardDelivery=SeenDelivery;
        }
    public:
        Town Towns[2];
        int Day=0;
        bool Repaired=false, Diverted=true, Carrying=false;
        // Inspection and actual settlement use the same consumption and spill rules.
        Town AtDawn(int Index) const
        {
            Town Place=Towns[Index];
            const int Flow=Repaired ? 4 : 3;
            const int Lower=Diverted ? 0 : 2;
            const int Available=Place.Water+(Index==0 ? Flow-Lower : Lower);
            if (Available<2) ++Place.ShortageDays;
            Place.Water=Available<2 ? 0 : Available-2;
            if (Place.Water>8) Place.Water=8;
            return Place;
        }
        const GateAccount& GateWitness() const { return SeenAtGate; }
        const GateAccount& GateReport() const { return HeardAtMarket; }
        int DeliveryWitness() const { return SeenDelivery; }
        int DeliveryReport() const { return HeardDelivery; }
        int Revision() const { return static_cast<int>(History.size()); }
        static constexpr int MaxBytes = Limit+32;
        bool IsSuccessorOf(const Valley& Previous) const
        {
            return Revision()==Previous.Revision()+1 &&
                History.compare(0,Previous.History.size(),Previous.History)==0;
        }
        Result Apply(Order Action, int At, int Expected)
        {
            if (Expected!=Revision()) return Result::Stale;
            if (Revision()>=Limit) return Result::JournalFull;
            if (Action!=Order::Rest && At!=(Action==Order::Deliver ? 1 : 0)) return Result::OutOfReach;
            switch(Action)
            {
                case Order::Rest: Dawn(); break;
                case Order::Restore:
                    if (Repaired) return Result::NoChange;
                    if (Towns[0].Water<2) return Result::MissingStock;
                    Towns[0].Water-=2;
                    Repaired=true;
                    SeenAtGate.RepairDay=Day;
                    break;
                case Order::Share:
                case Order::Divert:
                    if (Diverted==(Action==Order::Divert)) return Result::NoChange;
                    Diverted=!Diverted;
                    SeenAtGate.FlowDay=Day;
                    SeenAtGate.Sharing=!Diverted;
                    break;
                case Order::Haul:
                    if (Carrying) return Result::NoChange;
                    if (Towns[0].Water<2) return Result::MissingStock;
                    Towns[0].Water-=2;
                    Carrying=true;
                    break;
                case Order::Deliver:
                    if (!Carrying || Towns[1].Water>6) return Result::MissingStock;
                    // The clerk is away when the stall is closed. A delivery
                    // that reopens it cannot retroactively gain a witness.
                    if (Towns[1].Trading()) SeenDelivery=Day;
                    Towns[1].Water+=2;
                    Carrying=false;
                    break;
                default: return Result::Invalid;
            }
            History.push_back(static_cast<char>(Action));
            return Result::Applied;
        }
        // Corruption check only. The server must never trust a client-supplied journal.
        std::string Save() const
        {
            const auto Body=std::string("valley-v1:")+History;
            return Body+"#"+std::to_string(Checksum(Body));
        }
        bool Load(const std::string& Data)
        {
            const std::string Prefix="valley-v1:";
            if (Data.size()>MaxBytes || Data.compare(0,Prefix.size(),Prefix)!=0) return false;
            const auto End=Data.find('#');
            if (End==std::string::npos || End-Prefix.size()>Limit) return false;
            if (Data.substr(End+1)!=std::to_string(Checksum(Data.substr(0,End)))) return false;
            Valley Candidate;
            for(auto I=Prefix.size(); I<End; ++I)
            {
                const auto Action=static_cast<Order>(Data[I]);
                if(Candidate.Apply(Action,Action==Order::Deliver ? 1 : 0,Candidate.Revision())!=Result::Applied)
                    return false;
            }
            *this=Candidate;
            return true;
        }
    };
}
