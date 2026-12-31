#pragma once
#include "ExpeditionLog.h"
namespace Expedition
{
    // Seat numbers are assigned by the trusted transport, never supplied by remote commands.
    class Host
    {
        Run Game;
        int Seats[2]{};
        int Generation=0;
        Stance Plan=Stance::Advance;
        int Owner(int Current) const
        {
            if (Current==2) return 0;
            if (Seats[Current]) return Seats[Current];
            return Game.Board().Units[1-Current].Hp ? 0 : Seats[1-Current];
        }
        void Settle()
        {
            for (int I=0;I<12 && Game.InCombat() && !Game.Board().Over();++I)
            {
                const int Current=Game.Board().Turn();
                if (Owner(Current)) break;
                if (!Seats[0] && !Seats[1]) break;
                if (!Game.Apply(Decide(Game.Board(),Current==1 ? Plan : Stance::Advance))) break;
            }
        }
    public:
        const Run& State() const { return Game; }
        bool Open(const Hero& H,std::uint32_t Seed)
        {
            if (Seats[0] || Seats[1]) return false;
            return Game.Start(H,Seed);
        }
        bool Restore(const std::string& Save)
        {
            return !Seats[0] && !Seats[1] && Game.Load(Save);
        }
        int Connect(int Seat,bool Defer=false)
        {
            if (Seat<0 || Seat>1 || Seats[Seat] || !Game.World().CompletedDay()) return 0;
            Seats[Seat]=++Generation;
            if (!Defer) Settle();
            return Seats[Seat];
        }
        void ResumeSeats() { Settle(); }
        void Disconnect(int Ticket)
        {
            for (int& Active:Seats)
                if (Ticket && Active==Ticket) { Active=0; Settle(); return; }
        }
        bool Travel(int Ticket,int Expected,int Choice)
        {
            return IsLead(Ticket) && Expected==Game.Revision() && Game.Explore(Choice);
        }
        bool Submit(int Ticket,int Expected,Move Cmd)
        {
            const int Active=Game.Board().Turn();
            if (!Ticket || Active>1 || Ticket!=Owner(Active) || Expected!=Game.Revision() ||
                !Game.Apply({Cmd,2})) return false;
            Settle();
            return true;
        }
        bool IsLead(int Ticket) const { return Ticket && Ticket==Seats[0]; }
        bool Controls(int Ticket) const
        {
            return Ticket && Game.InCombat() && !Game.Board().Over() && Ticket==Owner(Game.Board().Turn());
        }
        bool Choose(int Ticket,const Hero& Choice)
        {
            if (!IsLead(Ticket) || Game.Revision() || Game.Realm()) return false;
            return Game.Start(Choice,Game.Board().Seed);
        }
        bool Direct(int Ticket,Stance Choice)
        {
            if (!Ticket || Ticket!=Seats[0] || Choice<Stance::Advance || Choice>Stance::Cautious)
                return false;
            Plan=Choice;
            return true;
        }
    };
}
