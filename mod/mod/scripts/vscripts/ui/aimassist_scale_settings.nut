untyped

global function AimAssistScale_RegisterSettings
global function AimAssistScale_OpenSettings
global function AimAssistScale_ResetSettings

const float AIMASSIST_SCALE_MAX_PCT = 100.0

struct
{
    var menu
    array<string> switchVars = [ "aimassist_mode" ]
    bool openPending = false
    bool chinese = false
    array<string> switches = [ "Mode" ]
    array<var> inputs
    array<string> shown
    array<string> settings = [
        "aimassist_strength_pct",
        "aimassist_friction_pct",
        "aimassist_rotation_pct",
        "aimassist_ads_pct",
        "aimassist_turn_suppression_pct"
    ]
} file

void function AimAssistScale_RegisterSettings()
{
    AddMenu( "AimAssistScaleSettings", $"resource/ui/menus/aimassist_scale.menu", AimAssistScale_InitSettings )
}

void function AimAssistScale_InitSettings()
{
    file.inputs.clear()
    file.shown.clear()
    file.menu = GetMenu( "AimAssistScaleSettings" )
    foreach ( string field in [ "GeneralValue", "FrictionValue", "RotationValue", "AdsValue", "TurnValue" ] )
        file.inputs.append( Hud_GetChild( file.menu, field ) )

    foreach ( string key in file.switches )
    {
        Hud_AddEventHandler( Hud_GetChild( file.menu, key + "Left" ), UIE_CLICK, AimAssistScale_Select )
        Hud_AddEventHandler( Hud_GetChild( file.menu, key + "Right" ), UIE_CLICK, AimAssistScale_Select )
    }
    Hud_AddEventHandler( Hud_GetChild( file.menu, "LanguageButton" ), UIE_CLICK, AimAssistScale_Language )
    Hud_AddEventHandler( Hud_GetChild( file.menu, "ApplyButton" ), UIE_CLICK, AimAssistScale_Apply )
    Hud_AddEventHandler( Hud_GetChild( file.menu, "ResetButton" ), UIE_CLICK, AimAssistScale_ResetButton )
    AddMenuEventHandler( file.menu, eUIEvent.MENU_OPEN, AimAssistScale_Refresh )
    AddMenuFooterOption( file.menu, BUTTON_B, "#B_BUTTON_BACK", "#BACK" )
}

void function AimAssistScale_OpenSettings( array<string> args = [] )
{
    if ( file.openPending )
        return

    // Return from the console callback before the UI clears old footer bindings.
    file.openPending = true
    thread AimAssistScale_OpenNextFrame()
}

void function AimAssistScale_OpenNextFrame()
{
    WaitFrame()
    var previous = GetActiveMenu()
    if ( file.menu == null || (previous != null && IsDialog( previous )) )
    {
        file.openPending = false
        printt( "[AimAssistScale] Close the active dialog and try aimassist_menu again." )
        return
    }
    // Console teardown can still be clearing the previous menu's footer.
    ClientCommand( "hideconsole" )
    WaitFrame()
    file.openPending = false
    var active = GetActiveMenu()
    if ( file.menu == null || active != previous || (active != null && IsDialog( active )) )
    {
        printt( "[AimAssistScale] Menu changed during console close. Retry aimassist_menu." )
        return
    }
    if ( active == file.menu )
        AimAssistScale_Refresh()
    else
    {
        printt( "[AimAssistScale] UI deferred open begin" )
        AdvanceMenu( file.menu )
        printt( "[AimAssistScale] UI deferred open returned" )
    }
}

void function AimAssistScale_Language( var button )
{
    file.chinese = !file.chinese
    AimAssistScale_Paint()
    AimAssistScale_Status( "" )
}

void function AimAssistScale_Text( string field, string zh, string en )
{
    Hud_SetText( Hud_GetChild( file.menu, field ), file.chinese ? zh : en )
}

bool function AimAssistScale_IsActiveField( int index, bool detail )
{
    return index == 0 ? !detail : detail
}

