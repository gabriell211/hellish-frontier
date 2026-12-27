#include "HFHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "HFCharacter.h"
#include "HFCareer.h"

void AHFHUD::DrawHUD()
{
    Super::DrawHUD();
    const AHFCharacter* Soldier = Cast<AHFCharacter>(GetOwningPawn());
    if (!Soldier || !Canvas || !GEngine || !Soldier->GetCareer()) return;

    const FHFTraining& Game=Soldier->GetSession();
    const UHFCareer* Career=Soldier->GetCareer();
    const float ScaleUI = FMath::Min(Canvas->ClipX / 1280.f, Canvas->ClipY / 720.f);
    if (ScaleUI <= 0.f) return;
    const float Width = Canvas->ClipX / ScaleUI;
    const float Height = Canvas->ClipY / ScaleUI;
    const float X = Width * 0.5f;
    const float Y = Height * 0.5f;

    const FLinearColor Paper(1.f, 0.965f, 0.84f);
    const FLinearColor Amber(1.f, 0.62f, 0.09f);
    const FLinearColor Panel(0.008f, 0.012f, 0.013f, 0.78f);
    const FLinearColor Shadow(0.f, 0.f, 0.f, 0.82f);
    const FLinearColor Faint(1.f, 0.96f, 0.8f, 0.21f);
    UFont* Font = GEngine->GetMediumFont();
    float GlyphWidth, GlyphHeight;
    GetTextSize(TEXT("Mg"), GlyphWidth, GlyphHeight, Font);
    const auto Box = [&](float Left, float Top, float W, float H, FLinearColor Color)
    {
        DrawRect(Color, Left * ScaleUI, Top * ScaleUI, W * ScaleUI, H * ScaleUI);
    };
    const auto Label = [&](const FString& Caption, float Left, float Top,
        float Size, FLinearColor Color, float Alignment = 0.f)
    {
        const float TextScale = ScaleUI * Size / FMath::Max(GlyphHeight, 1.f);
        float W, H;
        GetTextSize(Caption, W, H, Font, TextScale);
        const float TextX = Left * ScaleUI - W * Alignment;
        DrawText(Caption, Shadow, TextX + ScaleUI, Top * ScaleUI + ScaleUI, Font, TextScale);
        DrawText(Caption, Color, TextX, Top * ScaleUI, Font, TextScale);
    };

    const auto Clock=[](float Seconds)
    {
        const int32 T=FMath::FloorToInt(Seconds*100.f);
        return FString::Printf(TEXT("%02d:%02d.%02d"),T/6000,T/100%60,T%100);
    };
    const auto Strip=[&](const FString& Text,float Top)
    {
        Box(X-245,Top,490,34,Panel);
        Box(X-245,Top,3,34,Amber);
        Label(Text,X,Top+8,17,Paper,.5f);
    };
    static const TCHAR* Names[]={
        TEXT("VILA"), TEXT("ALVOS MÓVEIS"), TEXT("CASA DE TREINO"),
        TEXT("OBSTÁCULOS"), TEXT("PRECISÃO"), TEXT("ARENA"), TEXT("ARSENAL"), TEXT("PRAÇA")
    };
    static const TCHAR* Mission[]={
        TEXT("Acerte as seis placas espalhadas pela rua."),
        TEXT("Acerte as quatro placas em movimento."),
        TEXT("Abra as duas portas com E e procure as quatro placas."),
        TEXT("Pule a barreira, escale o muro e deslize até a chegada."),
        TEXT("Use V e a roda do mouse ao mirar. Compense o vento e a queda."),
        TEXT("Sobreviva a três ondas. Use as barreiras como cobertura."),
        TEXT("[I]   Escolha arma e equipamento. Siga em frente até a arena."),
        TEXT("Entre por um dos portões. A arena fica depois do arsenal.")
    };
    static const TCHAR* Medals[]={TEXT("—"),TEXT("BRONZE"),TEXT("PRATA"),TEXT("OURO")};
    static const TCHAR* Weapons[]={TEXT("HF-07"),TEXT("HF-09"),TEXT("HF-12")};
    const FLinearColor Warning(1.f,.19f,.085f);
    if (Soldier->ShowingGear())
    {
        const FLinearColor Selected(.105f,.172f,.153f,.94f);
        const FLinearColor Dark(.008f,.014f,.013f,.94f);
        const auto Button=[&](int32 Id,float Left,float Top,float W,float H)
        {
            AddHitBox(FVector2D(Left,Top)*ScaleUI,FVector2D(W,H)*ScaleUI,
                FName(*FString::Printf(TEXT("Pick%d"),Id)),true);
        };
        static const TCHAR* Types[]={TEXT("CARABINA"),TEXT("SUBMETRALHADORA"),TEXT("PRECISÃO")};
        static const TCHAR* GearNames[]={TEXT("[Z]   COLETE"),TEXT("[N]   FACA"),
                                         TEXT("[J]   KIT MÉDICO"),TEXT("[K]   GRANADA")};
        static const TCHAR* Details[]={TEXT("Absorve 50 de dano"),TEXT("Q   Golpe até 2,1 m"),
                                       TEXT("X   Cura 40 de vida"),TEXT("T   1 por partida")};
        Box(X-441,Y-280,882,3,Amber);
        Label(TEXT("ARSENAL     /     EQUIPAMENTO"),X-441,Y-256,23,Paper);
        Label(TEXT("G   ARMA      V   MIRA      B   SILENCIADOR"),X+441,Y-250,15,Amber,1.f);
        for (int32 I=0; I<3; ++I)
        {
            const float Center=X+300.f*(I-1);
            const float Left=Center-141.f;
            const bool bCurrent=Game.Weapon==I;
            Box(Left,Y-200,282,80,bCurrent ? Selected : Dark);
            Box(Left,Y-200,282,3,bCurrent ? Amber : Faint);
            Label(Weapons[I],Center,Y-187,23,bCurrent ? Amber : Paper,.5f);
            Label(Types[I],Center,Y-152,14,Paper,.5f);
            Button(I,Left,Y-200,282,80);
        }
        for (int32 I=0; I<4; ++I)
        {
            const float Center=X+225.f*(I-1.5f);
            const float Left=Center-103.5f;
            const bool bEquipped=(Game.Kit & (1<<I))!=0;
            // The preview meshes live in front of the camera, between the two rows.
            if (!bEquipped) Box(Left,Y-86,207,212,FLinearColor(0.f,0.f,0.f,.45f));
            Box(Left,Y+126,207,92,bEquipped ? Selected : Dark);
            Box(Left,Y+126,207,3,bEquipped ? Amber : Faint);
            Label(GearNames[I],Center,Y+139,17,Paper,.5f);
            Label(Details[I],Center,Y+165,15,Paper,.5f);
            Label(bEquipped ? TEXT("EQUIPADO") : TEXT("EQUIPAR"),Center,Y+192,14,
                  bEquipped ? Amber : Paper,.5f);
            Button(I+3,Left,Y-86,207,304);
        }
        Label(Game.Optic ? TEXT("Mira avançada") : TEXT("Mira padrão"),X-441,Y+243,16,Paper);
        Label(Game.Suppressed ? TEXT("Silenciador instalado") : TEXT("Sem silenciador"),X-441,Y+268,16,Paper);
        Label(Soldier->CanSave() ? TEXT("Seleção salva") : TEXT("Falha ao salvar"),X,Y+256,15,
              Soldier->CanSave() ? Paper : Warning,.5f);
        Box(X+159,Y+237,282,54,Selected);
        Label(TEXT("[ENTER]    PRONTO"),X+300,Y+254,17,Amber,.5f);
        Button(7,X+159,Y+237,282,54);
        return;
    }
    if (Soldier->ShowingMap())
    {
        Box(X-536,Y-310,1072,620,FLinearColor(.006f,.009f,.011f,.96f));
        Box(X-536,Y-310,1072,4,Amber);
        Label(TEXT("SERRA DO SINO     /     MAPA DO TREINO"),X-500,Y-281,23,Paper);
        Label(TEXT("M   FECHAR"),X+495,Y-276,15,Amber,1.f);
        const auto East=[&](float WorldX){return X-140.f+(WorldX+10.f)*4.8f;};
        const auto North=[&](float WorldY){return Y+156.f-WorldY*3.68f;};
        const auto Click=[&](int32 Sector,float Left,float Top,float W,float H,const TCHAR* Prefix)
        {
            AddHitBox(FVector2D(Left,Top)*ScaleUI,FVector2D(W,H)*ScaleUI,
                FName(*FString::Printf(TEXT("%s%d"),Prefix,Sector)),true);
        };
        Box(X-500,Y-234,713,484,FLinearColor(.034f,.053f,.049f,.95f));
        for (int32 I=-80; I<=60; I+=10) Box(East(I),Y-234,.7f,484,Faint);
        for (int32 J=-20; J<=100; J+=10) Box(X-500,North(J),713,.7f,Faint);
        // Widths and ranges in metres. The connected plaza also has its
        // own hit box, so a click can always bring the player to the gates.
        constexpr float Span[]={10,14,15,7,14,18,14,140};
        constexpr float Ends[]={34,103,15,25,103,40,8,-6};
        for (int32 I=0; I<FHFTraining::Sectors; ++I)
        {
            const bool bHere=Game.Stage==I;
            const float Left=East((I==7 ? -10.f : FHFTraining::OriginX(I))-Span[I]*.5f);
            const float Top=North(Ends[I]);
            const float W=Span[I]*4.8f;
            const float H=North(I==7 ? -20.f : I==5 ? 8.f : -6.f)-Top;
            Box(Left,Top,W,H,bHere ? FLinearColor(.54f,.27f,.042f) : FLinearColor(.09f,.16f,.14f));
            Box(Left,Top,W,2,bHere ? Amber : Paper);
            Label(FString::FromInt(I+1),Left+W*.5f,Top+6,16,Paper,.5f);
            Click(I,Left,Top,W,H,TEXT("Zone"));
            const float Row=Y-214+I*53;
            if (bHere) Box(X+233,Row-8,276,37,Faint);
            Label(FString::Printf(TEXT("[%d]"),I+1),X+248,Row,17,Amber);
            Label(Names[I],X+295,Row,17,Paper);
            Click(I,X+233,Row-8,276,37,TEXT("List"));
        }
        const float PlayerX=East(Game.X+FHFTraining::OriginX(Game.Stage));
        const float PlayerY=North(Game.Y+FHFTraining::OriginY(Game.Stage));
        const FVector Heading=Soldier->GetControlRotation().Vector().GetSafeNormal2D();
        DrawLine(PlayerX*ScaleUI,PlayerY*ScaleUI,(PlayerX+Heading.Y*19)*ScaleUI,
                 (PlayerY-Heading.X*19)*ScaleUI,Amber,2.f*ScaleUI);
        Box(PlayerX-6,PlayerY-6,12,12,Shadow);
        Box(PlayerX-4,PlayerY-4,8,8,Amber);
        Label(TEXT("Clique em um setor ou use 1–8. A praça liga os portões e o arsenal dá acesso à arena."),
              X,Y+266,17,Paper,.5f);
        return;
    }
    if (Soldier->ShowingHelp())
    {
        Box(X-380,Y-285,760,570,FLinearColor(.006f,.009f,.011f,.96f));
        Box(X-380,Y-285,760,4,Amber);
        Label(TEXT("SERRA DO SINO"),X-345,Y-256,24,Paper);
        Label(TEXT("TAB   FECHAR"),X+345,Y-250,15,Amber,1.f);
        Label(TEXT("M   MAPA     /     8   PRAÇA"),X-345,Y-200,14,Amber);
        Label(TEXT("TEMPO"),X+36,Y-200,14,Paper,1.f);
        Label(TEXT("PONTOS"),X+172,Y-200,14,Paper,1.f);
        Label(TEXT("MEDALHA"),X+344,Y-200,14,Paper,1.f);
        for (int32 Stage=0; Stage<7; ++Stage)
        {
            const float Top=Y-170+Stage*34;
            if (Stage==Game.Stage && !Game.Exploring) Box(X-353,Top-6,703,30,Faint);
            Label(FString::Printf(TEXT("[%d]    %s"),Stage+1,Names[Stage]),X-345,Top,17,Paper);
            if (Stage==6) Label(TEXT("PRÁTICA LIVRE"),X+344,Top,15,Amber,1.f);
            else if (Career->Medals[Stage])
            {
                Label(Clock(Career->BestTimes[Stage]),X+36,Top,16,Paper,1.f);
                Label(FString::FromInt(Career->Records[Stage]),X+172,Top,16,Paper,1.f);
                Label(Medals[Career->Medals[Stage]],X+344,Top,16,Amber,1.f);
            }
        }
        Box(X-345,Y+78,690,1,Faint);
        Label(TEXT("WASD  mover      Shift  correr      Espaço  pular      Ctrl  deslizar"),X-345,Y+94,16,Paper);
        Label(TEXT("Mouse  atirar e mirar     R  recarregar     E  equipar, abrir e escalar"),X-345,Y+121,16,Paper);
        Label(TEXT("Roda do mouse ao mirar  ajustar zoom da HF-07 e da HF-12"),X-345,Y+148,16,Paper);
        Label(TEXT("G  arma      V  mira      B  silenciador      H  explorar a vila"),X-345,Y+175,16,Paper);
        Label(TEXT("C  chuva      L  clima e horário      F  reiniciar      Enter  avançar"),X-345,Y+202,16,Paper);
        Label(TEXT("I  equipamento no arsenal     Q  faca     X  kit médico     T  granada"),X-345,Y+226,16,Paper);
        Label(Soldier->CanSave() ? TEXT("Medalhas e recordes ficam salvos neste dispositivo.") :
            TEXT("Falha ao salvar. O progresso atual só está disponível nesta sessão."),
            X-345,Y+257,15,Soldier->CanSave()?Amber:Warning);
        return;
    }

    if (!Soldier->Caption().IsEmpty()) Strip(Soldier->Caption(),104);
    if (Game.Exploring) return;
    const bool bCourse=Game.Stage==3;
    const bool bWorkshop=Game.Stage==6;
    const bool bPlaza=Game.Stage==FHFTraining::Plaza;
    const bool bBots=Game.Stage==5;
    const FString AccuracyText=FString::Printf(TEXT("%d%%"),Game.Accuracy());

    if (Game.Status)
    {
        const bool bSuccess=Game.Status==1;
        const FLinearColor Accent=bSuccess?Amber:Warning;
        Box(0,0,Width,Height,FLinearColor(0.f,0.f,0.f,.31f));
        Box(X-294,Y-175,588,350,FLinearColor(.007f,.012f,.012f,.94f));
        Box(X-294,Y-175,588,3,Accent);
        Label(bSuccess ? (Career->Graduated()?TEXT("CURSO COMPLETO"):TEXT("ETAPA CONCLUÍDA")) :
            TEXT("TREINO INTERROMPIDO"),X,Y-146,20,Accent,.5f);
        Label(Clock(Game.Seconds),X,Y-108,49,Paper,.5f);
        if (bSuccess)
        {
            Label(FString::Printf(TEXT("%s    /    %d PONTOS"),Medals[Game.Medal()],Game.Score()),
                X,Y-39,22,Amber,.5f);
            const FString Stats=bCourse ? TEXT("Percurso concluído") :
                FString::Printf(TEXT("%d disparos    /    %s de precisão"),Game.Shots,*AccuracyText);
            Label(Stats,X,Y-3,17,Paper,.5f);
            const FString Record=Soldier->IsRecord() ? TEXT("Novo recorde de pontos") :
                FString::Printf(TEXT("Recorde de %d pontos"),Career->Records[Game.Stage]);
            Label(Soldier->CanSave() ? Record : FString(TEXT("Não foi possível salvar este resultado.")),
                X,Y+29,16,Soldier->CanSave()?Amber:Warning,.5f);
        }
        else
        {
            Label(FString::Printf(TEXT("ONDA %d    /    %d DE %d ROBÔS"),Game.Wave,Game.Hits,Game.Goal),
                X,Y-35,19,Paper,.5f);
            Label(TEXT("Mantenha-se em movimento e experimente outra arma."),X,Y+8,16,Paper,.5f);
        }
        Box(X-255,Y+69,510,1,Faint);
        Label(bSuccess ? (bBots ? TEXT("[ENTER]  ABRIR ARSENAL") : TEXT("[ENTER]  PRÓXIMA ETAPA")) :
            TEXT("[F]  TENTAR DE NOVO"),X,Y+88,18,Accent,.5f);
        Label(bSuccess?TEXT("WASD   continuar a pé      F   repetir      M   mapa"):TEXT("[TAB]  Etapas e recordes"),
            X,Y+127,15,Paper,.5f);
        return;
    }

    if (Game.DamageLeft>0.f)
    {
        const FLinearColor Red(.85f,.018f,.007f,Game.DamageLeft*1.6f);
        Box(0,0,Width,9,Red);Box(0,Height-9,Width,9,Red);
        Box(0,0,9,Height,Red);Box(Width-9,0,9,Height,Red);
    }
    if (bPlaza)
    {
        int32 Gate=0;
        float Nearest=1000.f;
        for (int32 I=0; I<7; ++I)
        {
            if (I==FHFTraining::Arena) continue;
            const float Offset=FMath::Abs(FHFTraining::OriginX(I)-Game.X);
            if (Offset<Nearest) {Nearest=Offset;Gate=I;}
        }
        const float Distance=FMath::Sqrt(Nearest*Nearest+FMath::Square(Game.Y+6.f));
        Box(34,32,314,57,Panel);
        Box(34,32,3,57,Amber);
        Label(TEXT("PRAÇA   /   PORTÃO MAIS PRÓXIMO"),51,41,14,Paper);
        Label(FString::Printf(TEXT("%s     %.0f m"),Names[Gate],Distance),51,61,17,Amber);
    }
    else
    {
        Box(34,32,274,57,Panel);
        Box(34,32,3,57,Amber);
        Label(FString::Printf(TEXT("%02d    %s"),Game.Stage+1,Names[Game.Stage]),51,42,15,Paper);
        const FString Count=bWorkshop ? FString::Printf(TEXT("%d"),Game.Hits) :
            FString::Printf(TEXT("%d / %d"),Game.Hits,Game.Goal);
        Label(Count,290,40,19,Amber,1.f);
        const float Cell=240.f/FMath::Max(Game.Goal,1);
        for (int32 I=0; I<Game.Goal; ++I)
            Box(52+I*Cell,72,Cell-3,4,I<Game.Hits?Amber:Faint);

        Box(Width-260,32,226,57,Panel);
        Label(TEXT("TEMPO"),Width-244,39,13,Paper);
        Label(Clock(Game.Seconds),Width-244,57,20,Amber);
        Label(bCourse ? TEXT("DISTÂNCIA") : TEXT("PRECISÃO"),Width-49,39,13,Paper,1.f);
        Label(bCourse ? FString::Printf(TEXT("%.1f m"),FMath::Max(0.f,Game.Y)) : AccuracyText,
              Width-49,57,20,Paper,1.f);

    }
    if (bBots)
    {
        const int32 Threat=Game.Threat();
        if (Threat>=0)
            Strip(FString::Printf(TEXT("%s na sua direção. Procure cobertura!"),
                Weapons[Game.Target(Threat).Gun]),Y+102);
        Box(34,99,274,46,Panel);
        Label(FString::Printf(TEXT("ONDA %d / 3"),Game.Wave),52,105,15,Amber);
        Label(FString::Printf(TEXT("VIDA  %d"),Game.Health),290,105,15,Paper,1.f);
        Box(52,131,238,4,Faint);
        Box(52,131,2.38f*Game.Health,4,Game.Health<35 ? Warning : Amber);
        const FLinearColor Shield(.31f,.77f,1.f);
        Box(34,145,274,101,Panel);
        Label((Game.Kit & 1) ? FString::Printf(TEXT("COLETE   %d / 50"),Game.Armor) :
              FString(TEXT("SEM COLETE")),52,149,15,Shield);
        Box(52,174,238,4,Faint);
        Box(52,174,4.76f*Game.Armor,4,Shield);
        Label((Game.Kit & 2) ? TEXT("[Q]  FACA") : TEXT("SEM FACA"),52,191,14,Paper);
        Label((Game.Kit & 4) ? (Game.Meds ? TEXT("[X]  KIT   +40") : TEXT("KIT USADO")) :
              TEXT("SEM KIT"),290,191,14,Game.Meds ? Amber : Paper,1.f);
        if (Game.Fuse>0.f)
        {
            const float Dist=FMath::Sqrt(FMath::Square(Game.GrenadeX-Game.X)+
                                         FMath::Square(Game.GrenadeY-Game.Y)+
                                         FMath::Square(Game.GrenadeZ-Game.Z-.55f*Game.Eye));
            const bool bClose=Dist<FHFTraining::BlastRadius;
            Label(bClose ? TEXT("AFASTE-SE!") : TEXT("GRANADA"),52,217,14,bClose ? Warning : Amber);
            Label(FString::Printf(TEXT("%.1f m    %.1f s"),Dist,Game.Fuse),290,217,14,Paper,1.f);
        }
        else Label((Game.Kit & FHFTraining::Grenade) ?
            (Game.Grenades ? TEXT("[T]  GRANADA    1") : Game.Toss>0.f ? TEXT("LANÇANDO GRANADA") :
             TEXT("GRANADA USADA")) : TEXT("SEM GRANADA"),52,217,14,Game.Grenades ? Amber : Paper);
    }
    if (!Game.Running || bWorkshop || bPlaza)
    {
        Box(X-383,Height-116,766,84,Panel);
        Label(Game.Stage==4 && Game.Weapon==1 ? TEXT("Troque de arma com G para ajustar o zoom.") :
            Mission[Game.Stage],X,Height-101,18,Amber,.5f);
        Label(bBots ? TEXT("M  mapa    Q  faca    X  kit médico    T  granada    TAB  controles") :
            TEXT("M  mapa    G  arma    V  mira    B  silenciador    H  explorar    TAB  controles"),
            X,Height-67,15,Paper,.5f);
    }
    else Label(TEXT("[M]  Mapa     [TAB]  Controles"),36,Height-58,15,Paper);

    if (Game.Prompt)
    {
        static const TCHAR* Hints[]={TEXT(""),TEXT("[E]   Abrir porta"),TEXT("[E]   Fechar porta"),
            TEXT("[ESPAÇO]   Pular"),TEXT("[E]   Escalar"),TEXT("[CTRL]   Deslizar")};
        if (Game.Prompt==6)
            Strip(FString::Printf(TEXT("[E]   Equipar %s e abrir arsenal"),Weapons[Soldier->DisplayWeapon()]),Y+102);
        else if (Game.Prompt>0 && Game.Prompt<static_cast<int32>(UE_ARRAY_COUNT(Hints)))
            Strip(Hints[Game.Prompt],Y+102);
    }
    if (bCourse) return;
    Box(Width-222,Height-120,188,88,Panel);
    Label(FString::Printf(TEXT("%s%s"),Weapons[Game.Weapon],
          Game.Suppressed?TEXT("   /   SIL."):TEXT("")),Width-50,Height-113,14,Paper,1.f);
    Label(FString::Printf(TEXT("%.1fx"),Game.Zoom()),Width-207,Height-85,17,Amber);
    Label(FString::Printf(TEXT("%02d"),Game.Rounds),Width-98,Height-96,34,
        Game.Rounds<4 ? Amber : Paper,1.f);
    Label(FString::Printf(TEXT("/ %d"),Game.Capacity()),Width-50,Height-80,15,Paper,1.f);
    const float Slot=158.f/Game.Capacity();
    for (int32 I=0; I<Game.Capacity(); ++I)
        Box(Width-207+I*Slot,Height-48,Slot-2,5,I<Game.Rounds?Amber:Faint);

    const float Zoom=Soldier->GetAimAlpha();
    if (Game.Stage==4)
    {
        Box(34,99,274,139,Panel);
        Label(FString::Printf(TEXT("VENTO  %.1f m/s   >"),Game.Wind),51,111,16,Amber);
        Label(TEXT("ALVO      DESVIO       QUEDA"),51,139,14,Paper);
        for (int32 I=0; I<3; ++I)
        {
            const auto Mark=Game.Target(I);
            const float D=FMath::Sqrt(FMath::Square(Mark.X-Game.X)+FMath::Square(Mark.Y-Game.Y));
            const float Top=163.f+22.f*I;
            Label(FString::Printf(TEXT("%.0f m"),D),51,Top,15,Paper);
            Label(FString::Printf(TEXT("%.2f m"),Game.Drift(D)),127,Top,15,Paper);
            Label(FString::Printf(TEXT("%.2f m"),Game.Drop(D)),219,Top,15,Paper);
        }
        Label(Game.Optic ? TEXT("Mira avançada") : TEXT("[V]  Mira avançada"),36,246,15,Amber);
    }
    if (Game.Heal>0.f)
    {
        Label(TEXT("USANDO KIT MÉDICO"),X,Y+62,14,Paper,.5f);
        Box(X-60,Y+85,120,3,Shadow);
        Box(X-60,Y+85,120*(1.f-Game.Heal/FHFTraining::HealDuration),3,Amber);
        return;
    }
    if (Game.ReloadLeft>0.f || Game.AttachmentLeft>0.f)
    {
        const bool bThreading=Game.AttachmentLeft>0.f;
        const float Remaining=bThreading ? Game.AttachmentLeft/FHFTraining::AttachmentDuration :
            Game.ReloadLeft/FHFTraining::ReloadDuration;
        Label(bThreading ? (Game.Suppressed ? TEXT("REMOVENDO SILENCIADOR") : TEXT("INSTALANDO SILENCIADOR")) :
            TEXT("RECARREGANDO"),X,Y+62,14,Paper,.5f);
        Box(X-60,Y+85,120,3,Shadow);
        Box(X-60,Y+85,120*(1.f-Remaining),3,Amber);
        return;
    }
    if (!Game.Rounds) Label(TEXT("[R]  RECARREGAR"),X,Y+62,16,Amber,.5f);

    const float Gap=4.f+Game.Recoil*6.f;
    if (Zoom<.92f)
    {
        const float Arm=7.f*(1.f-Zoom);
        for (int32 Sign : {-1,1})
        {
            const float Start=Sign<0 ? -Gap-Arm : Gap;
            Box(X+Start-1,Y-2,Arm+2,4,Shadow);
            Box(X-2,Y+Start-1,4,Arm+2,Shadow);
            Box(X+Start,Y-1,Arm,2,Paper);
            Box(X-1,Y+Start,2,Arm,Paper);
        }
    }
    Box(X-2,Y-2,4,4,Shadow);
    Box(X-1,Y-1,2,2,Amber);
    if (Game.HitLeft>0.f)
    {
        FLinearColor Marker=Amber;
        Marker.A=FMath::Min(1.f,Game.HitLeft/.14f);
        for (int32 A : {-1,1})
        for (int32 B : {-1,1})
            DrawLine((X+8*A)*ScaleUI,(Y+8*B)*ScaleUI,(X+16*A)*ScaleUI,(Y+16*B)*ScaleUI,Marker,3.f*ScaleUI);
    }
}

void AHFHUD::NotifyHitBoxClick(FName BoxName)
{
    Super::NotifyHitBoxClick(BoxName);
    const FString Name=BoxName.ToString();
    if (Name.StartsWith(TEXT("Pick")))
    {
        if (auto* Soldier=Cast<AHFCharacter>(GetOwningPawn()))
            if (Soldier->ShowingGear()) Soldier->Pick(FCString::Atoi(*Name.Mid(4)));
        return;
    }
    if (!Name.StartsWith(TEXT("Zone")) && !Name.StartsWith(TEXT("List"))) return;
    if (auto* Soldier=Cast<AHFCharacter>(GetOwningPawn())) Soldier->Visit(FCString::Atoi(*Name.Mid(4)));
}
