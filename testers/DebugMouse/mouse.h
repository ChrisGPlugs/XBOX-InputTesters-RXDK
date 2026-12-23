//-----------------------------------------------------------------------------
// File: mouse.h
//
// Desc: Handles debug keyboard.
//
// Hist: 04.07.03 - Created
//
// Copyright (c) Microsoft Corporation. All rights reserved.
//-----------------------------------------------------------------------------
#ifndef MOUSE_H
#define MOUSE_H

// Enable a debug mouse if one is attached to the Xbox Debug/Dev Kit.
#define DEBUG_MOUSE





#include <xtl.h>




//-----------------------------------------------------------------------------
// Name: XBInput_InitDebugMouse()
// Desc: Initialise Debug Mouse for use
//-----------------------------------------------------------------------------
HRESULT XBInput_InitDebugMouse();




//-----------------------------------------------------------------------------
// Name: XBInput_GetMouseInput()
// Desc: Processes input from a debug mouse.  Returns mask values for the 
//       ports that the mouse state changed on.
//       (i.e. someone moved the mouse or pushed a mouse button)
//-----------------------------------------------------------------------------
DWORD XBInput_GetMouseInput();




// Stores tha actual mouse data.
extern XINPUT_STATE             g_MouseState[4];

// What the mouse driver found when it opened the mouse in a port, with an RXDK
// that has XInputDebugGetMouseInfo (see mouse.cpp). Values for MOUSE_COMPAT_*.
#define MOUSE_COMPAT_NONE       0   // no mouse, or this RXDK can't tell
#define MOUSE_COMPAT_OK         1   // older XDK-built apps read this mouse too
#define MOUSE_COMPAT_LEGACY     2   // only newer RXDK apps read it
#define MOUSE_COMPAT_UNKNOWN    3   // couldn't tell
#define MOUSE_COMPAT_NO_BOOT    4   // the mouse refused boot mode
DWORD XBInput_GetMouseCompat( DWORD dwPort );
// One line of driver details for the mouse in a port (empty if none).
void XBInput_GetMouseDetails( DWORD dwPort, WCHAR* strOut, int iLen );




#endif

