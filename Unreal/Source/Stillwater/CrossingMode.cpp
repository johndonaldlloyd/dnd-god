#include "CrossingMode.h"
#include "FieldWalker.h"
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
    if (!bReady)
    {
        Slot=FPaths::ProjectSavedDir()/TEXT("Crossing-v1.txt");
        auto& Files=IFileManager::Get();
        if (Files.FileExists(*Slot))
        {
            FString Data;
            if (Files.FileSize(*Slot)>32768 || !FFileHelper::LoadFileToString(Data,*Slot) ||
                !Match.Restore(TCHAR_TO_UTF8(*Data)))
            {
                PC->ClientMessage(TEXT("Crossing save unreadable. Original preserved. Board disabled."));
                return;
            }
        }
        else Match.Open(Expedition::Hero{},17);
        bReady=true;
    }
    PC->Ticket=Match.Connect(0);
    if (!PC->Ticket) PC->Ticket=Match.Connect(1);
    Players.Add(PC);
    Publish();
}

void ACrossingMode::Logout(AController* Exiting)
{
    if (auto* PC=Cast<ACrossingController>(Exiting))
    {
        Players.RemoveAll([PC](const TWeakObjectPtr<ACrossingController>& P){return !P.IsValid() || P.Get()==PC;});
        Match.Disconnect(PC->Ticket);
        if (bReady) Publish();
    }
    Super::Logout(Exiting);
}

void ACrossingMode::OrderFrom(ACrossingController* Sender,int32 Version,int32 Action)
{
    if (!bReady || !Sender || !Sender->Ticket || Version!=Match.State().Revision()) return;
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
        const FString Data=UTF8_TO_TCHAR(Match.State().Save().c_str());
        const FString Temp=Slot+TEXT(".tmp");
        const bool Saved=FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
            && IFileManager::Get().Move(*Slot,*Temp,true);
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
    const TCHAR* Roles[]={TEXT("Vanguard"),TEXT("Scout"),TEXT("Warden")};
    for (auto Weak:Players)
        if (auto* PC=Weak.Get())
            PC->ReceiveBoard(Run.Revision(),Layout,FString::Printf(
                TEXT("%s  %s  %s   HP A %d  B %d  X %d   d20 %d   %s"),
                Match.Controls(PC->Ticket) ? TEXT("YOU") : TEXT("Watch"), Roles[int(Run.Player().Role)],
                *Status,C.Units[0].Hp,C.Units[1].Hp,C.Units[2].Hp,C.LastRoll,C.Lit ? TEXT("Lit") : TEXT("Dark")));
}

void ACrossingController::SendOrder_Implementation(int32 Version,int32 Action)
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<ACrossingMode>()) Mode->OrderFrom(this,Version,Action);
}

void ACrossingController::ReceiveBoard_Implementation(int32 Version,const FString& Layout,const FString& Info)
{
    VersionSeen=Version;
    Cells=Layout;
    Caption=Info;
}

void ACrossingController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (!IsLocalController()) return;
    if (WasInputKeyJustPressed(EKeys::B)) bShowBoard=!bShowBoard;
    if (!bShowBoard || VersionSeen<0) return;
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
    const auto* PC=Cast<ACrossingController>(PlayerOwner);
    if (!PC || !Canvas) return;
    const FLinearColor Ink(0.96f,0.86f,0.64f);
    if (!PC->bShowBoard || PC->Cells.Len()!=15)
    {
        DrawText(TEXT("WASD   Walk       Tab   Camera       B   Crossing"),Ink,24,24);
        return;
    }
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
    DrawText(TEXT("C  Change origin before play     Ally    1 Advance    2 Hold    3 Cautious"),Ink,28,258);
}
