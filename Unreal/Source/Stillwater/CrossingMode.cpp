#include "CrossingMode.h"
#include "FieldWalker.h"
#include "GrainStand.h"
#include "Granary.h"
#include "RoadView.h"
#include "RoadPassport.h"
#include "Figure.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

ACrossingMode::ACrossingMode()
{
    PlayerControllerClass=ACrossingController::StaticClass();
    DefaultPawnClass=AFieldWalker::StaticClass();
    HUDClass=ACrossingHUD::StaticClass();
}

void ACrossingMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    auto* PC=Cast<ACrossingController>(NewPlayer);
    if (!PC) return;
    Players.Add(PC);
    if (!bReady)
    {
        if (Players.Num()==1) Offer(TEXT(""));
        else PC->ShowCreator({},TEXT("Waiting for the host to choose a campaign"));
        return;
    }
    PC->EnterGame();
    PC->Ticket=Match.Connect(0);
    if (!PC->Ticket) PC->Ticket=Match.Connect(1);
    Publish();
}

void ACrossingMode::RestartPlayer(AController* NewPlayer)
{
    Super::RestartPlayer(NewPlayer);
    if (bReady) Publish();
}

void ACrossingMode::Logout(AController* Exiting)
{
    if (auto* PC=Cast<ACrossingController>(Exiting))
    {
        Players.RemoveAll([PC](const TWeakObjectPtr<ACrossingController>& P){return !P.IsValid() || P.Get()==PC;});
        Match.Disconnect(PC->Ticket);
        if (bReady) Publish();
        else Offer(TEXT(""));
    }
    Super::Logout(Exiting);
}

void ACrossingMode::OrderFrom(ACrossingController* Sender,int32 Version,int32 Action)
{
    if (!bReady || !Sender || !Sender->Ticket || Version!=Match.State().Revision()) return;
    if (Action==47 && Match.IsLead(Sender->Ticket))
    {
        CycleNarrator();
        Publish();
        return;
    }
    if (Action>=Expedition::Granary::Accept && Action<=Expedition::Granary::Assist)
    {
        if (!Sender->GetPawn()) return;
        const auto Here=Sender->GetPawn()->GetActorLocation();
        Action=Expedition::Granary::BoardOrder(Match,Sender->Ticket,Version,Action,Here.X,Here.Y,Here.Z);
        if (Action<0)
        {
            Sender->ClientMessage(TEXT("Check your role and stand near the camp storehouse."));
            return;
        }
    }
    if (Action==45)
    {
        if (Match.Assist(Sender->Ticket,Version)) Publish();
        return;
    }
    if (Match.State().HasJourney() && ((Action>=20 && Action<=46) || (Action>=0 && Action<=10)))
    {
        auto Next=Match;
        const bool Accepted=Action>=20 ? Next.Travel(Sender->Ticket,Version,Action-20) :
            Next.Submit(Sender->Ticket,Version,static_cast<Expedition::Move>(Action));
        if (!Accepted) { Sender->ClientMessage(TEXT("That action is unavailable.")); return; }
        if (!StoreRun(Next.State(),false))
        {
            Sender->ClientMessage(TEXT("Save conflict or disk error. Action cancelled."));
            return;
        }
        const int Helper=Action==43 ? Match.Helping() : 0;
        Match=std::move(Next);
        if (Helper)
        {
            const auto& Run=Match.State();
            for (auto Weak:Players)
                if (auto* Guest=Weak.Get(); Guest && Guest->Ticket==Helper)
                    Guest->StampRoad(Expedition::RoadPassport::Challenge(Run.Realm(),Run.Return().Task.Job));
        }
        Publish();
        return;
    }
    if (Action==12)
    {
        auto H=Match.State().Player();
        H.Role=static_cast<Expedition::Calling>((int(H.Role)+1)%3);
        H.Line=static_cast<Expedition::Kin>((int(H.Line)+1)%3);
        H.History=static_cast<Expedition::Past>((int(H.History)+1)%3);
        if (Match.Choose(Sender->Ticket,H)) Publish();
        return;
    }
    if (Action>=13 && Action<=15)
    {
        if (Match.Direct(Sender->Ticket,static_cast<Expedition::Stance>(Action-13)))
            Sender->ClientMessage(Action==13 ? TEXT("Advance") : Action==14 ? TEXT("Hold") : TEXT("Cautious"));
        return;
    }
    if (Action==11)
    {
        if (!Match.IsLead(Sender->Ticket)) return;
        const bool Saved=StoreRun(Match.State(),false);
        Sender->ClientMessage(Saved ? TEXT("Crossing saved") : TEXT("Save failed"));
        return;
    }
    if (Action>=0 && Action<=10 && Match.Submit(Sender->Ticket,Version,static_cast<Expedition::Move>(Action)))
        Publish();
    else Sender->ClientMessage(TEXT("Check your turn, movement and target range."));
}

