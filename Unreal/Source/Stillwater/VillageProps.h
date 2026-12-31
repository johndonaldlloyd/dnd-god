#pragma once
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace VillageProps
{
    struct Part
    {
        std::string Mesh;
        int Center[3]{}, Size[3]{}, RGB=0;
    };

    // Coordinates are relative to the original 100-unit cube. No asset paths,
    // actor classes, collision settings or gameplay data cross this boundary.
    class Catalog
    {
        std::map<std::string,std::vector<Part>> Entries;

        static bool Token(const std::string& Text)
        {
            return !Text.empty() && Text.size()<=64 && Text[0]!='-' && Text[0]!='_' &&
                Text.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")==std::string::npos;
        }

        static bool ReadPart(std::istream& Input, Part& P)
        {
            if (!(Input>>P.Mesh) || (P.Mesh!="cube" && P.Mesh!="cylinder" && P.Mesh!="sphere")) return false;
            for (int& Axis:P.Center) if (!(Input>>Axis) || Axis<-50 || Axis>50) return false;
            for (int I=0;I<3;++I)
            {
                const int Offset=P.Center[I];
                if (!(Input>>P.Size[I]) || P.Size[I]<1 ||
                    P.Size[I]>100-2*(Offset<0 ? -Offset : Offset)) return false;
            }
            return (Input>>P.RGB) && P.RGB>=0 && P.RGB<=0xffffff;
        }

    public:
        static constexpr int MaxBytes=4096;

        bool Load(const std::string& Data)
        {
            if (Data.empty() || Data.size()>MaxBytes || Data.back()!='\n') return false;
            std::istringstream Input(Data);
            std::string Header;
            int Count=0;
            if (!(Input>>Header>>Count) || Header!="village-props-v1" || Count<1 || Count>3) return false;
            Catalog Candidate;
            std::set<std::string> Ids;
            for (int I=0;I<Count;++I)
            {
                std::string Recipe,Id,Source,License;
                int Pieces=0;
                if (!(Input>>Recipe>>Id>>Source>>License>>Pieces) || Pieces<1 || Pieces>8 ||
                    (Recipe!="village.water.v1" && Recipe!="village.canopy.v1" && Recipe!="village.gate.v1") ||
                    !Token(Id) || !Token(Source) || (License!="CC0" && License!="original-cleared") ||
                    !Ids.insert(Id).second || Candidate.Entries.count(Recipe)) return false;
                auto& Parts=Candidate.Entries[Recipe];
                Parts.resize(Pieces);
                for (Part& P:Parts) if (!ReadPart(Input,P)) return false;
            }
            Input>>std::ws;
            if (!Input.eof()) return false;
            Entries.swap(Candidate.Entries);
            return true;
        }

        const std::vector<Part>* Find(const std::string& Recipe) const
        {
            const auto It=Entries.find(Recipe);
            return It==Entries.end() ? nullptr : &It->second;
        }
    };
}
