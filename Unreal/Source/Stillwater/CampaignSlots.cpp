#include "CrossingMode.h"
#include "CampaignWrite.h"
#include "Engine/World.h"
#include "Misc/Guid.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    constexpr int32 SlotCount=9;
    FString SavePath(int32 Index)
    {
        return FPaths::ProjectSavedDir()/(Index==0 ? FString(TEXT("Crossing-v1.txt")) :
            FString::Printf(TEXT("Campaign-%02d.txt"),Index));
    }
    // SW1 through SW5 are canonical ASCII. String conversion can hide
    // trailing NULs or normalize encodings before the save conflict check.
    bool ReadBytes(const FString& Path,std::string& Bytes)
    {
        const int64 Size=IFileManager::Get().FileSize(*Path);
        TArray<uint8> Data;
        if (Size<=0 || Size>Expedition::Run::MaxSaveBytes ||
            !FFileHelper::LoadFileToArray(Data,*Path) || Data.Num()!=Size) return false;
        Bytes.assign(reinterpret_cast<const char*>(Data.GetData()),Data.Num());
        return true;
    }
    struct FCampaignWrite
    {
        const FString& Path;
        const FString Temp;
        bool KeepStage=false;
        bool Exists() const { return IFileManager::Get().FileExists(*Path); }
        bool Read(std::string& Bytes) const { return ReadBytes(Path,Bytes); }
        bool ReadStage(std::string& Bytes) const { return ReadBytes(Temp,Bytes); }
        bool Stage(const std::string& Bytes) const
        {
            return FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Bytes.c_str()),*Temp,
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
        bool Promote(bool Replace)
        {
            const bool Moved=IFileManager::Get().Move(*Path,*Temp,Replace);
            // On platforms where replacement removes the old destination
            // first, the verified stage may be the only surviving copy.
            KeepStage=!Moved && !Exists();
            return Moved;
        }
    };

    bool ReadRun(const FString& Path,std::string& Bytes,Expedition::Run& Out)
    {
        return ReadBytes(Path,Bytes) && Out.Load(Bytes);
    }
}

void ACrossingMode::Tick(float Seconds)
{
    if (bReady && !PendingCue.IsEmpty()) PollNarrator();
    // Keep valley hotkeys from acting while naming a hero or planning a turn.
    if (bReady && Players.Num() && Players[0].IsValid() && !Players[0]->bShowBoard)
        Super::Tick(Seconds);
    else AGameModeBase::Tick(Seconds);
}

void ACrossingMode::Offer(const FString& Notice)
{
    if (!Players.Num() || !Players[0].IsValid()) return;
    TArray<FString> Chapters;
    for (int32 I=0;I<=SlotCount;++I)
    {
        const FString Path=SavePath(I);
        if (!IFileManager::Get().FileExists(*Path)) { Chapters.Add(FString()); continue; }
        Expedition::Run Existing;
        std::string Data;
        if (!ReadRun(Path,Data,Existing)) { Chapters.Add(TEXT("Unreadable - preserved")); continue; }
        const char* Region=Existing.Realm() ? Expedition::Pitches[Existing.Realm()-1].Title : "Legacy";
        Chapters.Add(FString::Printf(TEXT("%s  /  %s  /  %d actions"),UTF8_TO_TCHAR(Existing.Player().Name.c_str()),
            UTF8_TO_TCHAR(Region),Existing.Revision()));
    }
    Players[0]->ShowCreator(Chapters,Notice);
}

bool ACrossingMode::StoreRun(const Expedition::Run& Run,bool Fresh)
{
    FCampaignWrite Disk{Slot,Slot+TEXT(".")+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".tmp")};
    const bool Saved=Expedition::StoreCampaign(Disk,Run,LastSaved,Fresh);
    // Only remove this attempt's staging file. Other sessions and old
    // recovery files may still be in the same directory.
    if (!Disk.KeepStage) IFileManager::Get().Delete(*Disk.Temp);
    else UE_LOG(LogTemp,Warning,TEXT("Campaign replacement failed. Preserving the verified .tmp file in Saved."));
    return Saved;
}

void ACrossingMode::StartFrom(ACrossingController* Sender,int32 Resume,const TArray<int32>& Picks,const FString& HeroName)
{
    if (bReady || !Players.Num() || Players[0].Get()!=Sender) return;
    Expedition::Run Chosen;
    if (Resume>=0 && Resume<=SlotCount)
    {
        Slot=SavePath(Resume);
        if (!ReadRun(Slot,LastSaved,Chosen)) { Offer(TEXT("Cannot read this slot. File preserved.")); return; }
    }
    else if (Resume==-1 && Picks.Num()==8 && HeroName.Len()<=32)
    {
        Expedition::Draft D;
        D.Screen=Expedition::Page::Review;
        D.Name=TCHAR_TO_UTF8(*HeroName);
        D.Region=Picks[0]; D.Line=Picks[1]; D.Background=Picks[2];
        D.Role=Picks[3]; D.Dye=Picks[4]; D.Risk=Picks[5]; D.Jaw=Picks[6]; D.Hair=Picks[7];
        if (!D.Build(Chosen,FMath::Rand())) { Offer(TEXT("Invalid character. Check name and choices.")); return; }
        int32 Free=1;
        while (Free<=SlotCount && IFileManager::Get().FileExists(*SavePath(Free))) ++Free;
        if (Free>SlotCount) { Offer(TEXT("All nine slots occupied. Back up a slot before starting.")); return; }
        Slot=SavePath(Free);
        if (!StoreRun(Chosen,true)) { Offer(TEXT("Save failed. Check the Saved directory.")); return; }
    }
    else { Offer(TEXT("Invalid campaign request.")); return; }
    if (!Match.Restore(Chosen.Save())) { Offer(TEXT("Could not restore encounter.")); return; }
    if (Chosen.HasJourney()) BuildDistricts(Chosen.Road().Map);
    bReady=true;
    for (int32 I=0;I<Players.Num();++I)
        if (auto* PC=Players[I].Get())
        {
            PC->Ticket=Match.Connect(I,true);
            PC->EnterGame();
        }
    ResumeParty();
    Publish();
}

void ACrossingController::Launch_Implementation(int32 Resume,const TArray<int32>& Picks,const FString& HeroName)
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<ACrossingMode>())
        Mode->StartFrom(this,Resume,Picks,HeroName);
}
