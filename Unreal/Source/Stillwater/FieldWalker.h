#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FieldView.h"
#include "Figure.h"
#include "FieldWalker.generated.h"

UCLASS()
class STILLWATER_API AFieldWalker : public ACharacter
{
    GENERATED_BODY()
public:
    AFieldWalker();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void Dress(int32 Code);
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<class USpringArmComponent> Arm;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY(ReplicatedUsing=RebuildFigure) int32 FigureCode=0;
    UFUNCTION() void RebuildFigure();
    std::vector<Expedition::Part> Parts;
    float Stride=0;
    Expedition::View Perspective;
};
