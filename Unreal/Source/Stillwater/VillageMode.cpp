#include "VillageMode.h"
#include "Settlement.h"
#include "VillageProps.h"
#include "Materials/MaterialInstanceDynamic.h"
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

namespace
{
    void ReadVillageProps(VillageProps::Catalog& Props)
    {
        const FString Path=FPaths::ProjectSavedDir()/TEXT("VillageProps-v1.txt");
        const int64 Size=IFileManager::Get().FileSize(*Path);
        if (Size<0) return;
        TArray<uint8> Bytes;
        if (Size==0 || Size>VillageProps::Catalog::MaxBytes ||
            !FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()!=Size ||
            !Props.Load(std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num())))
            UE_LOG(LogTemp,Warning,TEXT("Invalid VillageProps-v1.txt. Using default village shapes."));
    }

    struct FValleyFiles
    {
        static FString Path(int Index)
        {
            return FPaths::Combine(FPaths::ProjectSavedDir(),FString::Printf(TEXT("Valley-%d.txt"),Index));
        }

        StillwaterValley::Slot Read(int Index) const
        {
            using StillwaterValley::FileState;
            const FString Name=Path(Index);
            auto& Files=IFileManager::Get();
            if (!Files.FileExists(*Name)) return {};
            const int64 Size=Files.FileSize(*Name);
            TArray<uint8> Data;
            if (Size<0 || Size>StillwaterValley::Valley::MaxBytes ||
                !FFileHelper::LoadFileToArray(Data,*Name) || Data.Num()!=Size)
                return {FileState::Unreadable,{}};
            if (Size==0) return {FileState::Present,{}};
            return {FileState::Present,std::string(reinterpret_cast<const char*>(Data.GetData()),Data.Num())};
        }

        bool Write(int Index, const std::string& Bytes) const
        {
            return FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Bytes.c_str()),*Path(Index),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
    };

    const TCHAR* ValleyWarning(StillwaterValley::Recovery State)
    {
        using StillwaterValley::Recovery;
        switch (State)
        {
            case Recovery::Fallback: return TEXT("Recovered one valley slot. Next action replaces the damaged copy.");
            case Recovery::Changed: return TEXT("Valley files changed. Writes stopped. Restart Play.");
            case Recovery::Unverified: return TEXT("Save uncertain. Writes stopped. Restart Play to check the last action.");
            case Recovery::Conflict: return TEXT("Valley saves disagree. Writes stopped. Restore a matching pair.");
            case Recovery::Incompatible: return TEXT("Unknown valley format. Writes stopped. Check the game version.");
            case Recovery::Unreadable: return TEXT("Valley file unreadable or too large. Writes stopped. Check both files.");
            default: return TEXT("No valid valley save. Writes stopped. Back up both files before recovery.");
        }
    }
}

AVillageMode::AVillageMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = ADefaultPawn::StaticClass();
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Drum(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Cylinder = Drum.Object;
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
    auto Place = [Scene](UStaticMesh* Mesh, FVector Position, FVector Size) -> AActor*
    {
        auto* Piece = Scene->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator);
        if (!Piece) return nullptr;
        auto* Shape = Piece->GetStaticMeshComponent();
        Shape->SetMobility(EComponentMobility::Movable);
        Shape->SetStaticMesh(Mesh);
        Piece->SetActorScale3D(Size / 100.0);
        Piece->SetReplicates(true);
        Shape->SetIsReplicated(true);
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
    FValleyFiles Disk;
    Saves.Open(Disk);
    if (Saves.State()!=StillwaterValley::Recovery::Ready)
        if (auto* PC=Scene->GetFirstPlayerController()) PC->ClientMessage(ValleyWarning(Saves.State()));
    Ready=true;
    if (!Saves.Writable()) return;

    VillageProps::Catalog Props;
    ReadVillageProps(Props);
    // Keep the original actor as the collision and visibility authority.
    // Each decorative component inherits the actor's scale and movement.
    auto Decorate=[this,&Props](AActor* Base,const char* Recipe) -> AActor*
    {
        const auto* Parts=Props.Find(Recipe);
        if (!Base || !Parts) return Base;
        for (const auto& Part:*Parts)
            if (Part.Mesh=="cylinder" && !Cylinder) return Base;

        auto* Root=Base->GetRootComponent();
        for (const auto& Part:*Parts)
        {
            auto* Detail=NewObject<UStaticMeshComponent>(Base);
            Detail->SetupAttachment(Root);
            Detail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Detail->SetCanEverAffectNavigation(false);
            Detail->SetStaticMesh(Part.Mesh=="cube" ? Cube.Get() :
                Part.Mesh=="sphere" ? Sphere.Get() : Cylinder.Get());
            Detail->SetRelativeLocation(FVector(Part.Center[0],Part.Center[1],Part.Center[2]));
            Detail->SetRelativeScale3D(FVector(Part.Size[0],Part.Size[1],Part.Size[2])/100.);
            Detail->RegisterComponent();
            if (auto* Paint=Detail->CreateDynamicMaterialInstance(0))
            {
                const int RGB=Part.RGB;
                Paint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
                    FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255)));
            }
        }
        Root->SetVisibility(false,false);
        return Base;
    };
    for (const auto& Stop : Plan.Stops)
    {
        const double X=Stop.Center;
        Stalls.Add(TWeakObjectPtr<AActor>(Place(Cube,{X,-235,60},{240,100,120})));
        Stalls.Add(TWeakObjectPtr<AActor>(Decorate(
            Place(Cube,{X,-235,240},{260,130,18}),"village.canopy.v1")));
        for (double Offset : {-95.0,95.0})
            Stalls.Add(TWeakObjectPtr<AActor>(Place(Cube,{X+Offset,-265,170},{10,10,120})));
        for (int I=0;I<8;++I)
            Stores.Add(TWeakObjectPtr<AActor>(Decorate(
                Place(Cube,{X-145+42.0*I,255,20},{38,38,40}),"village.water.v1")));
    }
    // A raised sluice beside the upstream crates. Leave a break in the
    // street-facing wall until the player pays for the repair.
    const double X=Plan.Stops[0].Center+400.0;
    Place(Cube,{X,255,35},{320,125,70});
    Place(Cube,{X,312,100},{320,12,60});
    for (double Side : {-1.0,1.0})
    {
        Place(Cube,{X+Side*100,198,100},{120,12,60});
        Place(Cube,{X+100,255+Side*73,140},{18,18,280});
    }
    Place(Cube,{X+100,255,290},{26,170,20});
    Patch=Place(Cube,{X,198,100},{80,12,60});
    Gate=Decorate(Place(Cube,{X+100,255,120},{14,100,100}),"village.gate.v1");
    if (Gate.IsValid()) Gate->SetActorEnableCollision(false);
    RefreshWaterworks();
}

