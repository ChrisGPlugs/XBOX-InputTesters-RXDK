//-----------------------------------------------------------------------------
// launcher_link.h - glue between a tester and the Input Testers launcher.
//
// The launcher lives at D:\default.xbe and starts each tester from its own
// folder (D:\Gamepad\default.xbe, ...). XLaunchNewImage keeps the D: mapping,
// so a tester started that way still sees the launcher's folder as D:\ and
// finds its media in D:\<folder>\Media\. Started on its own, a tester has its
// media in D:\Media\ as usual.
//
// Return to the launcher: hold LT + RT + BACK for one second (any pad).
//-----------------------------------------------------------------------------
#pragma once

#include <xtl.h>
#include <stdio.h>
#include "xbutil.h"
#include "xbinput.h"

static BOOL  g_bFromLauncher = FALSE;
static FLOAT g_fReturnHold   = 0.0f;

static inline BOOL LL_FileExists( const CHAR* strPath )
{
    return GetFileAttributesA( strPath ) != (DWORD)0xFFFFFFFF;
}

// Call first thing in main(). strFolder is this tester's folder in the
// launcher's layout, e.g. "Gamepad".
static inline VOID LL_Init( const CHAR* strFolder, const CHAR* strName )
{
    CHAR strPath[64];
    sprintf( strPath, "D:\\%s\\default.xbe", strFolder );
    if( LL_FileExists( strPath ) )
    {
        g_bFromLauncher = TRUE;
        sprintf( strPath, "D:\\%s\\Media\\", strFolder );
        XBUtil_SetMediaPath( strPath );
    }
    printf( "INPUTTEST SCREEN %s (%s)\n", strName,
            g_bFromLauncher ? "from launcher" : "standalone" );
}

// Leaves for the launcher (or the dashboard when run on its own). No return.
static inline VOID LL_ReturnToLauncher()
{
    printf( "INPUTTEST returning to launcher\n" );
    if( g_bFromLauncher )
        XLaunchNewImage( "D:\\default.xbe", NULL );
    LD_LAUNCH_DASHBOARD LaunchData = { XLD_LAUNCH_DASHBOARD_MAIN_MENU };
    XLaunchNewImage( NULL, (LAUNCH_DATA*)&LaunchData );
}

// Call once per frame with the merged pad (m_DefaultGamepad) and frame time.
static inline VOID LL_CheckPadCombo( const XBGAMEPAD* pPad, FLOAT fElapsed )
{
    BOOL bHeld = pPad->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]  > 32 &&
                 pPad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] > 32 &&
                 ( pPad->wButtons & XINPUT_GAMEPAD_BACK );
    g_fReturnHold = bHeld ? g_fReturnHold + fElapsed : 0.0f;
    if( g_fReturnHold >= 1.0f )
        LL_ReturnToLauncher();
}
