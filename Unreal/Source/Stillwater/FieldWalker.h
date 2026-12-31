#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FieldView.h"
#include "FieldWalker.generated.h"

UCLASS()
class STILLWATER_API AFieldWalker : public ACharacter
{
    GENERATED_BODY()
public:
    AFieldWalker();
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<class USpringArmComponent> Arm;
    Expedition::View Perspective;
};