void function AimAssistScale_Paint()
{
    AimAssistScale_Text( "Title", "手柄辅助瞄准", "AimAssistScale    /    Controller" )
    AimAssistScale_Text( "LanguageButton", "English", "ZH / 中文" )
    AimAssistScale_Text( "Section", "输入设置", "INPUT" )
    AimAssistScale_Text( "Fields", "强度设置", "STRENGTH" )
    AimAssistScale_Text( "ModeTitle", "调节模式", "Mode" )
    AimAssistScale_Text( "ModeLeft", "总体", "General" )
    AimAssistScale_Text( "ModeRight", "分项", "Detail" )
    AimAssistScale_Text( "ModeTip", "总体和分项分别保存，只有选中的模式生效。", "Only the selected mode takes effect." )
    AimAssistScale_Text( "Guide", "使用说明", "HOW TO ADJUST" )
    AimAssistScale_Text( "Guide0", "总体模式用同一个倍率调节四项效果。", "General scales all four effects together." )
    AimAssistScale_Text( "Guide1", "分项模式可为每一项单独设置倍率。", "Detail sets each effect independently." )
    AimAssistScale_Text( "Guide2", "0% 关闭该项，100% 保留原版强度。", "0% turns an effect off. 100% is stock." )
    AimAssistScale_Text( "Guide3", "输入数值后点击「应用并保存」。", "Apply to save the values on this page." )
    AimAssistScale_Text( "Guide4", "切换模式立即生效。", "Switching modes takes effect immediately." )
    AimAssistScale_Text( "Guide5", "目标选择和距离衰减沿用原版规则。", "Target selection and falloff stay stock." )
    AimAssistScale_Text( "GeneralLabel", "总体强度 (%)", "Overall strength (%)" )
    AimAssistScale_Text( "GeneralHelp", "用同一倍率调整所有辅瞄效果。", "One multiplier for every effect." )
    AimAssistScale_Text( "FrictionLabel", "减速 (%)", "Slowdown (%)" )
    AimAssistScale_Text( "FrictionHelp", "准星接近目标时，减慢视角转动。", "Slows camera movement near a target." )
    AimAssistScale_Text( "RotationLabel", "旋转跟随 (%)", "Rotational tracking (%)" )
    AimAssistScale_Text( "RotationHelp", "目标移动时，调整视角跟随的程度。", "Controls how much the view follows target movement." )
    AimAssistScale_Text( "AdsLabel", "开镜拉入 (%)", "ADS pull (%)" )
    AimAssistScale_Text( "AdsHelp", "从腰射切换到开镜时，调整向目标拉入的程度。", "Controls the pull toward a target while zooming in." )
    AimAssistScale_Text( "TurnLabel", "满杆转向抑制 (%)", "Full-stick suppression (%)" )
    AimAssistScale_Text( "TurnHelp", "右摇杆推到底时，降低目标附近的额外转向加速。", "Reduces extra turn acceleration at full stick near targets." )
    AimAssistScale_Text( "Overview", "总体倍率控制的效果", "EFFECTS INCLUDED" )
    AimAssistScale_Text( "Overview0", "减速   /   准星接近目标时，减慢视角转动。", "Slows camera movement near a target." )
    AimAssistScale_Text( "Overview1", "旋转跟随   /   目标移动时，调整视角跟随的程度。", "Controls how much the view follows target movement." )
    AimAssistScale_Text( "Overview2", "开镜拉入   /   从腰射切换到开镜时，调整向目标拉入的程度。", "Controls the pull toward a target while zooming in." )
    AimAssistScale_Text( "Overview3", "满杆转向抑制   /   右摇杆推到底时，降低目标附近的额外转向加速。", "Reduces extra turn acceleration at full stick near targets." )
    AimAssistScale_Text( "ApplyButton", "应用并保存", "Apply & Save" )
    AimAssistScale_Text( "ResetButton", "两组清零", "Zero both modes" )
    AimAssistScale_ShowMode()
}

void function AimAssistScale_Status( string message )
{
    Hud_SetText( Hud_GetChild( file.menu, "Status" ), message )
}

