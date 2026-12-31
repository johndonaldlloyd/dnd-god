#include "../Source/Stillwater/Reputation.h"
#include <cassert>
using namespace StillwaterReputation;
int main()
{
    Ledger Town, Other;
    const int Patrol=1, Medic=2, Captain=3, Visitor=4;
    const Observer Local{2,true,false}, Dissenter{2,false,true};
    assert(Town.Witness(10,Captain,Deed::ShowForce,{Patrol}));
    assert(Town.Witness(11,Captain,Deed::GiveQuarter,{Medic}));
    assert(!Town.Witness(11,Captain,Deed::GiveQuarter,{Patrol}));
    assert(Town.Respond(Patrol,Captain,{})==Reaction::Retreat);
    assert(Town.Respond(Patrol,Captain,{3})==Reaction::Watch);
    assert(Town.Respond(Patrol,Captain,Local)==Reaction::Hide);
    assert(Town.Respond(Medic,Captain,Local)==Reaction::SeekProtection);
    assert(!Town.Tell(Patrol,Medic,11,1));
    assert(Town.Tell(Medic,Patrol,11,1) && Town.Tell(Medic,Patrol,11,2));
    assert(Town.View(Patrol,Captain).Mercy==0);
    Town.Advance(1);
    assert(Town.Respond(Patrol,Captain,{})==Reaction::OfferTerms);
    assert(Town.Respond(Patrol,Visitor,{})==Reaction::Watch);
    assert(Other.Respond(Patrol,Captain,{})==Reaction::Watch);
    Town.Advance(2);
    assert(Town.View(Patrol,Captain).Mercy==1);
    assert(Town.Witness(12,Captain,Deed::KeepPromise,{Patrol}));
    assert(Town.Respond(Patrol,Captain,Dissenter)==Reaction::Volunteer);
    assert(Town.Witness(13,Captain,Deed::BreakTruce,{Patrol}));
    assert(Town.Respond(Patrol,Captain,Dissenter)==Reaction::Retreat);
    assert(Town.View(Patrol,Captain).Mercy==1);
}
