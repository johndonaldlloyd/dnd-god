#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VillageMode.generated.h"

UCLASS()
class STILLWATER_API AVillageMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AVillageMode();
    virtual void StartPlay() override;
private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;
    UPROPERTY()
    TObjectPtr<UStaticMesh> Sphere;
};
