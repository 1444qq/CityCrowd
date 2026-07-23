#include "CityCrowdHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "CrowdManager.h"
#include "Kismet/GameplayStatics.h"

ACityCrowdHUD::ACityCrowdHUD()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ACityCrowdHUD::BeginPlay()
{
    Super::BeginPlay();
}

void ACityCrowdHUD::DrawHUD()
{
    Super::DrawHUD();

    DrawCrosshair();
    DrawGameTime();
    DrawStats();
    DrawDistrictInfo();
    DrawPlayerInfo();
    DrawQuestTracker();
    DrawInteractionPrompt();
}

void ACityCrowdHUD::UpdateHUDData(int32 InNPCs, int32 InVehicles, float InFPS,
                                    float InGameTime, const FString& InDistrict,
                                    int32 InMoney, const TArray<FString>& InActiveQuests)
{
    ActiveNPCs = InNPCs;
    ActiveVehicles = InVehicles;
    CurrentFPS = InFPS;
    GameTime = InGameTime;
    CurrentDistrict = InDistrict;
    PlayerMoney = InMoney;
    ActiveQuestNames = InActiveQuests;
}

void ACityCrowdHUD::DrawGameTime()
{
    if (!Canvas) return;

    int32 Hours = FMath::FloorToInt(GameTime);
    int32 Minutes = FMath::FloorToInt((GameTime - Hours) * 60.0f);
    FString TimeStr = FString::Printf(TEXT("%02d:%02d"), Hours, Minutes);

    // 时间段标识
    FString PeriodStr;
    if (GameTime >= 5 && GameTime < 8) PeriodStr = TEXT("清晨");
    else if (GameTime >= 8 && GameTime < 10) PeriodStr = TEXT("早高峰");
    else if (GameTime >= 10 && GameTime < 12) PeriodStr = TEXT("上午");
    else if (GameTime >= 12 && GameTime < 14) PeriodStr = TEXT("午餐");
    else if (GameTime >= 14 && GameTime < 17) PeriodStr = TEXT("下午");
    else if (GameTime >= 17 && GameTime < 19) PeriodStr = TEXT("晚高峰");
    else if (GameTime >= 19 && GameTime < 22) PeriodStr = TEXT("傍晚");
    else PeriodStr = TEXT("夜晚");

    // 时间显示（右上角）
    float X = Canvas->SizeX - 200.0f;
    float Y = 20.0f;

    FCanvasTextItem TimeItem(FVector2D(X, Y), FText::FromString(TimeStr), GEngine->GetLargeFont(), TextColor);
    TimeItem.Scale = FVector2D(FontScale * 1.5f, FontScale * 1.5f);
    TimeItem.EnableShadow(FLinearColor::Black);
    Canvas->DrawItem(TimeItem);

    FCanvasTextItem PeriodItem(FVector2D(X, Y + 40.0f), FText::FromString(PeriodStr), GEngine->GetMediumFont(), HighlightColor);
    PeriodItem.Scale = FVector2D(FontScale, FontScale);
    PeriodItem.EnableShadow(FLinearColor::Black);
    Canvas->DrawItem(PeriodItem);
}

void ACityCrowdHUD::DrawStats()
{
    if (!Canvas) return;

    float X = 20.0f;
    float Y = 20.0f;
    float LineHeight = 25.0f;

    auto DrawLine = [&](const FString& Text, const FLinearColor& Color = FLinearColor::White)
    {
        FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), GEngine->GetSmallFont(), Color);
        Item.Scale = FVector2D(FontScale, FontScale);
        Item.EnableShadow(FLinearColor::Black);
        Canvas->DrawItem(Item);
        Y += LineHeight;
    };

    DrawLine(FString::Printf(TEXT("FPS: %.0f"), CurrentFPS), 
        CurrentFPS > 30 ? FLinearColor::Green : (CurrentFPS > 15 ? FLinearColor::Yellow : FLinearColor::Red));
    DrawLine(FString::Printf(TEXT("NPC: %d"), ActiveNPCs));
    DrawLine(FString::Printf(TEXT("车辆: %d"), ActiveVehicles));
}

void ACityCrowdHUD::DrawDistrictInfo()
{
    if (!Canvas) return;

    float X = 20.0f;
    float Y = Canvas->SizeY - 60.0f;

    FCanvasTextItem Item(FVector2D(X, Y), 
        FText::FromString(FString::Printf(TEXT("区域: %s"), *CurrentDistrict)), 
        GEngine->GetMediumFont(), HighlightColor);
    Item.Scale = FVector2D(FontScale, FontScale);
    Item.EnableShadow(FLinearColor::Black);
    Canvas->DrawItem(Item);
}

void ACityCrowdHUD::DrawPlayerInfo()
{
    if (!Canvas) return;

    float X = Canvas->SizeX - 250.0f;
    float Y = Canvas->SizeY - 60.0f;

    FString MoneyStr = FString::Printf(TEXT("$%d"), PlayerMoney);
    FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(MoneyStr), GEngine->GetMediumFont(), 
        FLinearColor(0.2f, 1.0f, 0.2f));
    Item.Scale = FVector2D(FontScale, FontScale);
    Item.EnableShadow(FLinearColor::Black);
    Canvas->DrawItem(Item);
}

void ACityCrowdHUD::DrawQuestTracker()
{
    if (!Canvas || ActiveQuestNames.Num() == 0) return;

    float X = 20.0f;
    float Y = Canvas->SizeY * 0.3f;

    FCanvasTextItem TitleItem(FVector2D(X, Y), FText::FromString(TEXT("--- 任务追踪 ---")), 
        GEngine->GetSmallFont(), HighlightColor);
    TitleItem.Scale = FVector2D(FontScale, FontScale);
    TitleItem.EnableShadow(FLinearColor::Black);
    Canvas->DrawItem(TitleItem);
    Y += 22.0f;

    for (const FString& QuestName : ActiveQuestNames)
    {
        FCanvasTextItem QuestItem(FVector2D(X + 10.0f, Y), FText::FromString(TEXT("• ") + QuestName), 
            GEngine->GetSmallFont(), TextColor);
        QuestItem.Scale = FVector2D(FontScale * 0.9f, FontScale * 0.9f);
        QuestItem.EnableShadow(FLinearColor::Black);
        Canvas->DrawItem(QuestItem);
        Y += 20.0f;
    }
}

void ACityCrowdHUD::DrawCrosshair()
{
    if (!Canvas) return;

    float CenterX = Canvas->SizeX * 0.5f;
    float CenterY = Canvas->SizeY * 0.5f;

    FLinearColor CrosshairColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.7f);
    float HalfSize = CrosshairSize;

    // 水平线
    DrawLine(CenterX - HalfSize, CenterY, CenterX + HalfSize, CenterY, CrosshairColor, 2.0f);
    // 垂直线
    DrawLine(CenterX, CenterY - HalfSize, CenterX, CenterY + HalfSize, CrosshairColor, 2.0f);
}

void ACityCrowdHUD::DrawInteractionPrompt()
{
    if (!Canvas || InteractionPrompt.IsEmpty()) return;

    float CenterX = Canvas->SizeX * 0.5f;
    float Y = Canvas->SizeY * 0.6f;

    FCanvasTextItem Item(FVector2D(CenterX - 100.0f, Y), FText::FromString(InteractionPrompt), 
        GEngine->GetMediumFont(), HighlightColor);
    Item.Scale = FVector2D(FontScale, FontScale);
    Item.EnableShadow(FLinearColor::Black);
    Item.bCentreX = true;
    Canvas->DrawItem(Item);
}
