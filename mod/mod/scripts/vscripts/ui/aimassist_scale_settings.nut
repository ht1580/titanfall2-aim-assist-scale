untyped

global function AimAssistScale_RegisterSlider

void function AimAssistScale_RegisterSlider()
{
    var root = getroottable()
    if ( !( "ModSettings_AddModTitle" in root ) ||
         !( "ModSettings_AddModCategory" in root ) ||
         !( "ModSettings_AddSliderSetting" in root ) )
        return

    root["ModSettings_AddModTitle"]( "AimAssistScale" )
    root["ModSettings_AddModCategory"]( "Controller" )
    root["ModSettings_AddSliderSetting"]( "aimassist_strength_pct", "Gun aim assist (%)", 0.0, 100.0, 1.0, true )
}
