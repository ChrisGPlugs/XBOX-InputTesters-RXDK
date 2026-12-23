//-----------------------------------------------------------------------------
// File: Mouse.cpp
//
// Desc: Handles debug mouse.
//
// Hist: 04.07.03 - Created
//
// Copyright (c) Microsoft Corporation. All rights reserved.
//-----------------------------------------------------------------------------
#include "mouse.h"
#include <stdio.h>
#include <wchar.h>


// Stores the current mask of all mice plugged in.
static DWORD                    g_dwMousePort           = 0;

// Stores the handles for all mice plugged in.
static HANDLE                   g_hMouseDevice[4]       = { 0, 0, 0, 0 };

// Stores the last packet number for each mouse.  
// We use this to know if the mouse data has changed.
static DWORD                    g_dwLastMousePacket[4]  = { 0, 0, 0, 0 };

// Stores tha actual mouse data.
XINPUT_STATE    g_MouseState[4];

// MOUSE_COMPAT_* for each port, read once when the mouse is opened.
static DWORD                    g_dwMouseCompat[4]      = { 0, 0, 0, 0 };
static WCHAR                    g_strMouseDetails[4][96];

// Ask the driver how it set the mouse up. XInputDebugGetMouseInfo is an RXDK
// extension: with an older RXDK (no such call) this reports nothing.
static DWORD ReadMouseCompat( DWORD dwPort, HANDLE hDevice )
{
#ifdef XINPUT_DEBUG_MOUSE_INFO_LEGACY_FAILS
    XINPUT_DEBUG_MOUSE_INFO Info;
    if( ERROR_SUCCESS != XInputDebugGetMouseInfo( hDevice, &Info ) )
        return MOUSE_COMPAT_NONE;
    printf( "INPUTTEST mouse port %lu flags 0x%02lx getreport %u x %u/%u wheel %u/%u"
            " report %u packet %u descriptor %u (status 0x%04x)\n",
            dwPort, Info.dwFlags, Info.bGetReportLength, Info.bXBit, Info.bXSize,
            Info.bWheelBit, Info.bWheelSize, Info.bReportBytes, Info.bMaxPacket,
            Info.wDescriptorLength, Info.wDescriptorStatus );
    if( dwPort < 4 )
        swprintf( g_strMouseDetails[dwPort], 96,
                  ( Info.dwFlags & XINPUT_DEBUG_MOUSE_INFO_REPORT_MODE )
                  ? L"own format  flags %02lX  get %u  desc %u/%04X  X %u/%u  W %u/%u  rep %u  pkt %u"
                  : L"boot  flags %02lX  get %u  desc %u/%04X  X %u/%u  W %u/%u  rep %u  pkt %u",
                  Info.dwFlags, Info.bGetReportLength, Info.wDescriptorLength, Info.wDescriptorStatus,
                  Info.bXBit, Info.bXSize, Info.bWheelBit, Info.bWheelSize,
                  Info.bReportBytes, Info.bMaxPacket );
    if( !( Info.dwFlags & ( XINPUT_DEBUG_MOUSE_INFO_BOOT_SET | XINPUT_DEBUG_MOUSE_INFO_REPORT_MODE ) ) )
        return MOUSE_COMPAT_NO_BOOT;
    if( Info.dwFlags & XINPUT_DEBUG_MOUSE_INFO_LEGACY_FAILS )
        return MOUSE_COMPAT_LEGACY;
    if( Info.dwFlags & XINPUT_DEBUG_MOUSE_INFO_LEGACY_UNKNOWN )
        return MOUSE_COMPAT_UNKNOWN;
    return MOUSE_COMPAT_OK;
#else
    (void)dwPort; (void)hDevice;
    return MOUSE_COMPAT_NONE;
#endif
}

void XBInput_GetMouseDetails( DWORD dwPort, WCHAR* strOut, int iLen )
{
    strOut[0] = 0;
    if( dwPort < 4 && g_hMouseDevice[dwPort] && iLen > 0 )
    {
        wcsncpy( strOut, g_strMouseDetails[dwPort], iLen - 1 );
        strOut[iLen - 1] = 0;
    }
}

DWORD XBInput_GetMouseCompat( DWORD dwPort )
{
    return ( dwPort < 4 && g_hMouseDevice[dwPort] ) ? g_dwMouseCompat[dwPort] : MOUSE_COMPAT_NONE;
}




//-----------------------------------------------------------------------------
// Name: XBInput_InitDebugMouse()
// Desc: Initialize Debug Mouse for use
//-----------------------------------------------------------------------------
HRESULT XBInput_InitDebugMouse()
{
    g_dwMousePort = XGetDevices( XDEVICE_TYPE_DEBUG_MOUSE );

    // We obtain the actual handle(s) below in the 
    // XInput_GetMouseInput function.

    return S_OK;
}




//-----------------------------------------------------------------------------
// Name: XBInput_GetMouseInput()
// Desc: Processes input from a debug mouse
//       Returns TRUE if ANY mouse that is plugged in changed state
//-----------------------------------------------------------------------------
DWORD XBInput_GetMouseInput()
{
    // See if a mouse is attached and get a handle to it, if it is.
    for( DWORD i=0; i < XGetPortCount(); i++ )
    {
        if( ( g_hMouseDevice[i] == NULL ) && ( g_dwMousePort & ( 1 << i ) ) ) 
        {
            // Get a handle to the device
            g_hMouseDevice[i] = XInputOpen( XDEVICE_TYPE_DEBUG_MOUSE, i, 
                                            XDEVICE_NO_SLOT, NULL );
            g_dwMouseCompat[i] = g_hMouseDevice[i] ? ReadMouseCompat( i, g_hMouseDevice[i] )
                                                   : MOUSE_COMPAT_NONE;
            if( !g_hMouseDevice[i] )
                g_strMouseDetails[i][0] = 0;
        }
    }

    // Check if mouse or mice were removed or attached.
    // We'll get the handle(s) next frame in the above code.
    DWORD dwNumInsertions, dwNumRemovals;
    if( XGetDeviceChanges( XDEVICE_TYPE_DEBUG_MOUSE, &dwNumInsertions, 
                           &dwNumRemovals ) )
    {
        // Loop through all ports and remove any mice that have been unplugged
        for( DWORD i=0; i < XGetPortCount(); i++ )
        {

            if( ( dwNumRemovals && ( 1 << i ) ) && 
                ( g_hMouseDevice[i] != NULL ) )
            {
                XInputClose( g_hMouseDevice[i] );
                g_hMouseDevice[i] = NULL;
            }
        }

        // Set the bits for all of the mice plugged in.
        // We get the handles on the next pass through.
        g_dwMousePort = dwNumInsertions;
    }

    // Poll the mouse.
    DWORD bMouseMoved = 0;
    for( DWORD i=0; i < XGetPortCount(); i++ )
    {
        if( g_hMouseDevice[i] )
            XInputGetState( g_hMouseDevice[i], &g_MouseState[i] );

        if( g_dwLastMousePacket[i] != g_MouseState[i].dwPacketNumber )
        {
            bMouseMoved |= (1 << i); 
            g_dwLastMousePacket[i] = g_MouseState[i].dwPacketNumber;
        }
    }

    return bMouseMoved;
}


