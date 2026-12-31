#pragma once
#include "ExpeditionLog.h"
#include <array>
#include <string>

namespace Expedition
{
    enum class Page { Home, Settings, World, Ancestry, Background, Class, Appearance, Review };
    struct Pitch
    {
        const char* Title;
        const char* Hook;
        const char* Rule;
        const char* Base;
        const char* Team;
    };
    inline constexpr Pitch Pitches[]={
        {"Highvale","Recover the stolen harvest.","Scouts cleared the trap.","Old Watchtower","Miri and Fen"},
        {"Cinder March","Intercept the ash convoy.","Darkness hides the west bank.","Iron Caravan","Venn and Rook"},
        {"Frosthold","Break the winter blockade.","Gate takes three hits to break.","North Beacon","Kelda and Orr"}
    };
    inline constexpr const char* Names[]={"Sable","Kael","Orin"};
    inline constexpr Kin Lines[]={Kin::Elf,Kin::Infernal,Kin::Dwarf};
    inline constexpr Past Origins[]={Past::Courier,Past::Outlaw,Past::Keeper,Past::Miner};
    inline constexpr const char* LineLabels[]={"Elf","Infernal","Dwarf"};
    inline constexpr const char* OriginLabels[]={"Courier","Outlaw","Keeper","Miner"};
    inline constexpr const char* Roles[]={"Vanguard","Scout","Warden"};
    inline constexpr const char* Risks[]={"Story","Tactical","Brutal"};
    inline constexpr const char* Colors[]={"Teal","Amber","Crimson","Silver"};
    inline constexpr const char* Titles[]={"Stillwater","Campaign Settings","Choose a World","Ancestry",
        "Background","Class","Appearance","Review"};
    struct Draft
    {
        Page Screen=Page::Home;
        int Risk=1, Region=0, Line=0, Background=0, Role=1, Dye=0;
        std::string Name=Names[0];
        int Jaw=0, Hair=0;
        bool Personalized=false;
        bool Valid() const
        {
            return Jaw>=0 && Jaw<4 && Hair>=0 && Hair<4 && Region>=0 && Region<3 && Risk>=0 && Risk<3 && Line>=0 && Line<3 &&
                Background>=0 && Background<4 && Role>=0 && Role<3 && Dye>=0 && Dye<4;
        }
        bool Build(Run& Out,std::uint32_t Seed) const
        {
            if (Screen!=Page::Review || !Valid()) return false;
            Hero H{Name,Lines[Line],Calling(Role),Origins[Background],Jaw+4*Hair,Dye};
            return Out.Start(H,Seed,Region+1,Risk,true);
        }
        int Count() const
        {
            if (Screen==Page::Home) return 2;
            if (Screen==Page::Background || Screen==Page::Appearance) return 4;
            return Screen==Page::Review ? 0 : 3;
        }
        int Picked() const
        {
            switch (Screen)
            {
                case Page::Settings: return Risk;
                case Page::World: return Region;
                case Page::Ancestry: return Line;
                case Page::Background: return Background;
                case Page::Class: return Role;
                case Page::Appearance: return Dye;
                default: return 0;
            }
        }
        void Pick(int N)
        {
            if (N<0 || N>=Count()) return;
            switch (Screen)
            {
                case Page::Settings: Risk=N; break;
                case Page::World:
                    Region=N;
                    if (!Personalized)
                    {
                        Line=Background=Dye=N;
                        Name=Names[N];
                        Role=N==0 ? 1 : N==1 ? 0 : 2;
                    }
                    break;
                case Page::Ancestry: Line=N; Personalized=true; break;
                case Page::Background: Background=N; Personalized=true; break;
                case Page::Class: Role=N; Personalized=true; break;
                case Page::Appearance: Dye=N; Personalized=true; break;
                default: break;
            }
        }
        void Forward() { if (Screen<Page::Review) Screen=Page(int(Screen)+1); }
        void Back() { if (Screen>Page::Home) Screen=Page(int(Screen)-1); }
    };
}
