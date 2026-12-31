#pragma once
#include "Crossing.h"

namespace Expedition
{
    enum class Stance { Advance, Hold, Cautious };
    struct Intent { Move Action; int Target=2; };
    inline Intent Decide(const Crossing& C,Stance Plan)
    {
        const int Id=C.Turn();
        const auto& A=C.Units[Id];
        int Enemy=2;
        if (Id==2)
        {
            Enemy=-1;
            for (int I : {0,1})
                if (C.Units[I].Hp && (I || !C.Hidden()) &&
                    (Enemy<0 || Crossing::Range(A,C.Units[I])<Crossing::Range(A,C.Units[Enemy])))
                    Enemy=I;
            if (Enemy<0) return {Move::Brace};
        }
        const auto& B=C.Units[Enemy];
        if (Crossing::Range(A,B)==1) return {Move::Strike,Enemy};
        if (!C.Steps || Plan==Stance::Hold || (Plan==Stance::Cautious && A.Hp<=4))
            return {Move::Brace};
        // Breadth-first search through at most 15 tiles. Carry the first step of each route.
        struct Node { Unit Pos; Move First; };
        std::array<Node,15> Queue{};
        bool Seen[5][3]{};
        Queue[0]={A,Move::Wait};
        Seen[A.X][A.Y]=true;
        int Tail=1;
        for (int Head=0;Head<Tail;++Head)
        {
            for (Move Dir:{Move::East,Move::West,Move::North,Move::South})
            {
                auto Test=C;
                Test.Units[Id]=Queue[Head].Pos;
                if (!Test.Act(Dir)) continue;
                const auto& Dest=Test.Units[Id];
                if (Seen[Dest.X][Dest.Y] || Dest.Hp<A.Hp) continue;
                Seen[Dest.X][Dest.Y]=true;
                Move First=Head ? Queue[Head].First : Dir;
                if (Crossing::Range(Dest,B)==1) return {First};
                Queue[Tail++]={Dest,First};
            }
        }
        return {Move::Brace};
    }
}
