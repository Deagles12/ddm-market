class DDMProtocol {
 static const int REQUEST = 87439434;
 static const int SNAPSHOT = 87439435;
 static const int REFRESH = 0;
 static const int BUY = 1;
 static const int SELL = 2;
 static const int CART = 3;
 static const int SELL_BULK = 4;
 static const int MAX_CART = 8;
 static const int MAX_ROWS = 32;
 static const int MAX_PRODUCTS = 2048;
 static const int MAX_HISTORY = 12;
 static const int MAX_INVENTORY_ROWS = 96;
 static const int MAX_MONEY = 10000000;
};
class DDMPrice {
 static int At(int basePrice, int stock, int capacity) { return (basePrice * (125 - (50 * stock / capacity))) / 100; }
};
class DDMProduct {
 string ClassName;
 string Label;
 string Category = "General";
 int BaseBuy;
 int InitialStock;
 int Capacity;
 int Stock;
 int Slots = 1;
 ref array<ref DDMPricePoint> PriceHistory = new array<ref DDMPricePoint>();
 void DDMProduct(string cls = "", string label = "", int price = 0, int initial = 0, int cap = 0, string category = "General") {
  ClassName = cls; Label = label; Category = category; BaseBuy = price; InitialStock = initial; Capacity = cap; Stock = initial;
 }
 int BuyPrice() {
  // Integer arithmetic: 75%-125% of base, depending on stock.
  return DDMPrice.At(BaseBuy, Stock, Capacity);
 }
 int SellPrice() {
  // Value at the stock level AFTER a sale, with 40% spread.
  int next = Stock + 1;
  if (next > Capacity) next = Capacity;
  return ((BaseBuy * (125 - (50 * next / Capacity))) / 100) * 60 / 100;
 }
};
class DDMZone {
 string Name;
 vector Position;
 float Radius = 8;
 // Empty list exposes all categories; case-insensitive exact match.
 ref array<string> Categories = new array<string>();
 bool AllowBuy = true;
 bool AllowSell = true;
 bool UseTerminal = false;
 vector Orientation = "0 0 0";
};
class DDMConfig {
 int Version = 5;
 ref array<ref DDMZone> Zones = new array<ref DDMZone>();
 bool Enabled = false;
 vector Position = "0 0 0";
 float Radius = 8;
 int StartingBalance = 500;
 bool SmartInventory = false;
 bool CommunityOrders = false;
 bool MarketIntelligence = false;
 bool Favorites = true;
 int HistoryIntervalMinutes = 60;
 int OrderIntervalMinutes = 360;
 int OrderRewardPerItem = 5;
 int OrderTarget = 10;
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
class DDMPricePoint { string ClassName; int Price; int Time; }
class DDMOrder { string Id; string ClassName; int Target; int Progress; int Reward; int Created; bool Complete; }
class DDMContribution { string OrderId; string PlayerId; int Count; }
class DDMLedger {
 int Version = 2;
 int Revision = 1;
 string Pending;
 ref array<ref DDMAccount> Accounts = new array<ref DDMAccount>();
 ref array<ref DDMStock> Stocks = new array<ref DDMStock>();
 ref array<ref DDMPricePoint> History = new array<ref DDMPricePoint>();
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
 int Sell;
 int Stock;
 int Capacity;
 int Demand;
 int Trend;
 int Slots;
 int Owned;
 int Sellable;
 ref array<int> History = new array<int>();
};
class DDMInventoryRow { string ClassName; string Label; int Count; int Price; bool Protected; bool Equipped; int Sellable; }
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
 bool Favorites;
 bool SmartInventory;
 int InventoryValue;
 int Demand;
 int Trend;
 string Order;
 int OrderTarget;
 int OrderProgress;
 int OrderReward;
 ref array<ref DDMInventoryRow> Inventory = new array<ref DDMInventoryRow>();
 ref array<ref DDMRow> Rows = new array<ref DDMRow>();
};
