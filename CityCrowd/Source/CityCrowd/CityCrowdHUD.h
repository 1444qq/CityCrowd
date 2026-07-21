#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CityCrowdHUD.generated.h"

class ACrowdManager;

UCLASS()
class CITYCROWD_API ACityCrowdHUD : public AHUD
{
    GENERATED_BODY()

public:
    ACityCrowdHUD();

    virtual void DrawHUD() override;
    virtual void BeginPlay() override;

    /** 设置显示数据 */
    UFUNCTION(BlueprintCallable, Category = "HUD")
    void UpdateHUDData(int32 InNPCs, int32 InVehicles, float InFPS, 
                       float InGameTime, const FString& InDistrict, 
                       int32 InMoney, const TArray<FString>& InActiveQuests);

protected:
    /** 绘制HUD元素 */
    void DrawGameTime();
    void DrawStats();
    void DrawDistrictInfo();
    void DrawPlayerInfo();
    void DrawQuestTracker();
    void DrawCrosshair();
    void DrawInteractionPrompt();

    // HUD数据
    int32 ActiveNPCs = 0;
    int32 ActiveVehicles = 0;
    float CurrentFPS = 0.0f;
    float GameTime = 8.0f;
    FString CurrentDistrict = TEXT("Unknown");
    int32 PlayerMoney = 0;
    TArray<FString> ActiveQuestNames;

    /** 字体颜色 */
    UPROPERTY(EditAnywhere, Category = "HUD|Colors")
    FLinearColor TextColor = FLinearColor::White;

    UPROPERTY(EditAnywhere, Category = "HUD|Colors")
    FLinearColor HighlightColor = FLinearColor(1.0f, 0.8f, 0.0f);

    UPROPERTY(EditAnywhere, Category = "HUD|Colors")
    FLinearColor BackgroundColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.5f);

    /** 字体缩放 */
    UPROPERTY(EditAnywhere, Category = "HUD|Font")
    float FontScale = 1.5f;

    /** 十字线大小 */
    UPROPERTY(EditAnywhere, Category = "HUD|Crosshair")
    float CrosshairSize = 10.0f;

    /** 交互提示文本 */
    FString InteractionPrompt;
};