void ACrossingMode::Publish()
{
    const auto& Run=Match.State();
    if (Run.HasJourney())
    {
        using Expedition::Granary;
        for (int32 I=0;I<Granary::Count;++I)
        {
            if (!GrainStands[I].IsValid())
                GrainStands[I]=GetWorld()->SpawnActor<AGrainStand>(
                    FVector(Granary::Center(I),Granary::Roadside,0),FRotator::ZeroRotator);
            if (auto* Stand=GrainStands[I].Get())
                Stand->Present(Granary::Read(Run,I),Run.Revision());
        }
    }
    const auto& C=Run.Board();
    FString Layout=TEXT("...............");
    if (C.Gate) Layout[7]='G';
    if (C.Wire) Layout[6]='!';
    for (int I=0;I<3;++I)
    {
        const auto& U=C.Units[I];
        if (U.Hp) Layout[U.Y*5+U.X]=TEXT("ABX")[I];
    }
    const FString Status=C.Over() ? (C.Units[2].Hp ? TEXT("Raid succeeds") : TEXT("Road secured")) :
        FString::Printf(TEXT("%c to act   /   %d steps"),TEXT("ABX")[C.Turn()],C.Steps);
    const TCHAR* ClassNames[]={TEXT("Vanguard"),TEXT("Scout"),TEXT("Warden")};
    Expedition::RoadView View(Run);
    RequestCue();
    if (!Storyteller.Line.empty() && !View.Lines.empty()) View.Lines.back()=Storyteller.Line;
    TArray<FString> Messages,Places;
    TArray<int32> Links;
    for (const auto& Line:View.Lines) Messages.Add(UTF8_TO_TCHAR(Line.c_str()));
    for (const auto& Node:View.Nodes) Places.Add(UTF8_TO_TCHAR(Node.c_str()));
    for (int Mask:View.Links) Links.Add(Mask);
    const FString ModelName=Storyteller.Model.empty() ? TEXT("Offline") : UTF8_TO_TCHAR(Storyteller.Model.c_str());
    if (!Messages.IsEmpty()) Messages[0]+=FString::Printf(TEXT("    O   %s"),*ModelName);
    for (auto Weak:Players)
        if (auto* PC=Weak.Get())
        {
            if (auto* Walker=Cast<AFieldWalker>(PC->GetPawn()))
            {
                auto Look=Expedition::Figure::From(Run.Player());
                if (!Match.IsLead(PC->Ticket))
                {
                    Look={0,6,3,2};
                    if (Run.HasJourney())
                    {
                        const auto& Recruit=Run.World().People().Get(1);
                        if (Recruit.CombatDuty) Look={0,6,1,Recruit.Loadout.Gear=="bow" ? 1 : 0};
                    }
                }
                Walker->Dress(Look.Code());
            }
            PC->ReceiveBoard(Run.Revision(),Layout,FString::Printf(
                TEXT("%s  %s  %s   HP A %d  B %d  X %d   d20 %d   %s"),
                Match.Controls(PC->Ticket) ? TEXT("YOU") : TEXT("Watch"), ClassNames[int(Run.Player().Role)],
                *Status,C.Units[0].Hp,C.Units[1].Hp,C.Units[2].Hp,C.LastRoll,C.Lit ? TEXT("Lit") : TEXT("Dark")),
                Messages,Places,Links,View.Position,Match.IsLead(PC->Ticket),
                Match.IsGuest(PC->Ticket) ? 3+2*Run.Risk() : 0,Match.CanHelp(),Match.Helping()!=0);
        }
}

