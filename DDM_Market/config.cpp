class CfgPatches {
 class DDM_Prototype { units[]={"DDM_TradeTerminal","DDM_TraderMale","DDM_TraderFemale"}; weapons[]={}; requiredVersion=0.1; requiredAddons[]={"DZ_Data","DZ_Characters","DZ_Scripts","DZ_Structures_Furniture"}; };
};
class CfgMods {
 class DDM_Market {
  dir="DDM_Market"; name="DDM Market"; version="0.6.0"; type="mod";
  inputs="DDM_Market/inputs.xml";
  dependencies[]={"Game","World","Mission"};
  class defs {
   class imageSets { files[]={"DDM_Market/gui/ddm_icons.imageset"}; };
   class widgetStyles { files[]={"DDM_Market/gui/ddm_market.styles"}; };
   class gameScriptModule { value=""; files[]={"DDM_Market/scripts/3_Game"}; };
   class worldScriptModule { value=""; files[]={"DDM_Market/scripts/4_World"}; };
   class missionScriptModule { value=""; files[]={"DDM_Market/scripts/5_Mission"}; };
  };
 };
};

class CfgVehicles {
 class HouseNoDestruct;
 class SurvivorM_Mirek;
 class SurvivorF_Eva;
 class DDM_TraderMale: SurvivorM_Mirek { scope=2; displayName="Market Trader"; };
 class DDM_TraderFemale: SurvivorF_Eva { scope=2; displayName="Market Trader"; };
 class DDM_TradeTerminal: HouseNoDestruct {
  scope=2; displayName="Market Terminal"; model="\DZ\structures\furniture\cases\locker\locker_closed_blue_v1.p3d";
 };
};
