class DDMProtocol {
 static const int REQUEST = 87439446;
 static const int SNAPSHOT = 87439447;
 static const int REFRESH = 0;
 static const int BUY = 1;
 static const int SELL = 2;
 static const int CART = 3;
 static const int SELL_BULK = 4;
 static const int MAX_CART = 8;
 static const int MAX_ROWS = 6;
 static const int MAX_CATEGORIES = 64;
 static const int MAX_PRODUCTS = 10000;
 static const int MAX_HISTORY = 12;
 static const int MAX_BUYERS = 64;
 static const int MAX_INVENTORY_ROWS = 96;
 static const int MAX_PRICE = 200000;
 static const int MAX_MONEY = 10000000;
};
class DDMPrice {
 static int At(int basePrice, int stock, int capacity) { return (basePrice * (125 - (50 * stock / capacity))) / 100; }
 static int UtcMinute() {
  int year, month, day, hour, minute, second;
  GetYearMonthDayUTC(year, month, day);
  GetHourMinuteSecondUTC(hour, minute, second);
  array<int> offsets = {0,31,59,90,120,151,181,212,243,273,304,334};
  int lastYear = year - 1;
  int days = (year - 1970) * 365 + lastYear / 4 - lastYear / 100 + lastYear / 400 - 477;
  days += offsets[month - 1] + day - 1;
  if (month > 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) days++;
  return days * 1440 + hour * 60 + minute;
 };
};
class DDMProduct {
 string ClassName;
 string Label;
 string Category = "General";
 int BaseBuy;
 int InitialStock;
 int Capacity;
 [NonSerialized()] int Stock;
 [NonSerialized()] int Slots = 1;
 int MinBuy;
 int MaxBuy;
 int SellPercent;
 [NonSerialized()] bool ReserveSpread;
 [NonSerialized()] ref DDMDemandStats Stats;
 [NonSerialized()] ref DDMDemandConfig Pricing;
 [NonSerialized()] ref array<ref DDMPricePoint> PriceHistory = new array<ref DDMPricePoint>();
 void DDMProduct(string cls = "", string label = "", int price = 0, int initial = 0, int cap = 0, string category = "General") {
  ClassName = cls; Label = label; Category = category; BaseBuy = price; InitialStock = initial; Capacity = cap; Stock = initial;
 }
 int BuyFloor() {
  if (MinBuy > 0) return MinBuy;
  if (Pricing) return Math.Max(1, BaseBuy * Pricing.MinPercent / 100);
  return DDMPrice.At(BaseBuy, Capacity, Capacity);
 }
 int BuyCeiling() {
  if (MaxBuy > 0) return MaxBuy;
  if (Pricing) return BaseBuy * Pricing.MaxPercent / 100;
  return DDMPrice.At(BaseBuy, 0, Capacity);
 }
 int BuyAt(int stock) {
  if (Pricing && Stats && Stats.Price > 0) return Stats.Price;
  return Math.Clamp(DDMPrice.At(BaseBuy, stock, Capacity), BuyFloor(), BuyCeiling());
 }
 int BuyPrice() { return BuyAt(Stock); }
 int SellAt(int nextStock) {
  int percent = SellPercent;
  if (percent == 0) {
   percent = 60;
   if (Pricing) percent = Pricing.SellPercent;
  }
  if (!ReserveSpread) return BuyAt(nextStock) * percent / 100;
  int ceiling = BuyFloor() * percent / 100;
  if (!Pricing || !Stats) return Math.Min(ceiling, BuyAt(nextStock) * percent / 100);
  int factor = 55 + Stats.Score * 45 / 100;
  return Math.Min(ceiling, Math.Max(1, ceiling * factor / 100));
 }
 int SellPrice() { return SellAt(Math.Min(Stock + 1, Capacity)); }
 int DemandScore() {
  if (Pricing && Stats) return Stats.Score;
  return 100 - Stock * 100 / Capacity;
 }

};
class DDMZone {
 string Name;
 vector Position;
 float Radius = 8;
 ref array<string> Categories = new array<string>();
 ref array<string> Classes = new array<string>();
 bool AllowBuy = true;
 bool AllowSell = true;
 bool UseTerminal = false;
 vector Orientation = "0 0 0";