void function AimAssistScale_ShowMode()
{
    bool detail = GetConVarInt( "aimassist_mode" ) == 1
    foreach ( int i, string key in file.switches )
    {
        bool right = GetConVarInt( file.switchVars[i] ) == 1
        Hud_SetVisible( Hud_GetChild( file.menu, key + "LeftActive" ), !right )
        Hud_SetVisible( Hud_GetChild( file.menu, key + "RightActive" ), right )
    }
    foreach ( int i, var input in file.inputs )
    {
        bool active = AimAssistScale_IsActiveField( i, detail )
        Hud_SetVisible( input, active )
        Hud_SetEnabled( input, active )
    }
    foreach ( string field in [
        "GeneralLabel",
        "GeneralWell",
        "GeneralLine",
        "GeneralHelp",
        "Overview",
        "Overview0",
        "Overview1",
        "Overview2",
        "Overview3"
    ] )
        Hud_SetVisible( Hud_GetChild( file.menu, field ), !detail )
    foreach ( string field in [
        "FrictionLabel",
        "FrictionWell",
        "FrictionLine",
        "FrictionHelp",
        "RotationLabel",
        "RotationWell",
        "RotationLine",
        "RotationHelp",
        "AdsLabel",
        "AdsWell",
        "AdsLine",
        "AdsHelp",
        "TurnLabel",
        "TurnWell",
        "TurnLine",
        "TurnHelp"
    ] )
        Hud_SetVisible( Hud_GetChild( file.menu, field ), detail )
}

void function AimAssistScale_Refresh()
{
    file.shown.clear()
    foreach ( int i, string name in file.settings )
    {
        string value = GetConVarString( name )
        file.shown.append( value )
        Hud_SetText( file.inputs[i], value )
    }
    AimAssistScale_Paint()
    AimAssistScale_Status( "" )
}

void function AimAssistScale_Select( var button )
{
    foreach ( int i, string key in file.switches )
    {
        bool right = button == Hud_GetChild( file.menu, key + "Right" )
        if ( !right && button != Hud_GetChild( file.menu, key + "Left" ) )
            continue
        SetConVarInt( file.switchVars[i], right ? 1 : 0 )
        AimAssistScale_ShowMode()
        AimAssistScale_Status( "" )
        return
    }
}

void function AimAssistScale_Apply( var button )
{
    bool detail = GetConVarInt( "aimassist_mode" ) == 1
    array<float> values = [-1.0, -1.0, -1.0, -1.0, -1.0]
    foreach ( int i, var input in file.inputs )
    {
        if ( !AimAssistScale_IsActiveField( i, detail ) )
            continue
        string text = Hud_GetUTF8Text( input )
        if ( text == file.shown[i] )
            continue
        float limit = i == 4 ? 100.0 : AIMASSIST_SCALE_MAX_PCT
        try
        {
            float value = text.tofloat()
            if ( !( value >= 0.0 && value <= limit ) )
            {
                AimAssistScale_Status( format( file.chinese ? "请输入 0 到 %.0f 之间的数值。" : "Enter a percentage from 0 to %.0f.", limit ) )
                return
            }
            values[i] = value
        }
        catch ( _ex )
        {
            AimAssistScale_Status( file.chinese ? "请输入有效的百分比数值。" : "Enter a numeric percentage in each edited field." )
            return
        }
    }
    foreach ( int i, string name in file.settings )
    {
        if ( values[i] >= 0.0 )
            SetConVarFloat( name, values[i] )
    }
    AimAssistScale_Refresh()
    AimAssistScale_Status( file.chinese ? "已提交，保存结果见插件日志。" : "Submitted. Check plugin log for save status." )
}

void function AimAssistScale_ResetSettings( array<string> args = [] )
{
    SetConVarInt( "aimassist_mode", 0 )
    foreach ( string name in file.settings )
        SetConVarFloat( name, 0.0 )
    if ( file.menu != null && GetActiveMenu() == file.menu )
    {
        AimAssistScale_Refresh()
        AimAssistScale_Status( file.chinese ? "已恢复总体模式，所有强度归零。" : "Mode and all strengths set to zero." )
    }
    printt( "[AimAssistScale] Mode and all strengths set to zero." )
}

void function AimAssistScale_ResetButton( var button )
{
    AimAssistScale_ResetSettings( [] )
}
