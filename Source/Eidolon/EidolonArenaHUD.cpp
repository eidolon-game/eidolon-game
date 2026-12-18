#include "EidolonArenaHUD.h"
#include "UI/EidolonDescentLayout.h"
#include "EidolonCharacter.h"
#include "EidolonGameMode.h"
#include "EidolonCampaignSubsystem.h"
#include "Engine/GameInstance.h"
#include "EidolonArenaEnemy.h"
#include "Engine/Canvas.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

void AEidolonArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Player = Cast<AEidolonCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
    if (!Canvas || !Player) return;
    const auto* GM = GetWorld()->GetAuthGameMode<AEidolonGameMode>();
    if (GM && GM->UsesFirstDescentHUD())
    {
        DrawFirstDescent(*Player, *GM);
        return;
    }
    int32 Remaining = 0;
    for (TActorIterator<AEidolonArenaEnemy> It(GetWorld()); It; ++It)
        if (!It->IsActorBeingDestroyed()) ++Remaining;
    DrawText(TEXT("EIDOLON | Campaign graybox"), FLinearColor::White, 30, 24);
    DrawRect(FLinearColor(0.12f,0.12f,0.12f),30,60,250,18);
    DrawRect(FLinearColor(0.75f,0.12f,0.12f),30,60,250*Player->GetHealthFraction(),18);
    DrawRect(FLinearColor(0.12f,0.12f,0.12f),30,86,250,12);
    DrawRect(FLinearColor(0.2f,0.8f,0.35f),30,86,250*Player->GetStaminaFraction(),12);
    DrawText(FString::Printf(TEXT("Enemies: %d"), Remaining), FLinearColor::White,30,110);
    DrawText(TEXT("WASD / stick | LMB / RB light | RMB / RT heavy | Q / B dodge | F / LB block"), FLinearColor::White,30,Canvas->ClipY-55);
    if (GM)
    {
        DrawText(GM->GetNarrative(), FLinearColor::White,30,145);
        DrawText(GM->GetDialogue(), FLinearColor::White,30,320);
        DrawText(GM->GetPrompt(), FLinearColor::Yellow,30,205);
    }
    if (auto* GI = GetWorld()->GetGameInstance())
        if (auto* C = GI->GetSubsystem<UEidolonCampaignSubsystem>())
        {
            const auto Chapter = C->CurrentChapter();
            DrawText(Chapter.Objective, FLinearColor::White,30,170);
            if (GM && GM->ShowsArenaObjectiveCounter())
                DrawText(FString::Printf(TEXT("Rank %s | Level %d | Objective %d/%d"), *C->GetRank().ToString(), C->GetLevel(), C->GetObjectiveCount(), Chapter.Target), FLinearColor::White,30,235);
            if (Chapter.Id == 6 || Chapter.Id == 20) DrawText(TEXT("M / R3: optional memory objective"), FLinearColor::Yellow,30,350);
            if (GM && GM->ShowsArenaObjectiveCounter() && (Chapter.Id == 4 || Chapter.Id == 23))
                DrawText(FString::Printf(TEXT("Floor %d/100"), C->GetFloor(Chapter.Id == 23)), FLinearColor::White,30,260);
        }
    if (Player->IsDefeated()) DrawText(TEXT("DEFEATED - R / Y to reload checkpoint"), FLinearColor::Red,30,290,nullptr,1.5f);
}

