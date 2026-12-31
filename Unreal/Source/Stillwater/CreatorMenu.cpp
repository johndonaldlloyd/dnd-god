#include "CrossingMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

namespace
{
    constexpr int32 NextStep=10,PreviousStep=11,EditName=12,ResumeSlot=13,PrevSlot=14,NextSlot=15;
    const FLinearColor Ivory=FLinearColor::FromSRGBColor(FColor(247,236,212));
    const FLinearColor Brass=FLinearColor::FromSRGBColor(FColor(184,141,84));
    const FLinearColor Gold=FLinearColor::FromSRGBColor(FColor(248,200,108));
    const FLinearColor Sea=FLinearColor::FromSRGBColor(FColor(7,84,89));
    const FLinearColor Night(.005f,.011f,.018f,.94f);
    FString Label(const char* S) { return FString(UTF8_TO_TCHAR(S)); }
}

void ACrossingController::ShowCreator_Implementation(const TArray<FString>& Chapters,const FString& Notice)
{
    bWaiting=false;
    bInCreator=true;
    Warning=Notice;
    Slots=Chapters;
    FString ThemeText;
    const FString ThemeFile=FPaths::ProjectSavedDir()/TEXT("Creator/Desert.txt");
    if (!Slots.IsEmpty() && FFileHelper::LoadFileToString(ThemeText,*ThemeFile))
    {
        LocalTheme.Read(TCHAR_TO_UTF8(*ThemeText));
        if (LocalTheme.Active())
            for (auto& Title:Slots) Title.ReplaceInline(TEXT(" /  Cinder March  /"),*FString::Printf(TEXT(" /  %s  /"),UTF8_TO_TCHAR(LocalTheme.Fields[0].c_str())));
    }
    SelectedSlot=0;
    for (int32 I=0;I<Slots.Num();++I) if (!Slots[I].IsEmpty()) SelectedSlot=I;
    bShowMouseCursor=true;
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}

void ACrossingController::EnterGame_Implementation()
{
    bInCreator=false;
    bShowMouseCursor=false;
    SetInputMode(FInputModeGameOnly());
    ClientMessage(TEXT("B opens the crossing. Press F5 there to save as lead."));
}

void ACrossingController::SelectControl(int32 Code)
{
    using namespace Expedition;
    if (bWaiting || Slots.IsEmpty() || Code<0) return;
    Warning.Reset();
    if (Code==EditName)
    {
        bEditingName=!bEditingName;
        return;
    }
    bEditingName=false;
    if ((Code==31 || Code==32) && Setup.Screen==Page::Appearance)
    {
        int& Part=Code==31 ? Setup.Jaw : Setup.Hair;
        Part=(Part+1)%4;
        Setup.Personalized=true;
        return;
    }
    if (Code==PreviousStep) Setup.Back();
    else if (Code==PrevSlot || Code==NextSlot)
    {
        for (int32 I=0;I<Slots.Num();++I)
        {
            SelectedSlot=(SelectedSlot+Slots.Num()+(Code==NextSlot ? 1 : -1))%Slots.Num();
            if (!Slots[SelectedSlot].IsEmpty()) break;
        }
    }
    else if (Code==ResumeSlot && Setup.Screen==Page::Home && !Slots[SelectedSlot].IsEmpty())
    {
        bWaiting=true;
        Launch(SelectedSlot,{},TEXT(""));
    }
    else if (Code==NextStep)
    {
        if (Setup.Screen==Page::Review)
        {
            Run CheckRun;
            if (!Setup.Build(CheckRun,1))
            {
                Warning=TEXT("Enter a name with at least one letter.");
                return;
            }
            bWaiting=true;
            Launch(-1,{Setup.Region,Setup.Line,Setup.Background,Setup.Role,Setup.Dye,Setup.Risk,Setup.Jaw,Setup.Hair},
                UTF8_TO_TCHAR(Setup.Name.c_str()));
        }
        else Setup.Forward();
    }
    else if (Code>=20 && Code<=25) Setup.Screen=Page(Code-20+int(Page::World));
    else if (Code<4)
    {
        Setup.Pick(Code);
        if (Setup.Screen==Page::World && Setup.Region==1 && !Setup.Personalized && LocalTheme.Active())
            Setup.Name=LocalTheme.Fields[1];
    }
}

