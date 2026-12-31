#include "FieldWalker.h"
#include "CrossingMode.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

AFieldWalker::AFieldWalker()
{
    PrimaryActorTick.bCanEverTick=true;
    bUseControllerRotationYaw=false;
    GetCharacterMovement()->bOrientRotationToMovement=true;
    auto* Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
    Body->SetupAttachment(GetRootComponent());
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Body->SetStaticMesh(Shape.Object);
    Body->SetRelativeScale3D(FVector(.6,.6,1.7));
    Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("ViewArm"));
    Arm->SetupAttachment(GetRootComponent());
    Arm->SetUsingAbsoluteRotation(true);
    Arm->TargetOffset=FVector(0,0,60);
    auto* Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Lens->SetupAttachment(Arm,USpringArmComponent::SocketName);
}

void AFieldWalker::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController()) return;
    if (const auto* Driver=Cast<ACrossingController>(PC); Driver && (Driver->bShowBoard || Driver->bInCreator)) return;
    if (PC->WasInputKeyJustPressed(EKeys::Tab)) Perspective.Tactical=!Perspective.Tactical;
    Perspective.Update(DeltaSeconds);
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    const FRotator Facing(0,PC->GetControlRotation().Yaw+DX*0.25,0);
    PC->SetControlRotation(Facing);
    Arm->SetWorldRotation(FRotator(Perspective.Pitch(),Facing.Yaw,0));
    Arm->TargetArmLength=Perspective.Distance();
    const float X=PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S);
    const float Y=PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A);
    const float Factor=Expedition::View::Scale(X,Y);
    AddMovementInput(Facing.Vector(),X*Factor);
    AddMovementInput(FRotationMatrix(Facing).GetUnitAxis(EAxis::Y),Y*Factor);
}