void AEidolonArenaHUD::DrawFirstDescent(const AEidolonCharacter& Player, const AEidolonGameMode& Mode)
{
    const bool bItalian = FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("it");
    if (Player.HasReferenceCamera() && !Player.IsReadingMenu()) return;
    if (Canvas->ClipX <= 0 || Canvas->ClipY <= 0) return;
    const auto Grid = EidolonLayout::Arrange(Canvas->ClipX,Canvas->ClipY);
    const float Scale = Grid.Scale;
    const float Unit = 23.f * Scale;
    const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(20,22,25));
    const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(200,167,106));
    const FLinearColor Ivory = FLinearColor::FromSRGBColor(FColor(242,232,213));
    float FontWidth = 0.f, FontHeight = 0.f;
    GetTextSize(TEXT("Ag"),FontWidth,FontHeight,nullptr,1.f);
    if (FontHeight <= 0.f) return;
    const float BodyScale = 16.f*Scale/FontHeight;
    const auto Label = [this, BodyScale](const FString& Text, float X, float Y, FLinearColor Tint, float MaxWidth)
    {
        float W = 0.f, H = 0.f;
        GetTextSize(Text, W, H, nullptr, BodyScale);
        const float Fit = W > MaxWidth ? MaxWidth / W : 1.f;
        DrawText(Text, Tint, X, Y, nullptr, BodyScale * Fit);
    };

    const float Middle = Canvas->ClipX / 2.f;
    const float Width = Grid.Width;
    if (Player.IsReadingMenu())
    {
        const float Panel = 590.f*Scale, X = Middle-Panel/2.f, Y = Canvas->ClipY/2.f - 121.f*Scale;
        DrawRect(FLinearColor(0.f,0.f,0.f,.58f),0,0,Canvas->ClipX,Canvas->ClipY);
        DrawRect(Ink,X,Y,Panel,242.f*Scale);
        DrawRect(Gold,X,Y,Panel,3.f*Scale);
        const auto Row = [&](int32 Line, const FString& Text, FLinearColor Tint)
        {
            Label(Text, X+24.f*Scale,Y+(23.f+Line*39.f)*Scale,Tint,Panel-48.f*Scale);
        };
        Row(0,bItalian ? TEXT("EIDOLON    /    PAUSA") : TEXT("EIDOLON    /    PAUSED"),Gold);
        Row(1,bItalian ? TEXT("P / Menu        Riprendi") : TEXT("P / Menu        Resume"),Ivory);
        Row(2,FString(bItalian ? TEXT("Tab / View     Sottotitoli    ") : TEXT("Tab / View     Subtitles    "))
            + FString::FromInt(Player.GetCaptionPercent()) + TEXT("%"),Ivory);
        const TCHAR* Choice = Player.ClearsBlockedView() ? (bItalian ? TEXT("Sì") : TEXT("On")) : (bItalian ? TEXT("No") : TEXT("Off"));
        Row(3,FString(bItalian ? TEXT("H / LT             Nascondi Kael se copre il nemico    ") :
            TEXT("H / LT             Hide Kael if he blocks the enemy    ")) + Choice,Ivory);
        Row(4,bItalian ? TEXT("Le opzioni si applicano subito.") : TEXT("Changes apply immediately."),Gold);
        return;
    }
    // Bars use separate labels and current values so color is never the only cue.
    DrawRect(Ink, Grid.Left, Grid.Top, 305.f*Scale, 3.f*Unit);
    const auto Meter = [&](int32 Row, const TCHAR* Name, float Value, FLinearColor Color)
    {
        const float Top = Grid.Top + (.33f + Row*1.25f)*Unit;
        Label(Name, Grid.Left + 12.f*Scale, Top, Ivory, 100.f*Scale);
        const float X = Grid.Left + 114.f*Scale;
        DrawRect(FLinearColor(.12f,.12f,.12f), X, Top + .22f*Unit, 132.f*Scale, .37f*Unit);
        DrawRect(Color, X, Top + .22f*Unit, 132.f*Scale*Value, .37f*Unit);
        Label(FString::FromInt(FMath::RoundToInt(100.f*Value)), X+144.f*Scale, Top, Ivory, 39.f*Scale);
    };
    Meter(0, bItalian ? TEXT("Salute") : TEXT("Health"), Player.GetHealthFraction(), FLinearColor::FromSRGBColor(FColor(214,107,112)));
    Meter(1, bItalian ? TEXT("Vigore") : TEXT("Stamina"), Player.GetStaminaFraction(), FLinearColor::FromSRGBColor(FColor(142,187,145)));

    FString Bearing;
    if (const AActor* Destination = Mode.FirstDescentDestination(); IsValid(Destination))
    {
        const FVector Delta = Destination->GetActorLocation() - Player.GetActorLocation();
        const double Angle = FRotator::NormalizeAxis(Delta.Rotation().Yaw - Player.GetControlRotation().Yaw);
        const TCHAR* Direction = FMath::Abs(Angle) > 140.0 ? (bItalian ? TEXT("Dietro") : TEXT("Behind")) :
            Angle < -24.0 ? (bItalian ? TEXT("Sinistra") : TEXT("Left")) :
            Angle > 24.0 ? (bItalian ? TEXT("Destra") : TEXT("Right")) :
            (bItalian ? TEXT("Avanti") : TEXT("Ahead"));
        Bearing = FString::Printf(TEXT("%s  %.1f m"), Direction, Delta.Size2D() / 100.0);
    }
    const float Left = Grid.CardX, TopCard = Grid.CardY;
    DrawRect(Ink, Left, TopCard, Width, 3.7f*Unit);
    Label(Mode.GetPrompt(), Left+12.f*Scale, TopCard+.42f*Unit, Gold, Width-24.f*Scale);
    Label(Bearing, Left+12.f*Scale, TopCard+2.10f*Unit, Ivory, Width-350.f*Scale);
    Label(bItalian ? TEXT("P / Menu  Pausa") : TEXT("P / Menu  Pause"),
          Left+Width-326.f*Scale, TopCard+2.10f*Unit, Ivory, 136.f*Scale);
    Label(bItalian ? TEXT("E / X  Interagisci") : TEXT("E / X  Interact"),
          Left+Width-182.f*Scale, TopCard+2.10f*Unit, Ivory, 170.f*Scale);

    const float Bottom = Grid.Bottom;
    const FString Help = Player.IsDefeated()
        ? (bItalian ? TEXT("Sconfitta   |   R / Y  Riprendi dal salvataggio") : TEXT("Defeated   |   R / Y  Retry checkpoint"))
        : (bItalian ? TEXT("Mouse SX / RB  Leggero     Mouse DX / RT  Pesante     Q / B  Schiva     F / LB  Para")
                    : TEXT("LMB / RB  Light     RMB / RT  Heavy     Q / B  Dodge     F / LB  Block"));
    DrawRect(Ink, Middle-Width/2.f, Bottom-1.6f*Unit, Width, 1.6f*Unit);
    Label(Help, Middle-Width/2.f+14.f*Scale, Bottom-1.2f*Unit, Gold, Width-28.f*Scale);

    const float LetterHeight = 22.f*Scale*Player.GetCaptionPercent()/100.f;
    const float Step = LetterHeight + 8.f*Scale;
    const float CaptionScale = LetterHeight/FontHeight;
    TArray<FString> Words;
    Mode.GetDialogue().ParseIntoArrayWS(Words);
    TArray<FString> Lines;
    FString Line;
    for (const FString& Word : Words)
    {
        const FString Candidate = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
        float W = 0.f, H = 0.f;
        GetTextSize(Candidate, W, H, nullptr, CaptionScale);
        if (!Line.IsEmpty() && W > Width - 36.f*Scale)
        {
            Lines.Add(Line);
            Line = Word;
        }
        else Line = Candidate;
    }
    if (!Line.IsEmpty()) Lines.Add(Line);
    for (int32 Index = 0; Index < Lines.Num(); ++Index)
    {
        const float Top = Bottom - 2.f*Unit - Step*(Lines.Num()-Index);
        DrawRect(Ink, Middle-Width/2.f, Top, Width, Step);
        DrawText(Lines[Index], Ivory, Middle-Width/2.f+16.f*Scale,
                 Top+4.f*Scale, nullptr, CaptionScale);
    }
}
