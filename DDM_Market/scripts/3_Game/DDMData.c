class DDMProtocol {
 static const int REQUEST = 87439430;
 static const int SNAPSHOT = 87439431;
 static const int REFRESH = 0;
 static const int BUY = 1;
 static const int SELL = 2;
 static const int CART = 3;
 static const int MAX_CART = 8;
 static const int MAX_ROWS = 32;
 static const int MAX_PRODUCTS = 2048;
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
 int Version = 4;
 ref array<ref DDMZone> Zones = new array<ref DDMZone>();
 bool Enabled = false;
 vector Position = "0 0 0";
 float Radius = 8;
 int StartingBalance = 500;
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
class DDMLedger {
 int Version = 1;
 int Revision = 1;
 string Pending;
 ref array<ref DDMAccount> Accounts = new array<ref DDMAccount>();
 ref array<ref DDMStock> Stocks = new array<ref DDMStock>();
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
};
class DDMSnapshot {
 int Token;
 string Trader;
 bool AllowBuy;
 bool AllowSell;
 int Page;
 int Total;
 int Balance;
 string Status;
 ref array<ref DDMRow> Rows = new array<ref DDMRow>();
};