void ACrossingController::CreatorInput()
{
    if (bWaiting || Slots.IsEmpty()) return;
    auto Press=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    if (Press(EKeys::LeftMouseButton))
    {
        if (auto* Display=Cast<ACrossingHUD>(GetHUD())) SelectControl(Display->Hover);
        return;
    }
    if (bEditingName)
    {
        if (Press(EKeys::Enter)) { bEditingName=false; return; }
        Setup.Personalized=true;
        if (Press(EKeys::BackSpace) && !Setup.Name.empty()) Setup.Name.pop_back();
        if (Setup.Name.size()>=24) return;
        for (int I=0;I<26;++I)
        {
            const TCHAR Letter=static_cast<TCHAR>('A'+I);
            if (Press(FKey(FName(*FString::Chr(Letter)))))
                Setup.Name+=char((Setup.Name.empty() || IsInputKeyDown(EKeys::LeftShift) ? 'A' : 'a')+I);
        }
        if (Press(EKeys::SpaceBar)) Setup.Name+=' ';
        else if (Press(EKeys::Hyphen)) Setup.Name+='-';
        return;
    }
    if (Press(EKeys::Enter) || Press(EKeys::Gamepad_FaceButton_Bottom)) SelectControl(NextStep);
    else if (Press(EKeys::BackSpace) || Press(EKeys::Gamepad_FaceButton_Right)) SelectControl(PreviousStep);
    else if (Setup.Screen==Expedition::Page::Home)
    {
        if (Press(EKeys::C) || Press(EKeys::Gamepad_FaceButton_Left)) SelectControl(ResumeSlot);
        else if (Press(EKeys::Left) || Press(EKeys::Gamepad_DPad_Left)) SelectControl(PrevSlot);
        else if (Press(EKeys::Right) || Press(EKeys::Gamepad_DPad_Right)) SelectControl(NextSlot);
    }
    else if (Setup.Screen>=Expedition::Page::Ancestry && Press(EKeys::F2)) SelectControl(EditName);
    else if (Setup.Screen==Expedition::Page::Appearance && Press(EKeys::J)) SelectControl(31);
    else if (Setup.Screen==Expedition::Page::Appearance && Press(EKeys::H)) SelectControl(32);
    else if (Setup.Count())
    {
        int Delta=0;
        if (Press(EKeys::Up) || Press(EKeys::Gamepad_DPad_Up)) Delta=-1;
        if (Press(EKeys::Down) || Press(EKeys::Gamepad_DPad_Down)) Delta=1;
        if (Delta) SelectControl((Setup.Picked()+Delta+Setup.Count())%Setup.Count());
    }
}

