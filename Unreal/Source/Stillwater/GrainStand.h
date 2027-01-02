#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrainStand.generated.h"

namespace Expedition { struct Granary; }
class UInstancedStaticMeshComponent;

USTRUCT()
struct FGrainDisplay
{
    GENERATED_BODY()
    UPROPERTY() int32 Revision=-1;
    UPROPERTY() int32 Stock=0;
    UPROPERTY() bool Scarce=false;
    UPROPERTY() bool Plundered=false;
    UPROPERTY() int32 LeadAction=0;
    UPROPERTY() FString Title;
    UPROPERTY() FString Notice;
};

// One host-owned display per settlement. Clients build the same decorative
// instances from a small snapshot, including on late join.
UCLASS()
class STILLWATER_API AGrainStand : public AActor
{
    GENERATED_BODY()
public:
    AGrainStand();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void Present(const Expedition::Granary& View,int32 Revision);
    const FGrainDisplay& Display() const { return Snapshot; }
    static const AGrainStand* Nearby(const APawn* Viewer);
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY(ReplicatedUsing=Refresh) FGrainDisplay Snapshot;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Timber;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Sacks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> WarningBoards;
    int32 Shown=-1;
    UFUNCTION() void Refresh();
};