 int InitialStockOverride = -1;
 int CapacityOverride = 0;
};
class DDMDemandConfig {
 int WindowMinutes = 60;
 int PriceInterval = 5;
 int MinPercent = 75;
 int MaxPercent = 175;
 int StockWeight = 35;
 int TurnoverWeight = 35;
 int BuyerWeight = 15;
 int ShortageWeight = 15;
 int ScorePriceImpact = 75;
 int MaxStepPercent = 5;
 int SellPercent = 60;
};
class DDMDemandBuyer { string Id; int Seen; };
class DDMDemandStats {
 string ClassName;
 int Purchases;
 int Sales;
 int RecentBuy;
 int RecentSell;
 int Window;
 int LastBuy;
 int LastSell;
 int ShortageSince;
 int Score = 50;
 int Price;
 int PriceTime;
 ref array<ref DDMDemandBuyer> Buyers = new array<ref DDMDemandBuyer>();
};
class DDMConfig {
 int Version = 6;
 ref array<ref DDMZone> Zones = new array<ref DDMZone>();
 bool Enabled = false;
 vector Position = "0 0 0";
 float Radius = 8;
 int StartingBalance = 500;
 bool SmartInventory = false;
 bool DynamicDemand = false;
 ref DDMDemandConfig Demand = new DDMDemandConfig();
 bool CommunityOrders = false;
 bool MarketIntelligence = false;
 bool MarketBulletin = false;
 bool Favorites = true;
 int HistoryIntervalMinutes = 60;
 int OrderIntervalMinutes = 360;
 int OrderRewardPerItem = 5;
 int OrderTarget = 10;
 int OrderLifetimeMinutes = 1440;
 int OrderMaxActive = 3;
 int OrderMaxContribution = 10;
 int OrderBudget = 10000;
 int OrderMinDemand = 35;
 ref array<string> ProtectedClasses = new array<string>();
 ref array<ref DDMProduct> Products = new array<ref DDMProduct>();
 void Defaults() {
  Products.Insert(new DDMProduct("CanOpener", "Can opener", 80, 10, 20, "Tools"));
  Products.Insert(new DDMProduct("Compass", "Compass", 120, 8, 20, "Navigation"));
  Products.Insert(new DDMProduct("Binoculars", "Binoculars", 220, 5, 15, "Navigation"));
  Products.Insert(new DDMProduct("KitchenKnife", "Kitchen knife", 100, 10, 20, "Tools"));
 }
};
class DDMAccount {
 string Id;
 int Balance;
 void DDMAccount(string id = "", int balance = 0) { Id = id; Balance = balance; }
};
class DDMStock {
 string ClassName;
 int Count;
 void DDMStock(string cls = "", int count = 0) { ClassName = cls; Count = count; }
};
class DDMZoneStock {
 int ZoneIndex;
 string ClassName;
 int Count;
 void DDMZoneStock(int zone = 0, string cls = "", int count = 0) { ZoneIndex = zone; ClassName = cls; Count = count; }
};
class DDMPricePoint { string ClassName; int Price; int Time; };
class DDMZonePricePoint {
 int ZoneIndex;
 string ClassName;
 int Price;
 int Time;
 void DDMZonePricePoint(int zone = 0, string cls = "", int price = 0, int time = 0) { ZoneIndex = zone; ClassName = cls; Price = price; Time = time; }
};
class DDMOrder {
 string Id;
 string ClassName;
 int Target;
 int Progress;
 int Reward;
 int Created;
 int Deadline;
 int ContributionLimit;
 int Participants;
 bool Complete;
 bool Expired;
 bool Paid;
};
class DDMContribution { string OrderId; string PlayerId; int Count; int BonusPaid; string PaymentId; };
class DDMLedger {
 int Version = 4;
 ref array<string> News = new array<string>();
 ref array<ref DDMDemandStats> DemandStats = new array<ref DDMDemandStats>();
 int Revision = 1;
 string Pending;
 ref array<ref DDMAccount> Accounts = new array<ref DDMAccount>();
 ref array<ref DDMZoneStock> ZoneStocks = new array<ref DDMZoneStock>();
 ref array<ref DDMZonePricePoint> ZoneHistory = new array<ref DDMZonePricePoint>();
 ref array<ref DDMOrder> Orders = new array<ref DDMOrder>();
 ref array<ref DDMContribution> Contributions = new array<ref DDMContribution>();
};
class DDMJournal {
 string Entry;
 int Revision;
};
class DDMRow {
 string ClassName;
 string Label;
 string Category;
 int BaseBuy;
 int Buy;
 int BuyFloor;
 int BuyCeiling;
 bool StableBuy;
 int Sell;
 int Stock;
 int Capacity;
 int Demand;
 int Trend;
 int Slots;
 bool CanBuy;
 bool CanSell;
 int TradeCapacity;
 int Owned;
 int Sellable;
 bool RequestedByOrder;
 ref array<int> History = new array<int>();
};
class DDMInventoryRow { string ClassName; string Label; int Count; int Price; bool Protected; bool Equipped; int Sellable; };
class DDMOrderView {
 string Label;
 int Target;
 int Progress;
 int Reward;
 int Participants;
 int Personal;
 int MinutesLeft;
};
class DDMFavorites { ref array<string> Classes = new array<string>(); };
class DDMSnapshot {
 int Token;
 string Trader;
 bool AllowBuy;
 bool AllowSell;
 int Page;
 int Total;
 int Balance;
 string Status;
 int CartDelivered;
 bool ShowDemand;

 bool Favorites;
 bool SmartInventory;
 int InventoryValue;
 int Demand;
 int Trend;
 ref array<string> Categories = new array<string>();
 ref array<string> Bulletin = new array<string>();
 ref array<ref DDMOrderView> Orders = new array<ref DDMOrderView>();
 ref array<ref DDMInventoryRow> Inventory = new array<ref DDMInventoryRow>();
 ref array<ref DDMRow> Rows = new array<ref DDMRow>();
};

class DDMCatalogProbe { ref array<string> Names = new array<string>(); };
class DDMCatalogClass {
 string ClassName;
 int Scope;
 bool Inventory;
 bool Vehicle;
 float QuantityMax;
 int Slots = 1;
};
class DDMCatalogDump { ref array<ref DDMCatalogClass> Classes = new array<ref DDMCatalogClass>(); };