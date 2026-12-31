#include "VillageMode.h"
#include "Route.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

AVillageMode::AVillageMode()
{
    DefaultPawnClass = ADefaultPawn::StaticClass();
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Cube = Block.Object;
    Sphere = Ball.Object;
}

void AVillageMode::StartPlay()
{
    Super::StartPlay();
    UWorld* Scene = GetWorld();
    if (!ensure(Cube && Sphere)) return;
    if (APlayerController* PC = Scene->GetFirstPlayerController())
    {
        if (APawn* Viewer = PC->GetPawn())
            Viewer->SetActorLocation(FVector(-1450, 0, 210));
        PC->SetControlRotation(FRotator(-5, 0, 0));
    }
    if (auto* Sun=Scene->SpawnActor<ADirectionalLight>(FVector(0,0,1500), FRotator(-48, 35, 0)))
        Sun->SetReplicates(true);
    auto Place = [Scene](UStaticMesh* Mesh, FVector Position, FVector Size)
    {
        auto* Piece = Scene->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator);
        if (!Piece) return;
        auto* Shape = Piece->GetStaticMeshComponent();
        Shape->SetMobility(EComponentMobility::Movable);
        Shape->SetStaticMesh(Mesh);
        Piece->SetReplicates(true);
        Shape->SetIsReplicated(true);
        Piece->SetActorScale3D(Size / 100.0);
    };
    Place(Cube, {2250,0,-50}, {9000,3600,100});
    const auto& Plan = StillwaterRoute::Demo;
    for (int Town = 0; Town < 2; ++Town)
    {
        const auto Stop = Plan.Stops[Town];
        for (int Row = 0; Row < Stop.HousesPerSide; ++Row)
        {
            const double X = Stop.Center + (Row - (Stop.HousesPerSide-1)*0.5)*900;
            for (double Y : {-700.0, 700.0})
            {
                Place(Cube, {X,Y,175}, {630,650,350});
                Place(Cube, {X,Y,375}, {700,720,50});
                Place(Cube, {X+180,Y,455}, {75,75,110});
            }
        }
        const auto Look = Plan.Guide(Town);
        const double G = Stop.Center - 350;
        const double Width = Look.HatWidth;
        Place(Cube, {G,95,65}, {45,65,130});
        Place(Look.Face == 0 ? Sphere.Get() : Cube.Get(), {G,95,155}, {52,52,52});
        Place(Cube, {G,95,182}, {Width,Width,8});
        Place(Cube, {G,95,199}, {42,42,28});
    }
}
