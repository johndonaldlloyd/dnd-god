#pragma once
#include "CoreMinimal.h"
#include "VillageMode.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "CrossingHost.h"
#include "CrossingMode.generated.h"

UCLASS()
class STILLWATER_API ACrossingController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void PlayerTick(float DeltaTime) override;
    UFUNCTION(Server,Reliable) void SendOrder(int32 Version,int32 Action);
    UFUNCTION(Client,Reliable) void ReceiveBoard(int32 Version,const FString& Layout,const FString& Info);
    int32 Ticket=0;
    int32 VersionSeen=-1;
    FString Cells,Caption;
    bool bShowBoard=false;
};

UCLASS()
class STILLWATER_API ACrossingHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class STILLWATER_API ACrossingMode : public AVillageMode
{
    GENERATED_BODY()
public:
    ACrossingMode();
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    void OrderFrom(ACrossingController* Sender,int32 Version,int32 Action);
private:
    Expedition::Host Match;
    TArray<TWeakObjectPtr<ACrossingController>> Players;
    bool bReady=false;
    FString Slot;
    void Publish();
};
