modded class MissionServer {
 override void OnInit() {
  super.OnInit();
  DDMServer.Get().Init();
 }
};
modded class MissionGameplay {
 override void OnUpdate(float timeslice) {
  super.OnUpdate(timeslice);
  UAInput key = GetUApi().GetInputByName("UADDMOpenMarket");
  PlayerBase p = PlayerBase.Cast(GetGame().GetPlayer());
  if (!p) return;
  bool requested = p.DDMOpenRequested;
  p.DDMOpenRequested = false;
  if (!requested && (!key || !key.LocalPress())) return;
  if (GetGame().GetUIManager().GetMenu() || !p.IsAlive() || p.IsUnconscious()) return;
  DDMMenu menu = new DDMMenu();
  GetGame().GetUIManager().ShowScriptedMenu(menu, null);
 }
};
