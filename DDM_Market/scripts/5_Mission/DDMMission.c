modded class MissionServer {
 override void OnInit() {
  super.OnInit();
  DDMServer.Get().Init();
 }
};
modded class MissionGameplay {
 static const int DDM_MARKET_MENU = 87439442;
 static const int DDM_EDITOR_MENU = 87439443;
 protected ref DDMMenu m_DDMMarketMenu;
 protected ref DDMEditorMenu m_DDMEditorMenu;

 override UIScriptedMenu CreateScriptedMenu(int id) {
  if (id == DDM_MARKET_MENU) {
   m_DDMMarketMenu = new DDMMenu();
   m_DDMMarketMenu.SetID(id);
   return m_DDMMarketMenu;
  }
  if (id == DDM_EDITOR_MENU) {
   m_DDMEditorMenu = new DDMEditorMenu();
   m_DDMEditorMenu.SetID(id);
   return m_DDMEditorMenu;
  }
  return super.CreateScriptedMenu(id);
 }

 override void OnUpdate(float timeslice) {
  super.OnUpdate(timeslice);
  UAInput key = GetUApi().GetInputByName("UADDMOpenMarket");
  PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
  if (!p) return;
  UAInput editorKey = GetUApi().GetInputByName("UADDMOpenEditor");
  if (editorKey && editorKey.LocalPress() && !GetGame().GetUIManager().GetMenu() && p.IsAlive() && !p.IsUnconscious()) {
   GetGame().GetUIManager().EnterScriptedMenu(DDM_EDITOR_MENU, null);
   return;
  }
  bool requested = p.DDMOpenRequested;
  p.DDMOpenRequested = false;
  if (!requested && (!key || !key.LocalPress())) return;
  if (GetGame().GetUIManager().GetMenu() || !p.IsAlive() || p.IsUnconscious()) return;
  GetGame().GetUIManager().EnterScriptedMenu(DDM_MARKET_MENU, null);
 }
};
