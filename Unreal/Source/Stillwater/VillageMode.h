#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Waterworks.h"
#include "VillageMode.generated.h"

UCLASS()
class STILLWATER_API AVillageMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AVillageMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    StillwaterValley::Valley Valley;
    TArray<TWeakObjectPtr<AActor>> Stalls;
    TArray<TWeakObjectPtr<AActor>> Stores;
    bool Ready = false;
    bool Recovery = false;
    void RefreshMarket();
    void LoadValley();
    bool CommitValley(const StillwaterValley::Valley& Next);
    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;
    UPROPERTY()
    TObjectPtr<UStaticMesh> Sphere;
};
