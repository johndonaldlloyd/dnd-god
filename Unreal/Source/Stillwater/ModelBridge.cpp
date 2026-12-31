#include "CrossingMode.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"

namespace
{
    FString CueDirectory() { return FPaths::ProjectSavedDir()/TEXT("Narration"); }
}

void ACrossingMode::CycleNarrator()
{
    TArray<FString> Options;
    const FString Registry=CueDirectory()/TEXT("aliases.txt");
    auto& Files=IFileManager::Get();
    if (Files.FileSize(*Registry)>0 && Files.FileSize(*Registry)<=2048)
        FFileHelper::LoadFileToStringArray(Options,*Registry);
    const FString Current=UTF8_TO_TCHAR(Storyteller.Model.c_str());
    const int32 Next=Options.IndexOfByKey(Current)+1;
    if (Options.IsValidIndex(Next)) Storyteller.Switch(TCHAR_TO_UTF8(*Options[Next]));
    else Storyteller.Switch("");
    if (Options.IsEmpty() && Players.Num() && Players[0].IsValid())
        Players[0]->ClientMessage(TEXT("Offline director. Start the local narration bridge to enable models."));
}

void ACrossingMode::RequestCue()
{
    const auto& Run=Match.State();
    if (Storyteller.Revision==Run.Revision()) return;
    if (!PendingCue.IsEmpty())
    {
        IFileManager::Get().Delete(*(PendingCue+TEXT(".ask")));
        PendingCue.Reset();
    }
    const auto Request=Storyteller.Request(Run.RegionWar(),Run.Revision());
    if (Request.empty()) return;
    const FString Base=CueDirectory()/FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Temp=Base+TEXT(".tmp");
    if (FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Request.c_str()),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        && IFileManager::Get().Move(*(Base+TEXT(".ask")),*Temp,false))
    {
        PendingCue=Base;
        CueStart=FPlatformTime::Seconds();
        PollAfter=CueStart;
    }
}

void ACrossingMode::PollNarrator()
{
    const double Now=FPlatformTime::Seconds();
    if (Now<PollAfter) return;
    PollAfter=Now+.15;
    auto& Files=IFileManager::Get();
    const FString Reply=PendingCue+TEXT(".reply");
    if (Now-CueStart>10.)
    {
        Files.Delete(*(PendingCue+TEXT(".ask")));
        PendingCue.Reset();
        return;
    }
    if (!Files.FileExists(*Reply)) return;
    FString Choice;
    const bool Read=Files.FileSize(*Reply)>0 && Files.FileSize(*Reply)<=60 && FFileHelper::LoadFileToString(Choice,*Reply);
    Files.Delete(*Reply);
    PendingCue.Reset();
    if (Read && Storyteller.Accept(Storyteller.Ticket,Match.State().Revision(),TCHAR_TO_UTF8(*Choice))) Publish();
}
