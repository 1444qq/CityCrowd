#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EconomySystem.generated.h"

/** 可交易物品 */
USTRUCT(BlueprintType)
struct FTradeItem
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName ItemID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText ItemName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 BasePrice = 10;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 MaxStack = 99;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bIsConsumable = false;
};

/** 交易结果 */
UENUM(BlueprintType)
enum class ETradeResult : uint8
{
    Success         UMETA(DisplayName = "交易成功"),
    InsufficientFunds UMETA(DisplayName = "资金不足"),
    InsufficientStock UMETA(DisplayName = "库存不足"),
    InvalidItem     UMETA(DisplayName = "无效物品")
};

/** 经济系统 */
UCLASS()
class CITYCROWD_API UEconomySystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** 获取玩家金钱 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    int32 GetMoney() const { return Money; }

    /** 添加金钱 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    void AddMoney(int32 Amount);

    /** 扣除金钱 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    bool SpendMoney(int32 Amount);

    /** 购买物品 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    ETradeResult BuyItem(FName ItemID, int32 Quantity = 1);

    /** 出售物品 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    ETradeResult SellItem(FName ItemID, int32 Quantity = 1);

    /** 获取物品价格 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    int32 GetItemPrice(FName ItemID) const;

    /** 获取所有物品 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    TArray<FTradeItem> GetAllItems() const { return TradeItems; }

    /** 获取玩家库存 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    TMap<FName, int32> GetInventory() const { return Inventory; }

    /** 获取库存中某物品数量 */
    UFUNCTION(BlueprintCallable, Category = "Economy")
    int32 GetItemCount(FName ItemID) const;

    // 委托
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoneyChanged, int32, NewAmount);
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInventoryChanged, FName, ItemID, int32, NewCount);

    UPROPERTY(BlueprintAssignable, Category = "Economy")
    FOnMoneyChanged OnMoneyChanged;

    UPROPERTY(BlueprintAssignable, Category = "Economy")
    FOnInventoryChanged OnInventoryChanged;

protected:
    /** 初始化物品数据库 */
    void InitializeDefaultItems();

    /** 玩家金钱 */
    UPROPERTY()
    int32 Money = 500;

    /** 可交易物品列表 */
    UPROPERTY()
    TArray<FTradeItem> TradeItems;

    /** 玩家库存 <ItemID, Count> */
    UPROPERTY()
    TMap<FName, int32> Inventory;
};
