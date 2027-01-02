#pragma once
#include "Route.h"
#include "Waterworks.h"
#include <array>

namespace StillwaterValley
{
    enum class Worker { Keeper, Clerk };
    struct Post
    {
        int X,Y;
        bool WithinEarshot(double Px,double Py,double Pz) const
        {
            const double Dx=Px-X, Dy=Py-Y, Dz=Pz-95;
            return Dx*Dx+Dy*Dy+Dz*Dz<=180*180;
        }
    };

    inline Post Station(const Valley& V, Worker Who)
    {
        const auto& Stops=StillwaterRoute::Demo.Stops;
        if (Who==Worker::Keeper) return {Stops[0].Center+410,90};
        // Sedge checks the eastern houses while the stall is shuttered.
        return V.Towns[1].Trading() ? Post{Stops[1].Center+220,-190}
                                    : Post{Stops[1].Center+900,-270};
    }

    using Conversation=std::array<std::string,4>;

    inline Conversation Listen(const Valley& V, Worker Who)
    {
        const bool Keeper=Who==Worker::Keeper;
        const auto& Gate=Keeper ? V.GateWitness() : V.GateReport();
        const int Delivery=Keeper ? V.DeliveryReport() : V.DeliveryWitness();
        Conversation Lines;
        if (Keeper)
        {
            Lines[0]="Pell  /  Headwater lock keeper";
            Lines[1]="I mind the gate. Raising it sends two measures downriver each dawn.";
            Lines[2]="The channel leaks. Two measures would seal the breach.";
            Lines[3]="Ask Sedge at Reedbank's stall, or by the east houses when it shuts.";
        }
        else
        {
            Lines[0]="Sedge  /  Reedbank tally clerk";
            Lines[1]="Pell tends the upstream gate. I get word on trading mornings.";
            Lines[2]="No word of repairs yet. I won't guess what's left in their store.";
            Lines[3]=V.Towns[1].Trading() ? "Three measures keep this stall open. I tally deliveries here."
                : "I check on the east houses when we're short. Leave water at the store.";
        }
        const std::string Source=Keeper ? "I saw " : "Pell sent word of ";
        if (Gate.FlowDay>=0)
            Lines[1]=Source+(Gate.Sharing ? "the gate raised" : "the gate lowered")+
                " on day "+std::to_string(Gate.FlowDay)+".";
        if (Gate.RepairDay>=0)
            Lines[2]=Source+"the breach sealed on day "+std::to_string(Gate.RepairDay)+".";
        if (Delivery>=0)
            Lines[3]=std::string(Keeper ? "Sedge counted" : "I counted")+
                " two measures delivered on day "+std::to_string(Delivery)+".";
        return Lines;
    }
}
