#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace Expedition
{
    enum class Move { West, East, North, South, Strike, Brace, Wait, Unlock, Disarm, BreakGate, Shade };
    struct Unit
    {
        int X,Y,Hp,Speed;
        bool Guard=false;
    };
    struct Crossing
    {
        std::array<Unit,3> Units{{{0,1,12,4},{0,2,9,3},{4,1,16,2}}};
        std::array<int,3> Order{{0,1,2}};
        int Cursor=0, Steps=2, Round=1, LastRoll=0;
        std::uint32_t Seed=1;
        bool Gate=false, Wire=false, Lit=true;
        int Integrity=2;
        bool Hidden() const { return !Lit && Units[0].X==0; }
        int Turn() const { return Order[Cursor]; }
        bool Over() const { return !Units[2].Hp || (!Units[0].Hp && !Units[1].Hp); }
        static int Range(const Unit& A,const Unit& B)
        {
            return std::abs(A.X-B.X)+std::abs(A.Y-B.Y);
        }
        void Begin(std::uint32_t Value)
        {
            Seed=Value;
            std::stable_sort(Order.begin(),Order.end(),[this](int A,int B){
                return Units[A].Speed>Units[B].Speed;
            });
        }
        void Next()
        {
            if (Over()) return;
            do
            {
                Cursor=(Cursor+1)%3;
                if (!Cursor) ++Round;
            } while (!Units[Turn()].Hp);
            Steps=2;
            Units[Turn()].Guard=false;
        }
        bool Act(Move Cmd,int Target=2)
        {
            if (Over()) return false;
            auto& A=Units[Turn()];
            if (Cmd>=Move::West && Cmd<=Move::South)
            {
                if (!Steps) return false;
                auto B=A;
                B.X+=(Cmd==Move::East)-(Cmd==Move::West);
                B.Y+=(Cmd==Move::South)-(Cmd==Move::North);
                if (B.X<0 || B.X>4 || B.Y<0 || B.Y>2) return false;
                for (const auto& U:Units) if (U.Hp && Range(B,U)==0) return false;
                if (Gate && B.X==2 && B.Y==1) return false;
                A=B;
                --Steps;
                if (Wire && B.X==1 && B.Y==1)
                {
                    Wire=false;
                    A.Hp=std::max(0,A.Hp-5);
                    if (!A.Hp) Next();
                }
                return true;
            }
            if (Cmd==Move::Unlock || Cmd==Move::BreakGate)
            {
                if (!Gate || std::abs(A.X-2)+std::abs(A.Y-1)!=1) return false;
                if (Cmd==Move::Unlock) Gate=false;
                else if (--Integrity==0) Gate=false;
            }
            else if (Cmd==Move::Disarm)
            {
                if (!Wire || std::abs(A.X-1)+std::abs(A.Y-1)!=1) return false;
                Wire=false;
            }
            else if (Cmd==Move::Shade)
            {
                if (A.X || !Lit) return false;
                Lit=false;
            }
            else if (Cmd==Move::Strike)
            {
                if (Target<0 || Target>2 || (Target==2)==(Turn()==2)) return false;
                auto& B=Units[Target];
                if (!B.Hp || Range(A,B)>1 || (Target==0 && Hidden())) return false;
                if (Turn()==0) Lit=true;
                Seed=Seed*1664525u+1013904223u;
                LastRoll=1+int((Seed>>8)%20);
                if (LastRoll>=(B.Guard ? 14 : 7))
                    B.Hp=std::max(0,B.Hp-(LastRoll==20 ? 8 : 4));
            }
            else if (Cmd==Move::Brace) A.Guard=true;
            else if (Cmd!=Move::Wait) return false;
            Next();
            return true;
        }
    };
}