void ACrossingController::SendOrder_Implementation(int32 Version,int32 Action)
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<ACrossingMode>()) Mode->OrderFrom(this,Version,Action);
}

namespace
{
    FString PassportPath() { return FPaths::ProjectSavedDir()/TEXT("Visitor.road"); }

    bool LoadPassport(Expedition::RoadPassport& Book)
    {
        FString Data;
        auto& Files=IFileManager::Get();
        const FString Path=PassportPath();
        if (!Files.FileExists(*Path)) return true;
        return Files.FileSize(*Path)<=10 && FFileHelper::LoadFileToString(Data,*Path) && Book.Load(TCHAR_TO_UTF8(*Data));
    }
}

void ACrossingController::StampRoad_Implementation(int32 Challenge)
{
    Expedition::RoadPassport Book;
    if (!LoadPassport(Book)) { ClientMessage(TEXT("Visitor record unreadable. Preserved.")); return; }
    if (!Book.Credit(Challenge)) { ClientMessage(TEXT("Route already stamped.")); return; }
    const FString Path=PassportPath(),Temp=Path+TEXT(".tmp");
    const FString Data=UTF8_TO_TCHAR(Book.Save().c_str());
    if (!FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
        !IFileManager::Get().Move(*Path,*Temp,true))
        ClientMessage(TEXT("Could not save visitor stamp."));
    else ClientMessage(TEXT("Route stamped. One extra sack reached camp."));
}

void ACrossingController::ReceiveBoard_Implementation(int32 Version,const FString& Layout,const FString& Info,
        const TArray<FString>& Messages,const TArray<FString>& Places,const TArray<int32>& Links,int32 At,bool bLeader,
        int32 GuestLevel,bool bOffered,bool bHelping)
{
    bMayHelp=GuestLevel>0 && bOffered;
    bAidReady=bHelping;
    RoadStatus=bLeader ? TEXT("LEAD") : TEXT("FOLLOWING");
    if (GuestLevel>0)
    {
        Expedition::RoadPassport Book;
        if (LoadPassport(Book))
        {
            const auto Benefits=Book.Visit(16,GuestLevel);
            RoadStatus=FString::Printf(TEXT("ALLY L%d   %d/12%s%s"),Benefits.Level,Benefits.Credits,
                Benefits.Banner ? TEXT("  [+]") : TEXT(""),Benefits.Survival ? TEXT("  Survival +1") : TEXT(""));
        }
        else RoadStatus=TEXT("Visitor record unreadable");
    }
    if (bMayHelp) RoadStatus+=TEXT("    Y   Recover supplies");
    if (bHelping) RoadStatus+=TEXT("    Aid ready");
    if (VersionSeen<0 && Messages.Num()) bShowBoard=true;
    StoryLines=Messages;
    Locations=Places;
    Roads=Links;
    CurrentSite=At;
    bCanTravel=bLeader;
    VersionSeen=Version;
    Cells=Layout;
    Caption=Info;
}

