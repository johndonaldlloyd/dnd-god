#include "../Source/Stillwater/VillageProps.h"
#include <cassert>
#include <fstream>
#include <iterator>

int main(int argc,char** argv)
{
    using namespace VillageProps;
    Catalog Props;
    assert(!Props.Find("village.water.v1"));
    const std::string Start="village-props-v1 1\n";
    const std::string Row="village.water.v1 sample studio original-cleared 1\n";
    const std::string Mesh="cube 0 0 0 100 100 100 123\n";
    assert(Props.Load(Start+Row+Mesh));
    const auto* Original=Props.Find("village.water.v1");
    assert(Original && Original->front().RGB==123);
    for (const auto& Invalid:{
            std::string(Catalog::MaxBytes+1,' '),Start+Row,Start+Row+Mesh+std::string(1,'\0')+"\n",
            Start+Row+Mesh.substr(0,Mesh.size()-2),
            Start+Row+"cube 0 0 0 10 10 10 16777216\n",Start+Row+"sphere 1 0 0 100 1 1 123\n",
            Start+Row+"cube -2147483648 0 0 1 1 1 1\n",Start+Row+"../mesh 0 0 0 1 1 1 1\n",
            Start+"village.water.v1 sample studio private 1\n"+Mesh,
            "village-props-v2 1\n"+Row+Mesh,"village-props-v1 2\n"+Row+Mesh+Row+Mesh})
    {
        assert(!Props.Load(Invalid));
        assert(Props.Find("village.water.v1")==Original);
    }
    // The local runner passes the actual Node importer output, never a user file.
    assert(argc==2);
    std::ifstream File(argv[1],std::ios::binary);
    assert(File);
    const std::string Data{std::istreambuf_iterator<char>(File),std::istreambuf_iterator<char>()};
    assert(Props.Load(Data));
    const auto* Cask=Props.Find("village.water.v1");
    assert(Cask && Cask->size()==4 && Cask->front().Mesh=="cylinder" && Cask->back().RGB==0x128284);
    const auto* Canopy=Props.Find("village.canopy.v1");
    assert(Canopy && Canopy->size()==5 && Canopy->front().Size[2]==60);
    assert(!Props.Find("village.gate.v1") && !Props.Find("village.water.v2"));
}
