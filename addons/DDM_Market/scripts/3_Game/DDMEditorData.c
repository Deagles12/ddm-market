class DDMEditorProtocol {
 static const int REQUEST = 87439438;
 static const int SNAPSHOT = 87439439;
 static const int LIST = 0;
 static const int CAPTURE = 1;
 static const int PLACE = 2;
 static const int CANCEL = 3;
 static const int SAVE = 4;
 static const int TOGGLE = 5;
 static const int DELETE = 6;
 static const int RULE = 7;
 static const int BULK = 8;
 static const int HANDS = 9;
 static const int CLASSNAME = 10;
 static const int MAX_TRADERS = 64;
 static const int PAGE_SIZE = 20;
};

class DDMEditorAdmins {
 ref array<string> SteamIDs = new array<string>();
};

class DDMEditorItems {
 ref array<ref DDMProduct> Products = new array<ref DDMProduct>();
};

class DDMTraderRule {
 string ClassName;
 bool Enabled = true;
 bool Buy = true;
 bool Sell = true;
 int BuyPrice;
 int SellPrice;
 int InitialStock = -1;
 int MaxStock;
 bool Dynamic = true;
};

class DDMTrader {
 string Id;
 string Name;
 string Model = "DDM_TradeTerminal";
 vector Position;
 vector Direction;
 ref array<string> Clothing = new array<string>();
 bool Enabled = true;
 bool Deleted;
 bool DefaultEnabled;
 int Revision = 1;
 ref array<ref DDMTraderRule> Rules = new array<ref DDMTraderRule>();
 [NonSerialized()] int Zone = -1;
 [NonSerialized()] ref map<string, ref DDMTraderRule> Index = new map<string, ref DDMTraderRule>();
};

class DDMEditorRequest {
 int Op;
 string Id;
 int Revision;
 string Name;
 string Model;
 string Filter;
 string Category;
 string ClassName;
 string Outfit;
 bool ActiveOnly;
 int Page;
 int Mode;
 bool Enabled;
 bool Buy;
 bool Sell;
 int BuyPrice;
 int SellPrice;
 int InitialStock;
 int MaxStock;
 bool Dynamic;
 bool Confirm;
};

class DDMEditorTraderRow {
 string Id;
 string Name;
 string Model;
 string Outfit;
 vector Position;
 int Revision;
 bool Enabled;
 int Count;
};

class DDMEditorItemRow {
 string ClassName;
 string Label;
 string Category;
 int BaseBuy;
 int Stock;
 int Capacity;
 ref DDMTraderRule Rule = new DDMTraderRule();
};

class DDMEditorSnapshot {
 bool Authorized;
 string Status;
 string Selected;
 int Page;
 int Total;
 bool Captured;
 vector Position;
 bool Pending;
 ref array<ref DDMEditorTraderRow> Traders = new array<ref DDMEditorTraderRow>();
 ref array<ref DDMEditorItemRow> Items = new array<ref DDMEditorItemRow>();
};
