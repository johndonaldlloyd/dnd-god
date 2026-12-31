#include "FieldWalker.h"
#include "CrossingMode.h"
#include "Figure.h"
#include "Net/UnrealNetwork.h"
#include "Materials/MaterialInstanceDynamic.h"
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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Point(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Rod(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Shapes={Block.Object,Ball.Object,Point.Object,Rod.Object};
    Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("ViewArm"));
    Arm->SetupAttachment(GetRootComponent());
    Arm->SetUsingAbsoluteRotation(true);
    Arm->TargetOffset=FVector(0,0,60);
    auto* Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Lens->SetupAttachment(Arm,USpringArmComponent::SocketName);
}

void AFieldWalker::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AFieldWalker,FigureCode);
}

void AFieldWalker::Dress(int32 Code)
{
    if (!HasAuthority() || FigureCode==Code) return;
    FigureCode=Code;
    RebuildFigure();
    ForceNetUpdate();
}

void AFieldWalker::RebuildFigure()
{
    for (auto& Part:Pieces) if (Part) Part->DestroyComponent();
    Pieces.Reset();
    if (!FigureCode || GetNetMode()==NM_DedicatedServer) return;
    const auto Model=Expedition::Figure::Decode(FigureCode);
    TMap<uint32,UMaterialInstanceDynamic*> Materials;
    Parts=Model.Parts();
    for (const auto& Part:Parts)
    {
        auto* MeshPart=NewObject<UStaticMeshComponent>(this);
        MeshPart->SetupAttachment(GetRootComponent());
        MeshPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        MeshPart->SetStaticMesh(Shapes[int32(Part.Shape)]);
        MeshPart->SetRelativeLocation(FVector(Part.X,Part.Y,Part.Z));
        MeshPart->SetRelativeRotation(FRotator(Part.Pitch,0,Part.Roll));
        MeshPart->SetRelativeScale3D(FVector(Part.W,Part.D,Part.H)/100.0);
        MeshPart->RegisterComponent();
        const uint32 RGB=Model.Color(Part.Surface);
        auto*& Mat=Materials.FindOrAdd(RGB);
        if (!Mat)
        {
            Mat=MeshPart->CreateDynamicMaterialInstance(0);
            if (Mat) Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
                FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255)));
        }
        if (Mat) MeshPart->SetMaterial(0,Mat);
        Pieces.Add(MeshPart);
    }
}

void AFieldWalker::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Speed=static_cast<float>(GetVelocity().Size2D());
    if (Pieces.Num() && (Speed>1 || Stride!=0))
    {
        Stride=Speed>1 ? FMath::Fmod(Stride+DeltaSeconds*Speed*.026f,2.f*UE_PI) : 0;
        const float Angle=FMath::Sin(Stride)*FMath::Min(Speed*.055f,24.f);
        for (int32 I=0;I<Pieces.Num();++I)
        {
            const auto& P=Parts[I];
            if (!P.Swing) continue;
            const FVector Pivot(0,P.Y,P.Joint);
            const FRotator Arc(Angle*P.Swing,0,0);
            Pieces[I]->SetRelativeLocationAndRotation(Pivot+Arc.RotateVector(FVector(P.X,P.Y,P.Z)-Pivot),
                FRotator(Arc.Pitch+P.Pitch,0,P.Roll));
        }
    }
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