void ACrossingController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (!IsLocalController()) return;
    if (bInCreator) { CreatorInput(); return; }
    if (WasInputKeyJustPressed(EKeys::B)) { bShowBoard=!bShowBoard; return; }
    if (!bShowBoard)
    {
        using Expedition::Granary;
        if (VersionSeen<0) return;
        const auto* Stand=AGrainStand::Nearby(GetPawn());
        if (!Stand || Stand->Display().Revision!=VersionSeen) return;
        const int32 Choice=Stand->Display().LeadAction;
        if (bCanTravel && Choice==Granary::Accept && WasInputKeyJustPressed(EKeys::J))
            SendOrder(VersionSeen,Granary::Accept);
        else if (bCanTravel && Choice==Granary::Complete && WasInputKeyJustPressed(EKeys::K))
            SendOrder(VersionSeen,Granary::Complete);
        else if (bMayHelp && Choice==Granary::Complete && WasInputKeyJustPressed(EKeys::Y))
            SendOrder(VersionSeen,Granary::Assist);
        return;
    }
    if (VersionSeen<0) return;
    if (StoryLines.Num())
    {
        if (bMayHelp && WasInputKeyJustPressed(EKeys::Y)) SendOrder(VersionSeen,45);
        if (!bCanTravel) return;
        if (WasInputKeyJustPressed(EKeys::O)) { SendOrder(VersionSeen,47); return; }
        const FKey Choices[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
            EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Q,EKeys::G,EKeys::T,EKeys::F,EKeys::L,EKeys::R,EKeys::H,EKeys::N,EKeys::P,EKeys::Z,EKeys::X,EKeys::V,EKeys::M,EKeys::A,EKeys::E,EKeys::D,EKeys::F5,EKeys::U};
        for (int32 I=0;I<27;++I)
            if (WasInputKeyJustPressed(Choices[I])) { SendOrder(VersionSeen,I==25 ? 11 : 20+I); return; }
        return;
    }
    const FKey Keys[]={EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down,EKeys::SpaceBar,
        EKeys::G,EKeys::Enter,EKeys::U,EKeys::T,EKeys::K,EKeys::L,EKeys::F5,EKeys::C,EKeys::One,EKeys::Two,EKeys::Three};
    for (int32 I=0;I<16;++I)
        if (WasInputKeyJustPressed(Keys[I]))
        {
            SendOrder(VersionSeen,I);
            break;
        }
}

void ACrossingHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<ACrossingController>(PlayerOwner);
    if (!PC || !Canvas) return;
    if (!PC->bInCreator && !PC->bShowBoard && PC->VersionSeen>=0)
    {
        const auto* Stand=AGrainStand::Nearby(PC->GetPawn());
        if (Stand && Stand->Display().Revision==PC->VersionSeen)
        {
            const auto& Display=Stand->Display();
            FString Prompt;
            if (Display.LeadAction==Expedition::Granary::Accept && PC->bCanTravel)
                Prompt=TEXT("J   Accept contract     /     B   Review or decline on the board");
            if (Display.LeadAction==Expedition::Granary::Complete)
            {
                if (PC->bCanTravel) Prompt=TEXT("K   Complete (+1 day)     /     B   Review or decline on the board");
                else if (PC->bMayHelp) Prompt=TEXT("Y   Recover one extra sack");
                if (PC->bAidReady) Prompt+=TEXT("    Aid ready");
            }
            const float S=FMath::Min(Canvas->SizeX/850.f,1.25f);
            const float Top=Canvas->SizeY-108*S;
            DrawRect(FLinearColor(.02f,.045f,.06f,.96f),18*S,Top,810*S,90*S);
            DrawText(Display.Title,FLinearColor(.96f,.8f,.48f),34*S,Top+10*S,nullptr,S);
            DrawText(Display.Notice,FLinearColor::White,34*S,Top+34*S,nullptr,S);
            DrawText(Prompt,FLinearColor(.35f,.86f,.72f),34*S,Top+58*S,nullptr,S);
        }
    }
    if (PC->bInCreator) { DrawCreator(*PC); return; }
    const FLinearColor Ink(0.96f,0.86f,0.64f);
    if (!PC->bShowBoard || PC->Cells.Len()!=15)
    {
        DrawText(TEXT("WASD   Walk       Tab   Camera       B   Crossing     |     East beyond the village   Camp  -  Market  -  Pass"),Ink,24,24);
        return;
    }
    if (PC->StoryLines.Num()) { DrawJourney(*PC); return; }
    DrawRect(FLinearColor(.02f,.05f,.08f,.94f),16,16,565,273);
    DrawText(PC->Caption,Ink,28,28);
    for (int I=0;I<15;++I)
    {
        const float X=30+60*(I%5),Y=56+43*(I/5);
        DrawRect(FLinearColor(.08f,.19f,.21f),X,Y,56,39);
        DrawText(PC->Cells.Mid(I,1),PC->Cells[I]=='X' ? FLinearColor::Red : Ink,X+20,Y+6,nullptr,1.5f);
    }
    DrawText(TEXT("A  Lead      B  Ally      X  Raider      !  Trap      G  Gate"),Ink,28,190);
    DrawText(TEXT("Arrows  Move     Space  Strike     G  Brace     Enter  End turn"),Ink,28,213);
    DrawText(TEXT("U  Unlock     T  Disarm     K  Break     L  Shade     F5  Save"),Ink,28,235);
    DrawText(TEXT("Ally orders    1 Advance    2 Hold    3 Cautious"),Ink,28,258);
}

