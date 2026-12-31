#pragma once
#include "CampaignDraft.h"
#include <sstream>
namespace Expedition
{
    // Local display data only. Never execute scripts or load paths from the file.
    struct Theme
    {
        std::array<std::string,6> Fields{};
        bool Active() const { return !Fields[0].empty(); }
        bool Read(const std::string& Data)
        {
            if (Data.size()>512) return false;
            std::istringstream Stream(Data);
            Theme Candidate;
            for (auto& Value:Candidate.Fields)
            {
                if (!std::getline(Stream,Value)) return false;
                if (!Value.empty() && Value.back()=='\r') Value.pop_back();
                if (Value.empty() || Value.size()>60) return false;
                for (unsigned char C:Value) if (C<32 || C>126) return false;
            }
            Hero Preset;
            Preset.Name=Candidate.Fields[1];
            if (!Preset.Valid() || Stream.peek()!=std::char_traits<char>::eof()) return false;
            Fields=Candidate.Fields;
            return true;
        }
        Pitch Desert() const
        {
            if (!Active()) return Pitches[1];
            return {Fields[0].c_str(),Fields[2].c_str(),Fields[3].c_str(),Fields[4].c_str(),Fields[5].c_str()};
        }
    };
}
