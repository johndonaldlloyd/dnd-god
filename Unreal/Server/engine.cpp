#include "../Source/Stillwater/CampaignDraft.h"
#include "../Source/Stillwater/CrossingHost.h"
#include "../Source/Stillwater/RoadView.h"
#include "../Source/Stillwater/RoadPassport.h"
#include <iostream>
#include <iterator>

using namespace Expedition;
using namespace std;

// Only the trusted service speaks this protocol. Native saves never cross HTTP.
bool applyKey(Host& h,int ticket,char key)
{
    const auto& g=h.State();
    if (!g.RegionWar().Duel.Life || g.RegionWar().Dungeon.Dead) return false;
    if (key=='Y') return h.Assist(ticket,g.Revision());
    const string keys=g.InCombat() ? "ADWSXGEUTKL" : "123456789QGTFLRHNPZXVMAED_U";
    auto pos=keys.find(key);
    if (pos==string::npos || key=='_') return false;
    return g.InCombat() ? h.Submit(ticket,g.Revision(),Move(pos)) : h.Travel(ticket,g.Revision(),int(pos));
}

void strings(ostream& cout,const vector<string>& items)
{
    cout<<'[';
    bool first=true;
    for (const auto& s:items)
    {
        if (!first) cout<<',';
        first=false;
        cout<<'"';
        for (unsigned char c:s)
        {
            if (c=='"' || c=='\\') cout<<'\\';
            cout<<char(c<32 ? ' ' : c);
        }
        cout<<'"';
    }
    cout<<']';
}

int transition(istream& cin,ostream& cout)
{
    Host host;
    string mode,save;
    int paired=0,help=0,seat=0,plan=0;
    char key='-';
    if (!(cin>>mode)) return 2;
    if (mode=="passport")
    {
        int home,level,marks;
        RoadPassport book;
        if (!(cin>>home>>level>>marks) || home<1 || level<1 ||
            !book.Load("ROAD1 "+to_string(marks))) return 2;
        auto perks=book.Visit(home,level);
        cout<<"0\n"<<R"({"level":)"<<perks.Level<<R"(,"credits":)"<<perks.Credits
            <<R"(,"banner":)"<<perks.Banner<<R"(,"survival":)"<<perks.Survival<<'}';
        return 0;
    }
    if (mode=="new")
    {
        Draft d;
        d.Screen=Page::Review;
        uint32_t seed;
        Run game;
        if (!(cin>>seed>>d.Region>>d.Role>>d.Line>>d.Background>>d.Dye>>d.Risk>>d.Name)
            || !d.Build(game,seed)) return 2;
        save=game.Save();
    }
    else
    {
        if (mode=="tactics")
        {
            if (!(cin>>plan) || plan<0 || plan>2) return 2;
            mode="step";
        }
        if (mode!="step" || !(cin>>paired>>help>>seat>>key) || cin.get()!='\n') return 2;
        save.assign(istreambuf_iterator<char>(cin),{});
    }
    if (!host.Restore(save)) return 3;
    int lead=host.Connect(0,true), guest=paired ? host.Connect(1,true) : 0;
    if (!host.Direct(lead,Stance(plan))) return 2;
    host.ResumeSeats();
    const auto& g=host.State();
    if (help && !host.Assist(guest,g.Revision())) return 3;
    const int previous=g.Road().Position;
    int ticket=seat ? guest : lead;
    if (!ticket || (key!='-' && !applyKey(host,ticket,key))) return 2;
    const int award=help && key=='E' && g.Return().Task.Status==Commission::State::Done
        ? RoadPassport::Challenge(g.Realm(),g.Return().Task.Job) : 0;
    save=g.Save();
    RoadView v(g);
    string legal;
    for (char k:string("123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"))
    {
        Host trial=host;
        if (applyKey(trial,ticket,k)) legal+=k;
    }
    cout<<save.size()<<'\n'<<save<<R"({"legal":")"<<legal<<R"(","region":)"<<g.Realm()-1
        <<R"(,"arrived":)"<<int(previous!=g.Road().Position)<<R"(,"phase":)"<<int(g.Road().Step)
        <<R"(,"watches":)"<<g.Road().Watches<<R"(,"receipt":)"<<int(g.Road().Receipt)
        <<R"(,"award":)"<<award<<R"(,"level":)"<<g.RegionWar().Build.Level
        <<R"(,"hero":")"<<g.Player().Name<<R"(","day":)"<<g.World().CompletedDay()
        <<R"(,"help":)"<<int(host.Helping()!=0)<<R"(,"position":)"<<v.Position<<R"(,"nodes":)";
    strings(cout,v.Nodes);
    const auto& frontier=g.RegionWar();
    vector<string> items;
    for (const auto& item:frontier.Pack.Items) items.push_back(item.Label());
    cout<<R"(,"inventory":)";
    strings(cout,items);
    cout<<R"(,"panel":)"<<int(frontier.Page)<<R"(,"frontier":)"<<int(frontier.Active())
        <<R"(,"selected":)"<<frontier.Pack.Pick<<R"(,"coins":)"<<frontier.Gear.Coins
        <<R"(,"ore":)"<<frontier.Gear.Ore;
    vector<string> towns;
    for (const auto& site:g.Road().Map.Sites) towns.push_back(site.Name);
    cout<<R"(,"camp":)"<<g.Road().Position<<R"(,"towns":)";
    strings(cout,towns);
    cout<<R"(,"costs":[)";
    for(int i=0;i<9;++i) cout<<(i ? "," : "")<<g.Road().Map.Cost(g.Road().Position,i);
    cout<<']';
    cout<<R"(,"factions":[)";
    for(int i=0;i<9;++i) cout<<(i ? "," : "")<<g.Road().Map.Sites[i].Faction;
    cout<<']';
    cout<<R"(,"roads":[)";
    for (int i=0;i<9;++i) cout<<(i ? "," : "")<<g.Road().Map.Sites[i].Roads;
    cout<<']';
    cout<<R"(,"lines":)";
    strings(cout,v.Lines);
    if (g.InCombat())
    {
        const auto& b=g.Board();
        cout<<R"(,"turn":)"<<b.Turn()<<R"(,"steps":)"<<b.Steps<<R"(,"tiles":")";
        for(int i=0;i<15;++i)
        {
            char tile=i==7 && b.Gate ? '#' : i==6 && b.Wire ? '!' : '.';
            for(int j=0;j<3;++j)
            {
                const auto& u=b.Units[j];
                if (u.Hp && u.X+5*u.Y==i) tile="ABX"[j];
            }
            cout<<tile;
        }
        cout<<R"(","hp":[)"<<b.Units[0].Hp<<','<<b.Units[1].Hp<<','<<b.Units[2].Hp<<']';
    }
    cout<<'}';
    return 0;
}

int main()
{
    size_t size;
    while (cin>>size && cin.get()=='\n' && size<=4194304)
    {
        string frame(size,' ');
        if (!cin.read(frame.data(),size)) return 1;
        istringstream input(frame);
        ostringstream output;
        int status=transition(input,output);
        const string payload=output.str();
        cout<<status<<' '<<payload.size()<<'\n'<<payload<<flush;
    }
}
