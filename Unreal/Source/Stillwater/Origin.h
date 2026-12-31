#pragma once
#include "Tactics.h"
#include <string>
namespace Expedition
{
    enum class Kin { Human, Elf, Dwarf, Infernal };
    enum class Calling { Vanguard, Scout, Warden };
    enum class Past { Courier, Miner, Keeper, Outlaw };
    struct Hero
    {
        std::string Name="Ash";
        Kin Line=Kin::Human;
        Calling Role=Calling::Vanguard;
        Past History=Past::Courier;
        int Face=0, Dye=0;
        bool Valid() const
        {
            return !Name.empty() && Name.size()<=32 &&
                Name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz -'")==std::string::npos &&
                Name.find_first_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz")!=std::string::npos &&
                Line>=Kin::Human && Line<=Kin::Infernal && Role>=Calling::Vanguard && Role<=Calling::Warden &&
                History>=Past::Courier && History<=Past::Outlaw && Face>=0 && Face<16 && Dye>=0 && Dye<8;
        }
        bool Create(Crossing& Battle,std::uint32_t Seed) const
        {
            if (!Valid()) return false;
            Battle=Crossing{};
            Battle.Gate=Battle.Wire=true;
            Battle.Units[0].Hp+=2*(Line==Kin::Dwarf)+3*(Role==Calling::Vanguard)+(History==Past::Miner);
            Battle.Units[0].Speed+=(Line==Kin::Elf)+2*(Role==Calling::Scout)+(History==Past::Courier);
            Battle.Units[1].Hp+=2*(Role==Calling::Warden)+(History==Past::Keeper);
            Battle.Begin(Seed);
            return true;
        }
    };
}
