#include "GrainStand.h"
#include "Granary.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AGrainStand::AGrainStand()
{
    bReplicates=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("StandRoot")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Layer=[this](FName Label,UStaticMesh* Mesh)
    {
        auto* Parts=CreateDefaultSubobject<UInstancedStaticMeshComponent>(Label);
        Parts->SetupAttachment(GetRootComponent());
        Parts->SetMobility(EComponentMobility::Movable);
        Parts->SetStaticMesh(Mesh);
        Parts->SetCanEverAffectNavigation(false);
        Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Parts;
    };
    Timber=Layer(TEXT("Rack"),Block.Object);
    Sacks=Layer(TEXT("Grain"),Ball.Object);
    WarningBoards=Layer(TEXT("Boards"),Block.Object);
}

void AGrainStand::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AGrainStand,Snapshot);
}

void AGrainStand::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode()==NM_DedicatedServer) return;
    auto Paint=[](UInstancedStaticMeshComponent* Parts,FColor Tint)
    {
        if (auto* Material=Parts->CreateDynamicMaterialInstance(0))
            Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Tint));
    };
    Paint(Timber,FColor(109,67,43));
    Paint(Sacks,FColor(223,183,108));
    Paint(WarningBoards,FColor(168,54,32));
    for (int Row=0;Row<5;++Row)
        Timber->AddInstance(FTransform(FRotator::ZeroRotator,FVector(0,0,18+34*Row),FVector(2.4,.72,.06)));
    for (int Side:{-1,1})
        Timber->AddInstance(FTransform(FRotator::ZeroRotator,FVector(Side*115,0,94),FVector(.11,.7,1.88)));
    Refresh();
}

void AGrainStand::Present(const Expedition::Granary& View,int32 Revision)
{
    if (!HasAuthority() || Snapshot.Revision==Revision) return;
    Snapshot.Revision=Revision;
    Snapshot.Stock=View.Stock;
    Snapshot.Scarce=View.Scarce;
    Snapshot.Plundered=View.Plundered;
    Snapshot.LeadAction=View.LeadAction;
    Snapshot.Title=UTF8_TO_TCHAR(View.Title.c_str());
    Snapshot.Notice=UTF8_TO_TCHAR(View.Notice.c_str());
    Refresh();
    ForceNetUpdate();
}

void AGrainStand::Refresh()
{
    if (GetNetMode()==NM_DedicatedServer || Snapshot.Revision<0) return;
    const int32 Units=FMath::Clamp(Snapshot.Stock,0,Expedition::Granary::Capacity);
    if (Shown!=Units)
    {
        Shown=Units;
        Sacks->ClearInstances();
        for (int32 I=0;I<Units;++I)
            Sacks->AddInstance(FTransform(FRotator::ZeroRotator,
                FVector(44*(I%5-2),0,34+34*(I/5)),FVector(.42,.61,.27)));
    }
    WarningBoards->ClearInstances();
    if (Snapshot.Scarce)
        WarningBoards->AddInstance(FTransform(FRotator::ZeroRotator,FVector(0,-40,95),FVector(2.4,.08,.18)));
    if (Snapshot.Plundered)
        for (double Pitch:{-32.,32.})
            WarningBoards->AddInstance(FTransform(FRotator(Pitch,0,0),FVector(0,-44,95),FVector(2.7,.09,.13)));
}

const AGrainStand* AGrainStand::Nearby(const APawn* Viewer)
{
    if (!Viewer) return nullptr;
    const FVector Here=Viewer->GetActorLocation();
    if (Expedition::Granary::Nearby(Here.X,Here.Y,Here.Z)<0) return nullptr;
    for (TActorIterator<AGrainStand> It(Viewer->GetWorld());It;++It)
        if (FVector::DistSquared(Here,It->GetActorLocation()+FVector(0,0,95))<=220.*220.)
            return *It;
    return nullptr;
}
