#include "HFHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "HFCharacter.h"

void AHFHUD::DrawHUD()
{
    Super::DrawHUD();
    const AHFCharacter* Soldier = Cast<AHFCharacter>(GetOwningPawn());
    if (!Soldier || Soldier->IsExploring() || !Canvas || !GEngine) return;

    const FHFDrill& Game = Soldier->GetDrill();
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

    const int32 Centiseconds = FMath::FloorToInt(Game.Seconds * 100.f);
    const FString TimeText = FString::Printf(TEXT("%02d:%02d.%02d"),
        Centiseconds / 6000, Centiseconds / 100 % 60, Centiseconds % 100);
    const FString AccuracyText = FString::Printf(TEXT("%d%%"), Game.Accuracy());

    if (!Game.TargetCount)
    {
        Label(TEXT("Aguardando os alvos da vila"), X, Y + 42, 18, Paper, 0.5f);
        return;
    }
    if (Game.Finished())
    {
        Box(0, 0, Width, Height, FLinearColor(0.f, 0.f, 0.f, 0.25f));
        Box(X - 268, Y - 129, 536, 258, FLinearColor(0.007f, 0.012f, 0.012f, 0.92f));
        Box(X - 268, Y - 129, 536, 3, Amber);
        Label(TEXT("TREINO CONCLUÍDO"), X, Y - 103, 19, Amber, 0.5f);
        Label(TimeText, X, Y - 72, 53, Paper, 0.5f);
        Label(FString::Printf(TEXT("%d alvos     /     %d disparos     /     %s de precisão"),
            Game.Hits, Game.Shots, *AccuracyText), X, Y + 3, 18, Paper, 0.5f);
        Box(X - 208, Y + 47, 416, 1, Faint);
        Label(TEXT("[F]   JOGAR DE NOVO"), X, Y + 73, 18, Amber, 0.5f);
        return;
    }

    Box(34, 32, 204, 57, Panel);
    Box(34, 32, 3, 57, Amber);
    Label(TEXT("ALVOS"), 52, 43, 16, Paper);
    Label(FString::Printf(TEXT("%02d / %02d"), Game.Hits, Game.TargetCount),
        221, 40, 21, Amber, 1.f);
    const float Cell = 172.f / Game.TargetCount;
    for (int32 Index = 0; Index < Game.TargetCount; ++Index)
        Box(52 + Index * Cell, 72, Cell - 3, 4, Index < Game.Hits ? Amber : Faint);

    Box(Width - 260, 32, 226, 57, Panel);
    Label(TEXT("TEMPO"), Width - 244, 39, 13, Paper);
    Label(TimeText, Width - 244, 57, 20, Amber);
    Label(TEXT("PRECISÃO"), Width - 49, 39, 13, Paper, 1.f);
    Label(AccuracyText, Width - 49, 57, 20, Paper, 1.f);

    Box(Width - 197, Height - 104, 163, 72, Panel);
    Label(FString::Printf(TEXT("%02d"), Game.Rounds),
        Width - 105, Height - 97, 37, Game.Rounds < 4 ? Amber : Paper, 1.f);
    Label(FString::Printf(TEXT("/ %d"), FHFDrill::Capacity),
        Width - 51, Height - 80, 16, Paper, 1.f);
    for (int32 Index = 0; Index < FHFDrill::Capacity; ++Index)
        Box(Width - 181 + Index * 11, Height - 48, 8, 5, Index < Game.Rounds ? Amber : Faint);

    if (!Game.Running)
    {
        Box(X - 408, Height - 115, 816, 83, Panel);
        Label(FString::Printf(TEXT("Acerte as %d placas. Mova-se ou atire para começar."),
            Game.TargetCount), X, Height - 101, 19, Amber, 0.5f);
        Label(TEXT("WASD  mover     Shift  correr     Espaço  pular     Mouse  atirar e mirar     R  recarregar     F  reiniciar     H  explorar"),
            X, Height - 67, 15, Paper, 0.5f);
    }

    if (Game.Reloading())
    {
        Label(TEXT("RECARREGANDO"), X, Y + 62, 14, Paper, 0.5f);
        Box(X - 60, Y + 85, 120, 3, Shadow);
        Box(X - 60, Y + 85, 120 * (1.f - Game.ReloadLeft / FHFDrill::ReloadSeconds), 3, Amber);
    }
    else if (!Game.Rounds)
    {
        Label(TEXT("[R]  RECARREGAR"), X, Y + 62, 16, Amber, 0.5f);
    }

    const float Hip = 1.f - Soldier->GetAimAlpha();
    const float Gap = 4.f + Soldier->GetRecoil() * 6.f;
    if (Hip > 0.1f && !Game.Reloading())
    {
        const float Arm = 7.f * Hip;
        for (int32 Sign : {-1, 1})
        {
            const float Start = Sign < 0 ? -Gap - Arm : Gap;
            Box(X + Start - 1, Y - 2, Arm + 2, 4, Shadow);
            Box(X - 2, Y + Start - 1, 4, Arm + 2, Shadow);
            Box(X + Start, Y - 1, Arm, 2, Paper);
            Box(X - 1, Y + Start, 2, Arm, Paper);
        }
    }
    Box(X - 2, Y - 2, 4, 4, Shadow);
    Box(X - 1, Y - 1, 2, 2, Amber);
    if (Game.HitLeft > 0.f)
    {
        FLinearColor Marker = Amber;
        Marker.A = FMath::Sqrt(Game.HitLeft / FHFDrill::HitSeconds);
        for (int32 AxisX : {-1, 1})
        for (int32 AxisY : {-1, 1})
            DrawLine((X + 8 * AxisX) * ScaleUI, (Y + 8 * AxisY) * ScaleUI,
                (X + 16 * AxisX) * ScaleUI, (Y + 16 * AxisY) * ScaleUI, Marker, 3.f * ScaleUI);
    }
}