void ACrossingHUD::DrawCreator(ACrossingController& PC)
{
    using namespace Expedition;
    if (!bTriedArt)
    {
        bTriedArt=true;
        const FString Folder=FPaths::ProjectContentDir()/TEXT("Creator");
        Horizons=FImageUtils::ImportFileAsTexture2D(Folder/TEXT("Worlds.jpg"));
        Portraits=FImageUtils::ImportFileAsTexture2D(Folder/TEXT("Heroes.png"));
    }
    const auto& D=PC.Setup;
    const auto Step=D.Screen;
    const bool Custom=D.Region==1 && PC.LocalTheme.Active();
    if (PC.LocalTheme.Active() && !bLoadedPrivate)
    {
        bLoadedPrivate=true;
        const FString Root=FPaths::ProjectSavedDir()/TEXT("Creator");
        PrivateWorld=FImageUtils::ImportFileAsTexture2D(Root/TEXT("World.jpg"));
        PrivateHero=FImageUtils::ImportFileAsTexture2D(Root/TEXT("Hero.jpg"));
    }
    const auto WorldPitch=Custom ? PC.LocalTheme.Desert() : Pitches[D.Region];
    const float Fit=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if (Fit<=0) return;
    const float Left=(Canvas->SizeX-1280*Fit)/2, Top=(Canvas->SizeY-720*Fit)/2;
    float MX=-1,MY=-1;
    PC.GetMousePosition(MX,MY);
    MX=(MX-Left)/Fit;
    MY=(MY-Top)/Fit;
    Hover=-1;
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Color)
    {
        DrawRect(Color,Left+X*Fit,Top+Y*Fit,W*Fit,H*Fit);
    };
    auto TextAt=[&](float X,float Y,float Width,const FString& Value,float Size,FLinearColor Color)
    {
        UFont* Font=GEngine->GetLargeFont();
        float W=0,H=0;
        GetTextSize(Value,W,H,Font,1);
        const float Scale=FMath::Min(Size/FMath::Max(H,1.f),Width/FMath::Max(W,1.f));
        DrawText(Value,Color,Left+(X+(Width-W*Scale)/2)*Fit,Top+(Y-H*Scale/2)*Fit,Font,Scale*Fit);
    };
    auto Frame=[&](float X,float Y,float W,float H)
    {
        Box(X,Y,W,H,Brass);
        Box(X+1,Y+1,W-2,H-2,Night);
        Box(X+W/2-32,Y,64,3,Gold);
    };
    auto Button=[&](int32 Code,float X,float Y,float W,const FString& Value,bool Chosen=false)
    {
        const bool Hot=MX>=X && MX<X+W && MY>=Y && MY<Y+48;
        if (Hot) Hover=Code;
        Box(X,Y,W,48,Hot ? Ivory : Chosen ? Gold : Brass);
        Box(X+2,Y+2,W-4,44,Code==NextStep ? Sea : Chosen ? FLinearColor(.18f,.09f,.025f) : Night);
        TextAt(X+9,Y+24,W-18,(Chosen ? FString(TEXT("> ")) : FString())+Value,23,Chosen ? Gold : Ivory);
    };
    Box(-Left/Fit,-Top/Fit,Canvas->SizeX/Fit,Canvas->SizeY/Fit,FLinearColor::Black);
    if (Custom && PrivateWorld) DrawTexture(PrivateWorld,Left,Top,1280*Fit,720*Fit,0,0,1,1);
    else if (Horizons) DrawTexture(Horizons,Left,Top,1280*Fit,720*Fit,0,D.Region/3.f+.002f,1,.329f);
    Box(0,0,1280,68,FLinearColor(0,0,0,.66f));
    TextAt(0,34,1280,Step>=Page::Ancestry ? FString(TEXT("Create Character")) : Label(Titles[int(Step)]),39,Ivory);
    if (Step==Page::Home)
    {
        Frame(350,322,580,296);
        TextAt(375,362,530,TEXT("THE CROSSING"),26,Gold);
        if (PC.Slots.IsValidIndex(PC.SelectedSlot) && !PC.Slots[PC.SelectedSlot].IsEmpty())
        {
            Button(PrevSlot,378,402,54,TEXT("<"));
            Button(ResumeSlot,440,402,400,TEXT("Continue"));
            Button(NextSlot,848,402,54,TEXT(">"));
            TextAt(380,477,520,PC.Slots[PC.SelectedSlot],20,Ivory);
        }
        else TextAt(375,450,530,PC.Slots.IsEmpty() ? TEXT("Waiting for host") : TEXT("Your first chronicle awaits."),22,Ivory);
        if (!PC.Slots.IsEmpty()) Button(NextStep,440,526,400,TEXT("New Campaign"));
    }
    else
    {
        Frame(25,100,265,470);
        Frame(900,100,355,470);
        if (Step>=Page::Ancestry)
        {
            if (Custom && PrivateHero && D.Line==1)
            {
                const bool Zoom=Step==Page::Appearance;
                DrawTexture(PrivateHero,Left+392*Fit,Top+78*Fit,405*Fit,540*Fit,
                    Zoom ? .32f : 0.f,Zoom ? .02f : 0.f,Zoom ? .46f : 1.f,Zoom ? .46f : 1.f);
            }
            else if (Portraits)
            {
                const bool Close=Step==Page::Appearance;
                const float U[]={.001f,.302f,.642f}, Span[]={.289f,.326f,.356f};
                const float H=Close ? .373f : 1.f;
                const float W=Close ? .25f : Span[D.Line];
                const float V=Close && D.Line==2 ? .10f : 0;
                const float Width=W*1.5f*540/H;
                DrawTexture(Portraits,Left+(595-Width/2)*Fit,Top+78*Fit,Width*Fit,540*Fit,
                    U[D.Line]+(Span[D.Line]-W)/2,V,W,H);
            }
            Button(EditName,41,124,233,Label(D.Name.c_str())+(PC.bEditingName ? TEXT("_") : TEXT("")));
            TextAt(40,196,235,Label(WorldPitch.Title),21,Gold);
            for (int I=0;I<6;++I)
                Button(20+I,41,223+I*55,233,Label(Titles[I+2]),int(Step)==I+2);
        }
        else
        {
            TextAt(35,147,245,TEXT("Campaign"),30,Gold);
            TextAt(40,214,235,TEXT("Difficulty"),20,Ivory);
            TextAt(40,248,235,Label(Risks[D.Risk]),28,Gold);
            TextAt(40,320,235,TEXT("World"),20,Ivory);
            TextAt(40,354,235,Label(WorldPitch.Title),28,Gold);
            TextAt(40,465,235,TEXT("No time passes"),19,Ivory);
            TextAt(40,491,235,TEXT("during setup."),19,Ivory);
        }
        TextAt(918,143,319,Label(Titles[int(Step)]),31,Gold);
        for (int I=0;I<D.Count();++I)
        {
            const char* Option=Step==Page::Settings ? Risks[I] : Step==Page::World ? (I==1 ? PC.LocalTheme.Desert().Title : Pitches[I].Title) :
                Step==Page::Ancestry ? LineLabels[I] : Step==Page::Background ? OriginLabels[I] :
                Step==Page::Class ? Roles[I] : Colors[I];
            Button(I,920,186+I*61,315,Label(Option),D.Picked()==I);
        }
        FString A,B,C;
        if (Step==Page::World)
        {
            A=Label(WorldPitch.Hook); B=Label(WorldPitch.Rule); C=Label(WorldPitch.Base);
        }
        else if (Step==Page::Settings)
        {
            A=FString::Printf(TEXT("Raider health   %d"),12+D.Risk*4);
            B=TEXT("Open rolls   /   Turn based"); C=TEXT("Zero HP removes a fighter.");
        }
        else if (Step==Page::Review)
        {
            const char* Summary[]={LineLabels[D.Line],OriginLabels[D.Background],Roles[D.Role],Colors[D.Dye]};
            for (int I=0;I<4;++I)
                TextAt(918,205+I*51,319,Label(Titles[3+I])+TEXT("   /   ")+Label(Summary[I]),22,Ivory);
            A=Label(WorldPitch.Team); B=Label(WorldPitch.Base); C=Label(WorldPitch.Hook);
        }
        else if (Step==Page::Appearance)
        {
            const FLinearColor Tints[]={Sea,Gold,FLinearColor(.5f,.02f,.02f),Ivory};
            Box(937,443,281,8,Tints[D.Dye]);
            const TCHAR* Shades[]={TEXT("Black"),TEXT("Chestnut"),TEXT("Silver"),TEXT("Ash")};
            Button(31,918,470,151,FString::Printf(TEXT("J  Jaw %d"),D.Jaw+1));
            Button(32,1075,470,163,FString::Printf(TEXT("H  %s"),Shades[D.Hair]));
            C=TEXT("Field model colors and fit");
        }
        else
        {
            const char* KinBonus[]={"+1 speed","+1 health","+2 health"};
            const char* PastBonus[]={"+1 speed","+1 ally health","+1 ally health","+1 health"};
            const char* RoleBonus[]={"+3 health","+2 speed","+2 ally health"};
            B=Label(Step==Page::Class ? RoleBonus[D.Role] : Step==Page::Ancestry ?
                KinBonus[D.Line] : PastBonus[D.Background]);
            C=TEXT("Starting bonus");
        }
        TextAt(918,441,319,A,20,Gold);
        TextAt(918,483,319,B,21,Ivory);
        TextAt(918,526,319,C,20,Gold);
        Button(PreviousStep,25,635,182,TEXT("Back"));
        Button(NextStep,985,635,270,Step==Page::Review ? TEXT("Begin Adventure") : TEXT("Continue"));
    }
    Box(225,638,740,43,Night);
    FString Hint=Step==Page::Home ? TEXT("Enter   New campaign       Left / Right   Saves       C   Continue") :
        TEXT("Up / Down   Select       Enter   Next       Backspace   Back");
    if (PC.bEditingName) Hint=TEXT("Letters, space or hyphen      Enter   Finish name");
    if (PC.bWaiting) Hint=TEXT("Opening campaign...");
    if (!PC.Warning.IsEmpty()) Hint=PC.Warning;
    TextAt(235,660,720,Hint,20,Ivory);
}