void AVillageMode::RefreshWaterworks()
{
    const auto& Valley=Saves.View();
    auto Visible=[](TWeakObjectPtr<AActor> Part,bool Show)
    {
        if (AActor* Actor=Part.Get())
        {
            Actor->SetActorHiddenInGame(!Show);
            Actor->SetActorEnableCollision(Show);
        }
    };
    Visible(Patch,Valley.Repaired);
    if (AActor* Panel=Gate.Get())
    {
        FVector Position=Panel->GetActorLocation();
        Position.Z=Valley.Diverted ? 120.0 : 225.0;
        Panel->SetActorLocation(Position);
    }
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
    const auto& Valley=Saves.View();
    Order Action=Order::Rest;
    const bool Inspect=PC->WasInputKeyJustPressed(EKeys::I);
    if (PC->WasInputKeyJustPressed(EKeys::R)) Action=Order::Restore;
    else if (PC->WasInputKeyJustPressed(EKeys::F)) Action=Valley.Diverted ? Order::Share : Order::Divert;
    else if (PC->WasInputKeyJustPressed(EKeys::H)) Action=Valley.Carrying ? Order::Deliver : Order::Haul;
    else if (!Inspect && !PC->WasInputKeyJustPressed(EKeys::N)) return;
    if (!Saves.Writable())
    {
        PC->ClientMessage(ValleyWarning(Saves.State()));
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
            PC->ClientMessage(Outcome==Result::JournalFull ? TEXT("Valley journal full. Back up both files.") :
                Outcome==Result::OutOfReach ? TEXT("Out of reach of this waterworks.") :
                TEXT("No change. Check the works, water supply and space for cargo."));
            return;
        }
        FValleyFiles Disk;
        if (!Saves.Commit(Disk,Next))
        {
            PC->ClientMessage(ValleyWarning(Saves.State()));
            return;
        }
        RefreshWaterworks();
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
    if (Inspect && At>=0)
    {
        const auto Tomorrow=Valley.AtDawn(At);
        PC->ClientMessage(FString::Printf(TEXT("Next dawn at current flow: %d/8 water, market %s%s"),
            Tomorrow.Water,Tomorrow.Trading() ? TEXT("open") : TEXT("closed"),
            Tomorrow.ShortageDays>Valley.Towns[At].ShortageDays ? TEXT(", one more shortage day") : TEXT("")));
    }
}


void AVillageMode::BuildDistricts(const Expedition::Atlas& Layout)
{
    if (!Cube || !Sphere) return;
    auto Piece=[this](UStaticMesh* Mesh,double X,double Y,double Z,double W,double D,double H)
    {
        auto* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(FVector(X,Y,Z),FRotator::ZeroRotator);
        if (!Actor) return;
        auto* Shape=Actor->GetStaticMeshComponent();
        Shape->SetMobility(EComponentMobility::Movable);
        Shape->SetStaticMesh(Mesh);
        Actor->SetActorScale3D(FVector(W,D,H)/100.);
        Actor->SetReplicates(true);
        Shape->SetIsReplicated(true);
    };
    for (const auto& Town:Expedition::Settlement::Build(Layout))
    {
        const auto& Site=Layout.Sites[Town.SiteId];
        Piece(Cube,Town.Center,0,-50,Expedition::Settlement::Length,2800,100);
        Piece(Cube,Town.Center,0,1,Expedition::Settlement::Length,390,2);
        for (const auto& Lot:Town.Lots)
        {
            const int Side=Lot.Y>0 ? 1 : -1;
            // Three walls and a roof. Open shop fronts face the main street.
            Piece(Cube,Lot.X,Lot.Y+Side*265,Lot.Height*.5,Lot.Width,30,Lot.Height);
            for (int Edge:{-1,1})
                Piece(Cube,Lot.X+Edge*(Lot.Width*.5-15),Lot.Y,Lot.Height*.5,30,530,Lot.Height);
            Piece(Cube,Lot.X,Lot.Y,Lot.Height+12,Lot.Width+40,600,24);
            if (Layout.Climate!=1) Piece(Cube,Lot.X+140,Lot.Y,Lot.Height+52,62,62,98);
            const int Y=Lot.Y-Side*370;
            Piece(Cube,Lot.X,Y,63,46,60,126);
            Piece(Sphere,Lot.X,Y,149,50,50,50);
            Piece(Cube,Lot.X,Y,176,55+Site.Faction*14,62,8+Lot.Resident%3*7);
        }
    }
}