void ACrossingHUD::DrawJourney(const ACrossingController& PC)
{
    if (PC.Locations.Num()!=9 || PC.Roads.Num()!=9 || !PC.Roads.IsValidIndex(PC.CurrentSite)) return;
    const float S=FMath::Min(Canvas->SizeX/900.f,Canvas->SizeY/560.f);
    const float X=(Canvas->SizeX-852*S)/2,Y=(Canvas->SizeY-520*S)/2;
    const FLinearColor RoadGold(.96f,.74f,.36f),RoadIvory(.98f,.91f,.76f),Jade(.36f,.88f,.74f);
    DrawRect(FLinearColor(.013f,.023f,.031f,.97f),X,Y,852*S,520*S);
    DrawRect(RoadGold,X,Y,852*S,2*S);
    DrawText(PC.RoadStatus,
        RoadGold,X+36*S,Y+18*S,nullptr,1.45f*S);
    DrawText(TEXT("B   Village       F5   Save"),RoadIvory,X+624*S,Y+22*S,nullptr,S);
    for (int I=0;I<9;++I)
        for (int J=I+1;J<9;++J)
            if (PC.Roads[I]&(1<<J))
                DrawLine(X+(156+270*(I%3))*S,Y+(90+88*(I/3))*S,X+(156+270*(J%3))*S,Y+(90+88*(J/3))*S,
                    I==PC.CurrentSite || J==PC.CurrentSite ? Jade : RoadGold,2*S);
    for (int I=0;I<9;++I)
    {
        const float Left=X+(36+270*(I%3))*S,Top=Y+(62+88*(I/3))*S;
        const bool Here=PC.CurrentSite==I;
        const bool Linked=(PC.Roads[PC.CurrentSite]&(1<<I))!=0;
        DrawRect(Here ? RoadGold : Linked ? Jade : FLinearColor(.15f,.17f,.18f),Left,Top,240*S,56*S);
        DrawRect(Here ? FLinearColor(.21f,.12f,.04f) : FLinearColor(.03f,.07f,.08f),Left+2*S,Top+2*S,236*S,52*S);
        DrawText(PC.Locations[I],Here ? RoadGold : Linked ? Jade : RoadIvory,Left+14*S,Top+18*S,nullptr,1.18f*S);
    }
    for (int I=0;I<PC.StoryLines.Num();++I)
        DrawText(PC.StoryLines[I],I==0 ? RoadGold : I==1 ? Jade : RoadIvory,X+36*S,Y+(304+21*I)*S,nullptr,(I==0 ? 1.2f : 1.f)*S);
}
