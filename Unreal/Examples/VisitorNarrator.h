#pragma once
#include "../Source/Stillwater/Narration.h"
#include <filesystem>
#include <fstream>
#include <thread>
#include <chrono>
#include <random>

// Optional synchronous terminal adapter for testing the same bridge without Unreal.
struct VisitorNarrator
{
    std::filesystem::path Folder="Saved/Narration";
    Expedition::Narration Channel;
    void Cycle()
    {
        std::ifstream In(Folder/"aliases.txt");
        std::string Alias;
        bool Next=Channel.Model.empty();
        while(std::getline(In,Alias))
        {
            if (Next) { Channel.Switch(Alias); return; }
            Next=Alias==Channel.Model;
        }
        Channel.Switch("");
    }
    void Present(const Expedition::Run& Game,Expedition::RoadView& View)
    {
        namespace fs=std::filesystem;
        std::string Request=Channel.Request(Game.RegionWar(),Game.Revision());
        if (!Request.empty())
        {
            std::random_device R;
            std::string Id;
            while(Id.size()<32) Id+="0123456789abcdef"[R()%16];
            auto Temp=Folder/(Id+".tmp"),Ask=Folder/(Id+".ask"),Reply=Folder/(Id+".reply");
            std::error_code Error;
            std::ofstream Out(Temp,std::ios::binary);
            Out<<Request;
            Out.close();
            if (!Out) return;
            fs::rename(Temp,Ask,Error);
            if (Error) return;
            for(int I=0;I<90;++I)
            {
                if (fs::exists(Reply,Error))
                {
                    std::ifstream In(Reply);
                    std::string Choice;
                    std::getline(In,Choice);
                    In.close();
                    if (fs::file_size(Reply,Error)==Choice.size() && Choice.size()<=60)
                        Channel.Accept(Channel.Ticket,Game.Revision(),Choice);
                    fs::remove(Reply,Error);
                    break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            fs::remove(Ask,Error);
        }
        if (!Channel.Line.empty() && !View.Lines.empty()) View.Lines.back()=Channel.Line;
    }
};
