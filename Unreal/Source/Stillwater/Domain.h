#pragma once
#include "Chronicle.h"
namespace Expedition
{
    struct Domain
    {
        int Treasury=18,Approval=60,Tax=1,Harvests=0,Income=0;
        int Partner=0,Envoy=0;
        bool Granary=false,Highway=false,Chartered=false,Open=false;
        bool Decide(int Key,const Chronicle& C)
        {
            if (Key==0) Tax=(Tax+1)%4;
            else if (Key==1 && Treasury>=8 && !Granary) { Granary=true; Treasury-=8; }
            else if (Key==2 && Treasury>=10 && !Highway) { Highway=true; Treasury-=10; }
            else if (Key==3 && Treasury>=5 && !Chartered) { Chartered=true; Treasury-=5; }
            else if ((Key==4 || Key==5) && !Partner && Approval>=50 && Treasury>=4 && C.Ruler[Key-3])
            {
                Partner=Key-3;
                Envoy=C.Ruler[Partner];
                Treasury-=4;
            }
            else return false;
            return true;
        }
        void Settle(const Chronicle& C,int Lands,int& Supply)
        {
            if (Partner && Envoy!=C.Ruler[Partner]) Envoy=Partner=0;
            ++Harvests;
            int Base=std::max(1,C.Living()/20)+Lands;
            Income=Tax*Base+(Highway?3:0)+(Partner?4:0);
            Treasury+=Approval<25 ? Income/2 : Income;
            Approval=std::clamp(Approval+4-4*Tax+3*int(Chartered)+2*int(Granary),0,100);
            Supply=std::min(20,Supply+int(Granary)*4+int(Highway)*2);
        }
        std::vector<std::string> Report(const std::string& Name) const
        {
            using std::to_string;
            return {"Seat of "+Name+"   Treasury "+to_string(Treasury)+"   Approval "+to_string(Approval)+"   Tax "+to_string(Tax),
                "1   Cycle tax 0-3    2   Granary (-8)    3   Highway (-10)    4   Charter (-5)",
                "5   Treaty B (-4)     6   Treaty C (-4)     7   Collect after 30 days     G   Return",
                std::string(Granary?"Granary   ":"")+(Highway?"Highway   ":"")+(Chartered?"Charter   ":"")+
                    (Partner ? std::string("Treaty with ")+char('A'+Partner) : "No treaty"),
                "Rulers sign for life. Approval below 25 halves revenue. Treaties need 50 approval.",
                "Collections "+to_string(Harvests)+"   Last gross "+to_string(Income)};
        }
    };
}
