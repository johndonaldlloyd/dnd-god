#pragma once
#include "Vault.h"
#include "Forge.h"
#include "Director.h"
#include "Chronicle.h"
#include "Skirmish.h"
#include "Regiment.h"
#include "Domain.h"
#include "HeroBook.h"
#include "Satchel.h"
#include "Wilds.h"
#include "Embassy.h"
#include "StoryBoard.h"

namespace Expedition
{
    struct Frontier
    {
        std::vector<int> Orders;
        std::array<int,9> Owner{},Guard{};
        std::array<int,3> Supply{{4,4,4}};
        Companions Party;
        Vault Dungeon;
        Forge Gear;
        HeroBook Build;
        Satchel Pack;
        Wilds Land;
        Embassy Diplomacy;
        StoryBoard Jobs;
        enum class Panel { Closed, Menu, Character, Inventory, Explore, Social, Notices };
        Panel Page=Panel::Closed;
        bool Manage(int Key,const Atlas& Map)
        {
            if (Page==Panel::Explore && (Key!=10 || Land.Danger))
            {
                int Days=Land.Travel(Key,Build,Pack,Gear);
                if (!Days) return false;
                while (Days--) Advance(Map,false);
                return true;
            }
            if (Key==10) Page=Page==Panel::Menu ? Panel::Closed : Panel::Menu;
            else if (Page==Panel::Menu && Key==0) Page=Panel::Character;
            else if (Page==Panel::Menu && Key==1) Page=Panel::Inventory;
            else if (Page==Panel::Menu && Key==2) Page=Panel::Explore;
            else if (Page==Panel::Menu && Key==3) Page=Panel::Social;
            else if (Page==Panel::Menu && Key==4) Page=Panel::Notices;
            else if (Page==Panel::Notices) return Jobs.Choose(Key,Land,Dungeon,Gear,Build,Day);
            else if (Page==Panel::Social) return Diplomacy.Act(Key,Gear,Day,Truce);
            else if (Page==Panel::Inventory) return Pack.Choose(Key,Gear);
            else if (Page==Panel::Character) return Build.Choose(Key);
            else return false;
            return true;
        }
        Director Narrator;
        Chronicle Record;
        bool AtCourt=false;
        int Skips=0;
        Skirmish Duel;
        Regiment Army;
        Domain Estate;
        bool Founded=false;
        int Day=0,Truce=0,Changes=0,Last=-1;
        bool Active() const { return !Orders.empty(); }
        static bool Ready(const Homecoming& Camp)
        {
            return Camp.Task.Status==Commission::State::Done || Camp.Task.Status==Commission::State::Declined;
        }
        void Begin(const Atlas& Map,const StillwaterPeople::BackgroundWorld& W)
        {
            for (int I=0;I<9;++I)
            {
                Owner[I]=Map.Sites[I].Faction;
                Guard[I]=1+Map.Sites[I].Height/2;
            }
            Supply[0]+=int(W.Status(1).Store.Food/5);
            Supply[2]+=int(W.Metrics().Raids);
            Day=W.CompletedDay();
            Party.Meet(W.People());
        }
        // Rotate initiative. A banner can take at most one adjacent outpost a day.
        void Advance(const Atlas& Map,bool Fortified)
        {
            const int Previous=Changes;
            ++Day;
            Record.Tick();
            Last=-1;
            for (int N=0;N<3;++N)
            {
                const int F=(Day+N)%3;
                int Income=0,Target=-1,Best=-100;
                for (int I=0;I<9;++I)
                {
                    if (Owner[I]==F) { Income+=1+(Map.Sites[I].Stores>=5); continue; }
                    if (I%4==0 || Truce || Diplomacy.Friendly(F,Owner[I])) continue;
                    int Friends=0;
                    for (int J=0;J<9;++J) if (Owner[J]==F && Map.Linked(I,J)) ++Friends;
                    int Score=Friends*3+Map.Sites[I].Stores-Guard[I]*2;
                    if (Friends && Score>Best) { Target=I; Best=Score; }
                }
                Supply[F]=std::min(20,Supply[F]+Income);
                if (Target<0 || Supply[F]<4) continue;
                Supply[F]-=4;
                if (--Guard[Target]==0)
                {
                    Owner[Target]=F;
                    Guard[Target]=3;
                    ++Changes;
                    Last=Target;
                }
            }
            if (Founded && Record.Today%30==0)
                Estate.Settle(Record,int(std::count(Owner.begin(),Owner.end(),0)),Supply[0]);
            Party.Night(Truce>0,Fortified,Changes-Previous);
            if (Truce) --Truce;
        }
        bool Act(int Key,const Atlas& Map,const Homecoming& Camp,StillwaterPeople::BackgroundWorld& W,std::uint32_t Seed,int Risk,int Role)
        {
            if (Dungeon.Dead || !Duel.Life || Orders.size()>=2048) return false;
            const bool WasInside=Dungeon.Inside;
            const int Health=Dungeon.Hp,Flags=Changes,Clears=Dungeon.Wins,Retreats=Dungeon.Escapes;
            const int Upgrades=Gear.Blade+Gear.Mail;
            if (!Active())
            {
                if (Key!=26 || !Ready(Camp)) return false;
                Begin(Map,W);
                Pack.Find(0,1);
                Pack.Find(1,1);
                Land.Begin(Seed,Map.Climate);
                Jobs.Prepare(Seed);
                Record.Found(Seed);
                Build.Begin(Role,Camp.Task.Status==Commission::State::Done);
            }
            else if (Page!=Panel::Closed)
            {
                if (!Manage(Key,Map)) return false;
                if (Page==Panel::Explore) Jobs.Observe(Land);
            }
            else if (!AtCourt && !Dungeon.Inside && Key==11)
            {
                Page=Panel::Menu;
            }
            else if (Dungeon.Inside)
            {
                int Before=Dungeon.Clear;
                if (Key>=12 && Key<=14)
                {
                    if (!(Build.Spells&(1<<(Key-12))) || !Build.Mana) return false;
                    if (Key==12 && Dungeon.Hp<16) Dungeon.Hp=std::min(16,Dungeon.Hp+4);
                    else if (Key==13 && Dungeon.Mail<6) ++Dungeon.Mail;
                    else if (Key==14 && Dungeon.Blade<6) ++Dungeon.Blade;
                    else return false;
                    --Build.Mana;
                }
                else if (!Dungeon.Act(Key,Party,Supply[0])) return false;
                if (Before!=Dungeon.Clear && Dungeon.Room[Dungeon.Here]!=Vault::Kind::Spring)
                    Gear.Salvage(Dungeon.Here,Dungeon.Here==8);
                if (Dungeon.Wins>Clears)
                {
                    Build.Earn(200);
                    Pack.Find((Dungeon.Depth+1)%3,Dungeon.Depth%3==0?3:2);
                }
                Advance(Map,false);
            }
            else if (Estate.Open)
            {
                if (Key==10) Estate.Open=false;
                else if (Key==6)
                {
                    for(int I=0;I<30;++I) Advance(Map,false);
                }
                else if (!Estate.Decide(Key,Record)) return false;
            }
            else if (AtCourt && Key==3 && !Duel.Playing && !Army.InField)
            {
                Founded=true;
                Estate.Open=true;
            }
            else if (Army.InField)
            {
                if (!Army.Order(Key)) return false;
                if (!Army.InField)
                {
                    Advance(Map,false);
                    if (Army.Won)
                    {
                        Build.Earn(150);
                        Owner[Army.Target]=0;
                        Guard[Army.Target]=5;
                        Last=Army.Target;
                    }
                }
            }
            else if (AtCourt && !Duel.Playing && Key==2)
            {
                int Target=-1;
                for (int I=1;I<8;++I)
                    if (I!=4 && Owner[I]!=0 && !Diplomacy.Friendly(0,Owner[I]) && (Target<0 || Guard[I]<Guard[Target])) Target=I;
                if (Truce || !Army.Muster(Target,Supply[0],Party.Finch.Loyal())) return false;
            }
            else if (Duel.Playing)
            {
                if (!Duel.Act(Key,Gear.Blade,Gear.Mail)) return false;
                if (!Duel.Playing)
                {
                    Advance(Map,false);
                    if (!Duel.Foe) { Pack.Find(2,2); Gear.Salvage(1,false); Build.Earn(100); }
                }
            }
            else if (AtCourt && Key==1)
            {
                if (!Duel.Foe) return false;
                Duel.Playing=true;
                Duel.Escaped=false;
            }
            else if (Key==10) AtCourt=!AtCourt;
            else if (AtCourt)
            {
                if (Key!=0 || Skips>=80) return false;
                for(int I=0;I<Chronicle::Year;++I) Advance(Map,false);
                ++Skips;
            }
            else if (Key==5)
            {
                Build.Mana=Build.Capacity()+Pack.Boost(2);
                Dungeon.Blade=Gear.Blade+Build.Attack()+Pack.Boost(1);
                Dungeon.Mail=Gear.Mail+Build.Armor()+Pack.Boost(0);
                Pack.Wear();
                Dungeon.Open(Seed,Risk);
            }
            else if (Key>=6 && Key<=9)
            {
                if (!Gear.Act(Key)) return false;
            }
            else if (Key==3 || Key==4)
            {
                if (!Party.Talk(Key)) return false;
            }
            else
            {
                if (Key==1)
                {
                    int Cost=Party.Finch.Advisor() ? 1 : 2;
                    if (Supply[0]<Cost) return false;
                    int Weak=-1;
                    for (int I=1;I<8;++I)
                        if (Owner[I]==0 && Guard[I]<5 && (Weak<0 || Guard[I]<Guard[Weak])) Weak=I;
                    if (Weak<0) return false;
                    Supply[0]-=Cost;
                    Guard[Weak]+=2;
                }
                else if (Key==2)
                {
                    int Cost=Party.Miri.Advisor() ? 4 : 6;
                    if (Truce || Supply[0]<Cost) return false;
                    Supply[0]-=Cost;
                    Truce=3;
                }
                else if (Key!=0) return false;
                Advance(Map,Key==1);
            }
            SceneFacts Scene;
            Scene.Climate=Map.Climate;
            Scene.Underground=Dungeon.Inside;
            Scene.Dead=Dungeon.Dead || !Duel.Life;
            Scene.Lethal=Dungeon.Pending() && Dungeon.Hp<=Dungeon.Harm();
            Scene.Wounded=WasInside && Health>Dungeon.Hp;
            Scene.Won=Clears<Dungeon.Wins;
            Scene.Escaped=Retreats<Dungeon.Escapes;
            Scene.Lost=Changes>Flags;
            Scene.Rest=!Dungeon.Inside && !Scene.Lost;
            Scene.Quiet=Truce && Scene.Rest;
            Scene.Raided=W.Metrics().Raids>0;
            Scene.Miri=Party.Miri.Confided;
            Scene.Finch=Party.Finch.Confided;
            Scene.Confided=Page==Panel::Closed && !AtCourt && !WasInside && (Key==3 || Key==4);
            Scene.BetterGear=Upgrades<Gear.Blade+Gear.Mail;
            Narrator.Resolve(Scene);
            Orders.push_back(Key);
            return true;
        }
        std::vector<std::string> Describe(const Atlas& Map) const
        {
            using std::to_string;
            if (Page==Panel::Menu) return {"Adventure journal","1   Character    2   Pack    3   Wilds   4   Envoys   5   Jobs    G   Return to council"};
            if (Page==Panel::Notices) return Jobs.Report(Land,Dungeon,Gear);
            if (Page==Panel::Social) return Diplomacy.Report(Gear,Supply);
            if (Page==Panel::Explore) return Land.Report(Build,Gear);
            if (Page==Panel::Inventory) return Pack.Report(Gear);
            if (Page==Panel::Character) return Build.Report();
            if (Dungeon.Dead) return {"You fell in the vault. Your journey ends here.", "Last d20 "+to_string(Dungeon.Roll)+"   /   HP 0"};
            if (Dungeon.Inside)
            {
                auto Lines=Dungeon.Display(Party,Supply[0]);
                Lines.push_back(Gear.Summary());
                if (Build.Spells) Lines.push_back("F Mend   L Ward   R Flare   One mana per learned spell   Mana "+to_string(Build.Mana));
                return Lines;
            }
            if (!Duel.Life) return {"The ridge claimed your life. This campaign has ended."};
            if (Duel.Playing) return Duel.Report();
            if (Estate.Open) return Estate.Report(Map.Sites[0].Name);
            if (Army.InField)
            {
                auto Lines=Army.Report();
                Lines.push_back("Objective   "+Map.Sites[Army.Target].Name);
                return Lines;
            }
            if (AtCourt)
            {
                auto Lines=Record.Report();
                Lines.push_back("4   Govern the capital");
                Lines.push_back(Duel.Foe ? "2   Ridge duel (lethal)" : "Ridge secured. Two ore recovered.");
                Lines.push_back(std::string(Army.Won ? "Outpost captured" : "3   Muster (-3 supplies, no truce)")+
                    "    Troops "+std::to_string(Army.Soldiers)+"    Supplies "+std::to_string(Supply[0]));
                return Lines;
            }
            return {"Border council   /   Day "+to_string(Day)+"   /   Supplies "+to_string(Supply[0])+"   /   Truce "+to_string(Truce),
                std::string("A  ")+Map.Banner(0)+"     B  "+Map.Banner(1)+"     C  "+Map.Banner(2)+"     Number = guard",
                !Party.Voice.empty() ? Party.Voice : Last<0 ? "No flags changed at last light." : Map.Sites[Last].Name+" fell to the "+Map.Banner(Owner[Last])+".",
                "1   Wait     2   Fortify (-"+to_string(Party.Finch.Advisor()?1:2)+")     3   Truce (-"+to_string(Party.Miri.Advisor()?4:6)+")",
                "4   "+Party.Miri.Card(), "5   "+Party.Finch.Card()+"    Bond "+to_string(Party.Bond),
                "6 Vault   G Chronicle   T Journal    /    Cleared "+to_string(Dungeon.Wins)+"    Retreated "+to_string(Dungeon.Escapes),
                Gear.Summary(),
                "7   Blade   8   Mail   (2 ore + 1 gold, +1 each tier)     9   Sell "+to_string(Gear.Bid())+"    Q   Buy "+to_string(Gear.Price())};
        }
    };
}
