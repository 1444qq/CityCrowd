#include "EconomySystem.h"

void UEconomySystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    InitializeDefaultItems();
    UE_LOG(LogTemp, Log, TEXT("EconomySystem initialized: $%d, %d items"), Money, TradeItems.Num());
}

void UEconomySystem::Deinitialize()
{
    Super::Deinitialize();
}

void UEconomySystem::InitializeDefaultItems()
{
    // 纪念品
    {
        FTradeItem Item;
        Item.ItemID = FName("Item_Souvenir");
        Item.ItemName = FText::FromString(TEXT("城市纪念品"));
        Item.Description = FText::FromString(TEXT("一个精美的城市纪念品，上面印有城市天际线。"));
        Item.BasePrice = 25;
        Item.MaxStack = 99;
        TradeItems.Add(Item);
    }

    // VIP卡
    {
        FTradeItem Item;
        Item.ItemID = FName("Item_VIPCard");
        Item.ItemName = FText::FromString(TEXT("VIP会员卡"));
        Item.Description = FText::FromString(TEXT("可以在指定商店享受折扣。"));
        Item.BasePrice = 100;
        Item.MaxStack = 1;
        TradeItems.Add(Item);
    }

    // 咖啡
    {
        FTradeItem Item;
        Item.ItemID = FName("Item_Coffee");
        Item.ItemName = FText::FromString(TEXT("咖啡"));
        Item.Description = FText::FromString(TEXT("一杯热腾腾的咖啡，让你精神焕发。"));
        Item.BasePrice = 15;
        Item.MaxStack = 10;
        Item.bIsConsumable = true;
        TradeItems.Add(Item);
    }

    // 三明治
    {
        FTradeItem Item;
        Item.ItemID = FName("Item_Sandwich");
        Item.ItemName = FText::FromString(TEXT("三明治"));
        Item.Description = FText::FromString(TEXT("一份美味的三明治。"));
        Item.BasePrice = 20;
        Item.MaxStack = 5;
        Item.bIsConsumable = true;
        TradeItems.Add(Item);
    }

    // 地图
    {
        FTradeItem Item;
        Item.ItemID = FName("Item_Map");
        Item.ItemName = FText::FromString(TEXT("城市地图"));
        Item.Description = FText::FromString(TEXT("一张详细的城市地图，标记了各个区域。"));
        Item.BasePrice = 30;
        Item.MaxStack = 1;
        TradeItems.Add(Item);
    }

    // 相机
    {
        FTradeItem Item;
        Item.ItemID = FName("Item_Camera");
        Item.ItemName = FText::FromString(TEXT("相机"));
        Item.Description = FText::FromString(TEXT("一台数码相机，记录城市的美好瞬间。"));
        Item.BasePrice = 200;
        Item.MaxStack = 1;
        TradeItems.Add(Item);
    }
}

void UEconomySystem::AddMoney(int32 Amount)
{
    Money = FMath::Max(0, Money + Amount);
    OnMoneyChanged.Broadcast(Money);
    UE_LOG(LogTemp, Log, TEXT("Money changed: +%d -> $%d"), Amount, Money);
}

bool UEconomySystem::SpendMoney(int32 Amount)
{
    if (Money >= Amount)
    {
        Money -= Amount;
        OnMoneyChanged.Broadcast(Money);
        UE_LOG(LogTemp, Log, TEXT("Money changed: -%d -> $%d"), Amount, Money);
        return true;
    }
    return false;
}

ETradeResult UEconomySystem::BuyItem(FName ItemID, int32 Quantity)
{
    int32 Price = GetItemPrice(ItemID);
    if (Price < 0)
    {
        return ETradeResult::InvalidItem;
    }

    int32 TotalCost = Price * Quantity;
    if (Money < TotalCost)
    {
        return ETradeResult::InsufficientFunds;
    }

    // 检查库存上限
    for (const FTradeItem& Item : TradeItems)
    {
        if (Item.ItemID == ItemID)
        {
            int32 CurrentCount = GetItemCount(ItemID);
            if (CurrentCount + Quantity > Item.MaxStack)
            {
                return ETradeResult::InsufficientStock;
            }
            break;
        }
    }

    Money -= TotalCost;
    int32& Count = Inventory.FindOrAdd(ItemID);
    Count += Quantity;

    OnMoneyChanged.Broadcast(Money);
    OnInventoryChanged.Broadcast(ItemID, Count);
    UE_LOG(LogTemp, Log, TEXT("Bought %dx %s for $%d"), Quantity, *ItemID.ToString(), TotalCost);
    return ETradeResult::Success;
}

ETradeResult UEconomySystem::SellItem(FName ItemID, int32 Quantity)
{
    int32* CountPtr = Inventory.Find(ItemID);
    if (!CountPtr || *CountPtr < Quantity)
    {
        return ETradeResult::InsufficientStock;
    }

    int32 Price = GetItemPrice(ItemID);
    if (Price < 0)
    {
        return ETradeResult::InvalidItem;
    }

    // 售价为原价的60%
    int32 SellPrice = FMath::RoundToInt(Price * 0.6f);
    int32 TotalRevenue = SellPrice * Quantity;

    *CountPtr -= Quantity;
    Money += TotalRevenue;

    OnMoneyChanged.Broadcast(Money);
    OnInventoryChanged.Broadcast(ItemID, *CountPtr);
    UE_LOG(LogTemp, Log, TEXT("Sold %dx %s for $%d"), Quantity, *ItemID.ToString(), TotalRevenue);
    return ETradeResult::Success;
}

int32 UEconomySystem::GetItemPrice(FName ItemID) const
{
    for (const FTradeItem& Item : TradeItems)
    {
        if (Item.ItemID == ItemID)
        {
            return Item.BasePrice;
        }
    }
    return -1;
}

int32 UEconomySystem::GetItemCount(FName ItemID) const
{
    const int32* Count = Inventory.Find(ItemID);
    return Count ? *Count : 0;
}
