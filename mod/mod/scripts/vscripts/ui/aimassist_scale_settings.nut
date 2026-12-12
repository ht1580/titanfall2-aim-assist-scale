untyped

global function AimAssistScale_RegisterSettings
global function AimAssistScale_OpenSettings
global function AimAssistScale_ResetSettings

const float AIMASSIST_SCALE_MAX_PCT = 100.0

struct
{
    var menu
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
    file.menu = GetMenu( "AimAssistScaleSettings" )
    foreach ( string field in ["GeneralValue", "FrictionValue", "RotationValue", "AdsValue", "TurnValue"] )
        file.inputs.append( Hud_GetChild( file.menu, field ) )

    Hud_AddEventHandler( Hud_GetChild( file.menu, "ModeButton" ), UIE_CLICK, AimAssistScale_ToggleMode )
    Hud_AddEventHandler( Hud_GetChild( file.menu, "ApplyButton" ), UIE_CLICK, AimAssistScale_Apply )
    Hud_AddEventHandler( Hud_GetChild( file.menu, "ResetButton" ), UIE_CLICK, AimAssistScale_ResetButton )
    Hud_AddEventHandler( Hud_GetChild( file.menu, "BackButton" ), UIE_CLICK, AimAssistScale_Close )
    AddMenuEventHandler( file.menu, eUIEvent.MENU_OPEN, AimAssistScale_Refresh )
    AddMenuFooterOption( file.menu, BUTTON_B, "#B_BUTTON_BACK", "#BACK" )
}

void function AimAssistScale_OpenSettings( array<string> args = [] )
{
    if ( file.menu == null || IsDialog( GetActiveMenu() ) )
    {
        printt( "[AimAssistScale] Close the active dialog and try aimassist_menu again." )
        return
    }
    ClientCommand( "hideconsole" )
    if ( GetActiveMenu() == file.menu )
        AimAssistScale_Refresh()
    else
        AdvanceMenu( file.menu )
}

void function AimAssistScale_Close( var button )
{
    CloseActiveMenu()
}

void function AimAssistScale_Status( string message )
{
    Hud_SetText( Hud_GetChild( file.menu, "Status" ), message )
}

void function AimAssistScale_RefreshMode()
{
    bool detail = GetConVarInt( "aimassist_mode" ) == 1
    RHud_SetText( Hud_GetChild( file.menu, "ModeButton" ), detail ? "Mode 1   Detail" : "Mode 0   General" )
    Hud_SetText( Hud_GetChild( file.menu, "ModeHint" ),
        detail ? "Uses the four individual settings below." : "Uses Overall for all four effects below." )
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
    AimAssistScale_RefreshMode()
    AimAssistScale_Status( "" )
}

void function AimAssistScale_ToggleMode( var button )
{
    SetConVarInt( "aimassist_mode", GetConVarInt( "aimassist_mode" ) == 1 ? 0 : 1 )
    AimAssistScale_RefreshMode()
}

void function AimAssistScale_Apply( var button )
{
    array<float> values = [-1.0, -1.0, -1.0, -1.0, -1.0]
    foreach ( int i, var input in file.inputs )
    {
        string text = Hud_GetUTF8Text( input )
        if ( text == file.shown[i] )
            continue
        float limit = i == 4 ? 100.0 : AIMASSIST_SCALE_MAX_PCT
        try
        {
            float value = text.tofloat()
            if ( !( value >= 0.0 && value <= limit ) )
            {
                AimAssistScale_Status( format( "Enter a percentage from 0 to %.0f.", limit ) )
                return
            }
            values[i] = value
        }
        catch ( _ex )
        {
            AimAssistScale_Status( "Enter a numeric percentage in each edited field." )
            return
        }
    }
    foreach ( int i, string name in file.settings )
    {
        if ( values[i] >= 0.0 )
            SetConVarFloat( name, values[i] )
    }
    AimAssistScale_Refresh()
    AimAssistScale_Status( "Applied. Settings save automatically." )
}

void function AimAssistScale_ResetSettings( array<string> args = [] )
{
    SetConVarInt( "aimassist_mode", 0 )
    foreach ( string name in file.settings )
        SetConVarFloat( name, 0.0 )
    if ( file.menu != null && GetActiveMenu() == file.menu )
    {
        AimAssistScale_Refresh()
        AimAssistScale_Status( "Mode and all strengths set to zero." )
    }
    printt( "[AimAssistScale] Mode and all strengths set to zero." )
}

void function AimAssistScale_ResetButton( var button )
{
    AimAssistScale_ResetSettings( [] )
}
