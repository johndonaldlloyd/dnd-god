#pragma once
#include "CoreMinimal.h"
#include "VillageMode.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "CrossingHost.h"
#include "LocalTheme.h"
#include "Narration.h"
#include "CrossingMode.generated.h"

UCLASS()
class STILLWATER_API ACrossingController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void PlayerTick(float DeltaTime) override;
    UFUNCTION(Server,Reliable) void SendOrder(int32 Version,int32 Action);
    UFUNCTION(Client,Reliable) void ReceiveBoard(int32 Version,const FString& Layout,const FString& Info,
        const TArray<FString>& Messages,const TArray<FString>& Places,const TArray<int32>& Links,int32 At,bool bLeader,
        int32 GuestLevel,bool bOffered,bool bHelping);
    UFUNCTION(Client,Reliable) void StampRoad(int32 Challenge);
    UFUNCTION(Client,Reliable) void ShowCreator(const TArray<FString>& Chapters,const FString& Notice);
    UFUNCTION(Client,Reliable) void EnterGame();
    UFUNCTION(Server,Reliable) void Launch(int32 Resume,const TArray<int32>& Picks,const FString& HeroName);
    Expedition::Draft Setup;
    Expedition::Theme LocalTheme;
    TArray<FString> Slots;
    FString Warning;
    int32 SelectedSlot=0;
    bool bInCreator=true;
    bool bEditingName=false;
    bool bWaiting=false;
    void CreatorInput();
    void SelectControl(int32 Code);
    int32 Ticket=0;
    int32 VersionSeen=-1;
    FString Cells,Caption;
    TArray<FString> StoryLines,Locations;
    TArray<int32> Roads;
    int32 CurrentSite=-1;
    bool bCanTravel=false;
    bool bMayHelp=false;
    bool bAidReady=false;
    FString RoadStatus;
    bool bShowBoard=false;
};

UCLASS()
class STILLWATER_API ACrossingHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    int32 Hover=-1;
private:
    UPROPERTY() TObjectPtr<class UTexture2D> Horizons;
    UPROPERTY() TObjectPtr<class UTexture2D> Portraits;
    UPROPERTY() TObjectPtr<class UTexture2D> PrivateWorld;
    UPROPERTY() TObjectPtr<class UTexture2D> PrivateHero;
    bool bTriedArt=false,bLoadedPrivate=false;
    void DrawJourney(const ACrossingController& PC);
    void DrawCreator(ACrossingController& PC);
};

UCLASS()
class STILLWATER_API ACrossingMode : public AVillageMode
{
    GENERATED_BODY()
public:
    ACrossingMode();
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void Tick(float Seconds) override;
    void StartFrom(ACrossingController* Sender,int32 Resume,const TArray<int32>& Picks,const FString& HeroName);
    void OrderFrom(ACrossingController* Sender,int32 Version,int32 Action);
private:
    TWeakObjectPtr<class AGrainStand> GrainStands[3];
    Expedition::Host Match;
    Expedition::Narration Storyteller;
    FString PendingCue;
    double CueStart=0,PollAfter=0;
    void CycleNarrator();
    void PollNarrator();
    void RequestCue();
    TArray<TWeakObjectPtr<ACrossingController>> Players;
    bool bReady=false;
    FString Slot,LastSaved;
    void Offer(const FString& Notice);
    bool StoreRun(const Expedition::Run& Run,bool Fresh);
    void Publish();
};
