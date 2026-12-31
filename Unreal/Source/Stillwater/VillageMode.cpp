#include "VillageMode.h"
#include "Route.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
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
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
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
    Scene->SpawnActor<ADirectionalLight>(FVector(0,0,1500), FRotator(-48, 35, 0));
    auto Place = [Scene](UStaticMesh* Mesh, FVector Position, FVector Size) -> AActor*
    {
        auto* Piece = Scene->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator);
        if (!Piece) return nullptr;
        auto* Shape = Piece->GetStaticMeshComponent();
        Shape->SetMobility(EComponentMobility::Movable);
        Shape->SetStaticMesh(Mesh);
        Piece->SetActorScale3D(Size / 100.0);
        return Piece;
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

    if (GetNetMode()!=NM_Standalone) return;
    LoadValley();
    for (const auto& Stop : Plan.Stops)
    {
        const double X=Stop.Center;
        Stalls.Add(TWeakObjectPtr<AActor>(Place(Cube,{X,-235,60},{240,100,120})));
        Stalls.Add(TWeakObjectPtr<AActor>(Place(Cube,{X,-235,240},{260,130,18})));
        for (double Offset : {-95.0,95.0})
            Stalls.Add(TWeakObjectPtr<AActor>(Place(Cube,{X+Offset,-265,170},{10,10,120})));
        for (int I=0;I<8;++I)
            Stores.Add(TWeakObjectPtr<AActor>(Place(Cube,{X-145+42.0*I,255,20},{38,38,40})));
    }
    RefreshMarket();
    Ready=true;
}

namespace
{
    FString ValleySlot(int Index)
    {
        return FPaths::Combine(FPaths::ProjectSavedDir(),FString::Printf(TEXT("Valley-%d.txt"),Index));
    }
}

void AVillageMode::LoadValley()
{
    bool Found=false;
    for (int Slot=0;Slot<2;++Slot)
    {
        FString Data;
        const auto Path=ValleySlot(Slot);
        if (!IFileManager::Get().FileExists(*Path)) continue;
        Found=true;
        StillwaterValley::Valley Candidate;
        if (FFileHelper::LoadFileToString(Data,*Path) && Candidate.Load(TCHAR_TO_UTF8(*Data))
            && Candidate.Revision()%2==Slot && Candidate.Revision()>Valley.Revision())
            Valley=Candidate;
    }
    Recovery=Found && Valley.Revision()==0;
}

bool AVillageMode::CommitValley(const StillwaterValley::Valley& Next)
{
    const auto Path=ValleySlot(Next.Revision()%2);
    const auto Encoded=Next.Save();
    FString Data;
    if (!FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Encoded.c_str()),*Path,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        || !FFileHelper::LoadFileToString(Data,*Path) || Encoded!=TCHAR_TO_UTF8(*Data))
        return false;
    Valley=Next;
    RefreshMarket();
    return true;
}

void AVillageMode::RefreshMarket()
{
    auto Visible=[](TWeakObjectPtr<AActor> Part,bool Show)
    {
        if (AActor* Actor=Part.Get())
        {
            Actor->SetActorHiddenInGame(!Show);
            Actor->SetActorEnableCollision(Show);
        }
    };
    for (int I=0;I<Stalls.Num();++I) Visible(Stalls[I],Valley.Towns[I/4].Trading());
    for (int I=0;I<Stores.Num();++I) Visible(Stores[I],I%8<Valley.Towns[I/8].Water);
}

void AVillageMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Ready) return;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->GetPawn()) return;
    using StillwaterValley::Order;
    using StillwaterValley::Result;
    Order Action=Order::Rest;
    const bool Inspect=PC->WasInputKeyJustPressed(EKeys::I);
    if (PC->WasInputKeyJustPressed(EKeys::R)) Action=Order::Restore;
    else if (PC->WasInputKeyJustPressed(EKeys::F)) Action=Valley.Diverted ? Order::Share : Order::Divert;
    else if (PC->WasInputKeyJustPressed(EKeys::H)) Action=Valley.Carrying ? Order::Deliver : Order::Haul;
    else if (!Inspect && !PC->WasInputKeyJustPressed(EKeys::N)) return;
    if (Recovery)
    {
        PC->ClientMessage(TEXT("No valid valley save. Back up the Valley files before recovery. Writes disabled."));
        return;
    }
    const FVector Pos=PC->GetPawn()->GetActorLocation();
    int At=-1;
    for (int I=0;I<2;++I)
        if (FVector::Dist(Pos,FVector(StillwaterRoute::Demo.Stops[I].Center,0,100))<650) At=I;
    if (!Inspect)
    {
        auto Next=Valley;
        const auto Outcome=Next.Apply(Action,At,Valley.Revision());
        if (Outcome!=Result::Applied)
        {
            PC->ClientMessage(Outcome==Result::OutOfReach ? TEXT("Out of reach of this waterworks.") :
                TEXT("No change. Check the works, water supply and space for cargo."));
            return;
        }
        if (!CommitValley(Next))
        {
            PC->ClientMessage(TEXT("Save failed. Action cancelled."));
            return;
        }
    }
    FString Report=FString::Printf(TEXT("Day %d | Cargo %d"),Valley.Day,Valley.Carrying ? 2 : 0);
    if (At>=0)
    {
        const auto& T=Valley.Towns[At];
        Report+=FString::Printf(TEXT(" | %s | Water %d/8 | Shortages %d | Market %s | Water value %d"),
            At==0 ? TEXT("Headwater") : TEXT("Reedbank"),T.Water,T.ShortageDays,
            T.Trading()?TEXT("open"):TEXT("closed"),T.Price());
        if (At==0) Report+=FString::Printf(TEXT(" | %s, %s"),Valley.Repaired?TEXT("repaired"):TEXT("leaking"),
            Valley.Diverted?TEXT("diverted"):TEXT("sharing"));
    }
    PC->ClientMessage(Report);
}
