class DDMActionTrade extends ActionInteractBase {
 void DDMActionTrade() {
  m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
  m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
  m_Text = "Trade";
 }
 override void CreateConditionComponents() {
  m_ConditionItem = new CCINone; m_ConditionTarget = new CCTObject(2.5);
 }
 override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item) {
  if (!player || !target || !target.GetObject()) return false;
  return target.GetObject().IsKindOf("DDM_TradeTerminal") && player.IsAlive() && !player.IsUnconscious();
 }
 override void OnExecuteClient(ActionData action_data) {
  if (action_data && action_data.m_Player && ActionCondition(action_data.m_Player, action_data.m_Target, null)) action_data.m_Player.DDMOpenRequested = true;
 }
};
modded class ActionConstructor {
 override void RegisterActions(TTypenameArray actions) {
  super.RegisterActions(actions); actions.Insert(DDMActionTrade);
 }
};
