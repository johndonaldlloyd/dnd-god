#pragma once
#include "Origin.h"
#include <vector>
namespace Expedition
{
    enum class Form { Block, Ball, Cone, Rod };
    enum class Finish { Skin, Hair, Cloth, Steel, Leather, Brass, Eye };
    // Centimetres in capsule space. A signed swing group connects limbs to the stride.
    struct Part
    {
        Form Shape;
        Finish Surface;
        float X,Y,Z,W,D,H,Pitch=0,Roll=0;
        int Swing=0;
        float Joint=0;
    };
    struct Figure
    {
        int Family=0, Style=0, Tint=0, Kit=0;
        static Figure From(const Hero& H) { return {int(H.Line),H.Face,H.Dye,int(H.Role)}; }
        int Code() const { return 1+Family+4*Style+64*Tint+512*Kit; }
        static Figure Decode(int Value)
        {
            if (Value<1 || Value>1536) return {};
            --Value;
            return {Value%4,Value/4%16,Value/64%8,Value/512};
        }
        unsigned Color(Finish F) const
        {
            constexpr unsigned Dyes[]={0x128284,0xe19935,0xb63635,0xc3d6de,0x6e4689,0x61803b,0x573828,0x34558b};
            constexpr unsigned Skin[]={0xc18b69,0x865033,0x6c3f30,0xb83227};
            constexpr unsigned Hair[]={0x231820,0x663829,0xe7d5ba,0x332c28};
            switch (F)
            {
                case Finish::Skin: return Skin[Family];
                case Finish::Hair: return Hair[Style/4];
                case Finish::Cloth: return Dyes[Tint];
                case Finish::Steel: return 0x596b78;
                case Finish::Leather: return 0x472f25;
                case Finish::Brass: return 0xe1b256;
                default: return Family==3 ? 0xff8038 : 0x211822;
            }
        }
        std::vector<Part> Parts() const
        {
            using F=Finish;
            using S=Form;
            const bool Short=Family==2;
            const float Neck=Short ? 16.f : 47.f;
            const float Width=Short ? 54.f : 44.f;
            const float Jaw=22.f+2*(Style%4);
            std::vector<Part> P{
                {S::Ball,F::Cloth,0,0,Neck-30,32,Width,62},
                {S::Block,F::Leather,0,0,Neck-48,32,Width,9},
                {S::Block,F::Brass,17,0,Neck-48,3,10,7},
                {S::Block,F::Cloth,-16,0,Neck-42,5,Width,73,9},
                {S::Ball,F::Skin,0,0,Neck+10,26,Jaw,32},
                {S::Ball,F::Hair,-3,0,Neck+20,27,Jaw+1,17},
                {S::Ball,F::Brass,15,0,Neck-12,5,7,7}
            };
            for (int Side:{-1,1})
            {
                const float Y=Side*Width*.5f;
                P.push_back({S::Ball,F::Eye,12,Side*5.f,Neck+12,3,4,3});
                P.push_back({S::Ball,F::Steel,0,Y,Neck-13,22,18,21});
                P.push_back({S::Rod,F::Leather,0,Y,Neck-35,12,12,40,0,0,-Side});
                P.push_back({S::Ball,F::Skin,0,Y,Neck-55,13,13,14,0,0,-Side});
                P.push_back({S::Rod,F::Leather,0,Side*10.f,(Neck-136)/2,17,17,Neck+30,0,0,Side});
                P.push_back({S::Block,F::Steel,4,Side*10.f,-80,23,18,14,0,0,Side});
                if (Family==1) P.push_back({S::Cone,F::Skin,-2,Side*14.f,Neck+13,8,8,19,0,Side*53.f});
                if (Family==3) P.push_back({S::Cone,F::Hair,-4,Side*11.f,Neck+32,10,10,29,28,Side*23.f});
            }
            if (Short) P.push_back({S::Ball,F::Hair,10,0,Neck-4,17,25,32});
            if (Family==3) P.push_back({S::Rod,F::Skin,-27,0,Neck-68,5,5,51,47});
            if (Kit==0) P.push_back({S::Rod,F::Steel,0,-Width*.65f,Neck-50,46,46,7,0,90,1});
            if (Kit==1) P.push_back({S::Rod,F::Leather,-19,8,Neck-11,12,12,58,0,23});
            P.push_back({S::Rod,Kit==2 ? F::Brass : F::Steel,0,Width*.5f,Neck-34,5,5,Kit==2 ? 102.f : 61.f,0,0,-1});
            for (auto& Piece:P)
                if (Piece.Swing)
                    Piece.Joint=(Piece.Swing*Piece.Y>0 ? Neck-50 : Neck-13);
            return P;
        }
    };
}
