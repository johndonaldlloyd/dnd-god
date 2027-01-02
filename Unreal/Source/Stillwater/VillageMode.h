#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ValleyJournal.h"
#include "Atlas.h"
#include "VillageMode.generated.h"

UCLASS()
class STILLWATER_API AVillageMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AVillageMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
protected:
    void BuildDistricts(const Expedition::Atlas& Layout);
private:
    StillwaterValley::Journal Saves;
    TArray<TWeakObjectPtr<AActor>> Stalls;
    TArray<TWeakObjectPtr<AActor>> Stores;
    TWeakObjectPtr<AActor> Gate;
    TWeakObjectPtr<AActor> Patch;
    bool Ready = false;
    void RefreshWaterworks();
    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;
    UPROPERTY()
    TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY()
    TObjectPtr<UStaticMesh> Cylinder;
};

