//-----------------------------------------------------------------------------
// File: launcher.cpp
//
// Input Testers launcher. Shows a card for each tester (gamepad, keyboard,
// mouse) and starts the chosen one with XLaunchNewImage. It can be driven with
// any of the three devices:
//   gamepad  - D-pad / left stick to choose, A or START to start
//   keyboard - arrow keys / Tab to choose, Enter or Space to start, or 1/2/3
//   mouse    - point at a card and click the left button
//
// Layout on disc (D:\ is this XBE's folder):
//   D:\default.xbe            this launcher        D:\Media\  its fonts + icons
//   D:\Gamepad\default.xbe    controller tester    (+ Media\)
//   D:\Keyboard\default.xbe   keyboard tester      (+ Media\)
//   D:\Mouse\default.xbe      mouse tester         (+ Media\)
//
// The testers draw a fixed 640x480 screen, so the launcher does the same.
// Serial log markers: "INPUTTEST READY", "INPUTTEST SCREEN launcher",
// "INPUTTEST select <n>", "INPUTTEST launch <path>".
//-----------------------------------------------------------------------------
#include <xtl.h>
#include <stdio.h>
#include <xbapp.h>
#include <xbfont.h>
#include <xbutil.h>
#include <xbinput.h>
#include <xbresource.h>
#include "icons.h"

//-----------------------------------------------------------------------------
// Menu items
//-----------------------------------------------------------------------------
struct TESTER
{
    const WCHAR* strName;
    const WCHAR* strDesc;
    const CHAR*  strPath;
    DWORD        dwIconOffset;
};

static const TESTER g_Testers[] =
{
    { L"Gamepad",  L"Sticks and buttons",      "D:\\Gamepad\\default.xbe",  icons_GamepadIcon_OFFSET  },
    { L"Keyboard", L"Typing console",          "D:\\Keyboard\\default.xbe", icons_KeyboardIcon_OFFSET },
    { L"Mouse",    L"Buttons and wheel",       "D:\\Mouse\\default.xbe",    icons_MouseIcon_OFFSET    },
};
static const int NUM_TESTERS = sizeof(g_Testers) / sizeof(g_Testers[0]);

// Card layout (640x480, inside the title-safe area)
static const FLOAT CARD_W   = 164.0f;
static const FLOAT CARD_H   = 214.0f;
static const FLOAT CARD_GAP = 22.0f;
static const FLOAT CARD_Y   = 128.0f;
static const FLOAT CARD_X0  = ( 640.0f - ( 3 * CARD_W + 2 * CARD_GAP ) ) / 2.0f;

struct TLVERTEX
{
    FLOAT x, y, z, rhw;
    DWORD color;
    FLOAT u, v;
};
#define FVF_TLVERTEX ( D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 )




//-----------------------------------------------------------------------------
// Debug keyboard and mouse (USB devices on the controller ports)
//-----------------------------------------------------------------------------
static HANDLE g_hKeyboard[4];
static HANDLE g_hMouse[4];
static DWORD  g_dwMousePacket[4];
static BOOL   g_bKeyQueueReady = FALSE;

static VOID OpenDevices( XPP_DEVICE_TYPE* pType, HANDLE* phDevices, DWORD dwInsert,
                         DWORD dwRemove )
{
    for( DWORD i = 0; i < 4; i++ )
    {
        if( ( dwRemove & ( 1 << i ) ) && phDevices[i] )
        {
            XInputClose( phDevices[i] );
            phDevices[i] = NULL;
        }
        if( ( dwInsert & ( 1 << i ) ) && !phDevices[i] )
        {
            XINPUT_POLLING_PARAMETERS poll;
            poll.fAutoPoll       = TRUE;
            poll.fInterruptOut   = TRUE;
            poll.bInputInterval  = 8;
            poll.bOutputInterval = 8;
            poll.ReservedMBZ1    = 0;
            poll.ReservedMBZ2    = 0;
            phDevices[i] = XInputOpen( pType, i, XDEVICE_NO_SLOT, &poll );
        }
    }
}

static VOID InitKeyboardAndMouse()
{
    XINPUT_DEBUG_KEYQUEUE_PARAMETERS kq;
    kq.dwFlags          = XINPUT_DEBUG_KEYQUEUE_FLAG_KEYDOWN | XINPUT_DEBUG_KEYQUEUE_FLAG_KEYREPEAT;
    kq.dwQueueSize      = 25;
    kq.dwRepeatDelay    = 400;
    kq.dwRepeatInterval = 120;
    g_bKeyQueueReady = ( ERROR_SUCCESS == XInputDebugInitKeyboardQueue( &kq ) );

    OpenDevices( XDEVICE_TYPE_DEBUG_KEYBOARD, g_hKeyboard,
                 XGetDevices( XDEVICE_TYPE_DEBUG_KEYBOARD ), 0 );
    OpenDevices( XDEVICE_TYPE_DEBUG_MOUSE, g_hMouse,
                 XGetDevices( XDEVICE_TYPE_DEBUG_MOUSE ), 0 );
}

static VOID PollDeviceChanges()
{
    DWORD dwIns, dwRem;
    if( XGetDeviceChanges( XDEVICE_TYPE_DEBUG_KEYBOARD, &dwIns, &dwRem ) )
        OpenDevices( XDEVICE_TYPE_DEBUG_KEYBOARD, g_hKeyboard, dwIns, dwRem );
    if( XGetDeviceChanges( XDEVICE_TYPE_DEBUG_MOUSE, &dwIns, &dwRem ) )
        OpenDevices( XDEVICE_TYPE_DEBUG_MOUSE, g_hMouse, dwIns, dwRem );
}

static BOOL AnyOpen( const HANDLE* ph )
{
    return ph[0] || ph[1] || ph[2] || ph[3];
}




//-----------------------------------------------------------------------------
// Application
//-----------------------------------------------------------------------------
class CXBoxSample : public CXBApplication
{
    CXBFont       m_Font16;
    CXBFont       m_Font12;
    CXBPackedResource m_xprIcons;

    int    m_iSelected;
    FLOAT  m_fStickRepeat;      // seconds until the held stick moves again
    FLOAT  m_fCursorX, m_fCursorY;
    BOOL   m_bCursorShown;
    BYTE   m_bLastMouseButtons;
    int    m_iLaunching;        // -1, or the item being started
    FLOAT  m_fLaunchTimer;
    WCHAR  m_strError[128];

    VOID   Select( int i, const CHAR* strHow );
    VOID   StartTester( int i );
    VOID   DoLaunch();
    int    CardAt( FLOAT x, FLOAT y );

    VOID   DrawQuad( FLOAT x0, FLOAT y0, FLOAT x1, FLOAT y1, DWORD dwColor );
    VOID   DrawFrame( FLOAT x0, FLOAT y0, FLOAT x1, FLOAT y1, FLOAT t, DWORD dwColor );
    VOID   DrawIcon( LPDIRECT3DTEXTURE8 pTex, FLOAT cx, FLOAT cy, FLOAT size, DWORD dwColor );
    VOID   DrawCursor( FLOAT x, FLOAT y );

public:
    HRESULT Initialize();
    HRESULT FrameMove();
    HRESULT Render();

    CXBoxSample();
};




//-----------------------------------------------------------------------------
// Name: main()
//-----------------------------------------------------------------------------
VOID __cdecl main()
{
    CXBoxSample xbApp;
    if( FAILED( xbApp.Create() ) )
    {
        printf( "INPUTTEST FAIL could not create the launcher\n" );
        return;
    }
    xbApp.Run();
}




CXBoxSample::CXBoxSample()
            :CXBApplication()
{
    m_iSelected         = 0;
    m_fStickRepeat      = 0.0f;
    m_fCursorX          = 320.0f;
    m_fCursorY          = 400.0f;
    m_bCursorShown      = FALSE;
    m_bLastMouseButtons = 0;
    m_iLaunching        = -1;
    m_fLaunchTimer      = 0.0f;
    m_strError[0]       = L'\0';
}




HRESULT CXBoxSample::Initialize()
{
    if( FAILED( m_Font16.Create( "Font16.xpr" ) ) )
        return XBAPPERR_MEDIANOTFOUND;
    if( FAILED( m_Font12.Create( "Font12.xpr" ) ) )
        return XBAPPERR_MEDIANOTFOUND;
    if( FAILED( m_xprIcons.Create( "Icons.xpr" ) ) )
        return XBAPPERR_MEDIANOTFOUND;

    InitKeyboardAndMouse();

    printf( "INPUTTEST READY\n" );
    printf( "INPUTTEST SCREEN launcher\n" );
    return S_OK;
}




VOID CXBoxSample::Select( int i, const CHAR* strHow )
{
    if( i < 0 ) i = NUM_TESTERS - 1;
    if( i >= NUM_TESTERS ) i = 0;
    if( i != m_iSelected )
    {
        m_iSelected = i;
        printf( "INPUTTEST select %d (%s)\n", i, strHow );
    }
}




VOID CXBoxSample::StartTester( int i )
{
    if( m_iLaunching >= 0 )
        return;
    m_iSelected    = i;
    m_iLaunching   = i;
    m_fLaunchTimer = 0.0f;
    m_strError[0]  = L'\0';
}




// Runs a few frames after StartTester so the "Starting..." text is visible.
VOID CXBoxSample::DoLaunch()
{
    const TESTER& t = g_Testers[m_iLaunching];
    printf( "INPUTTEST launch %s\n", t.strPath );
    if( GetFileAttributesA( t.strPath ) == (DWORD)0xFFFFFFFF )
    {
        swprintf( m_strError, L"%ls tester not found on this disc", t.strName );
        printf( "INPUTTEST error: %s missing\n", t.strPath );
    }
    else
    {
        DWORD dwErr = XLaunchNewImage( t.strPath, NULL );   // no return on success
        swprintf( m_strError, L"Could not start the %ls tester (error %lu)", t.strName, dwErr );
        printf( "INPUTTEST error: launch failed %lu\n", dwErr );
    }
    m_iLaunching = -1;
}




int CXBoxSample::CardAt( FLOAT x, FLOAT y )
{
    for( int i = 0; i < NUM_TESTERS; i++ )
    {
        FLOAT cx = CARD_X0 + i * ( CARD_W + CARD_GAP );
        if( x >= cx && x < cx + CARD_W && y >= CARD_Y && y < CARD_Y + CARD_H )
            return i;
    }
    return -1;
}




HRESULT CXBoxSample::FrameMove()
{
    if( m_iLaunching >= 0 )
    {
        m_fLaunchTimer += m_fElapsedTime;
        if( m_fLaunchTimer > 0.15f )
            DoLaunch();
        return S_OK;
    }

    PollDeviceChanges();

    // ---- Gamepad (all pads merged) ----
    XBGAMEPAD* pPad = &m_DefaultGamepad;
    if( pPad->wPressedButtons & XINPUT_GAMEPAD_DPAD_LEFT )  Select( m_iSelected - 1, "pad" );
    if( pPad->wPressedButtons & XINPUT_GAMEPAD_DPAD_RIGHT ) Select( m_iSelected + 1, "pad" );

    if( pPad->fX1 < -0.5f || pPad->fX1 > 0.5f )
    {
        m_fStickRepeat -= m_fElapsedTime;
        if( m_fStickRepeat <= 0.0f )
        {
            Select( m_iSelected + ( pPad->fX1 > 0.0f ? 1 : -1 ), "stick" );
            m_fStickRepeat = 0.35f;
        }
    }
    else
        m_fStickRepeat = 0.0f;

    if( pPad->bPressedAnalogButtons[XINPUT_GAMEPAD_A] ||
        ( pPad->wPressedButtons & XINPUT_GAMEPAD_START ) )
    {
        StartTester( m_iSelected );
        return S_OK;
    }

    // ---- Keyboard ----
    XINPUT_DEBUG_KEYSTROKE key;
    while( g_bKeyQueueReady && ERROR_SUCCESS == XInputDebugGetKeystroke( &key ) )
    {
        if( key.Flags & XINPUT_DEBUG_KEYSTROKE_FLAG_KEYUP )
            continue;
        if( key.VirtualKey == VK_LEFT || key.VirtualKey == VK_UP ||
            ( key.VirtualKey == VK_TAB && ( key.Flags & XINPUT_DEBUG_KEYSTROKE_FLAG_SHIFT ) ) )
            Select( m_iSelected - 1, "keyboard" );
        else if( key.VirtualKey == VK_RIGHT || key.VirtualKey == VK_DOWN || key.VirtualKey == VK_TAB )
            Select( m_iSelected + 1, "keyboard" );
        else if( key.VirtualKey == VK_RETURN || key.VirtualKey == VK_SPACE )
        {
            if( !( key.Flags & XINPUT_DEBUG_KEYSTROKE_FLAG_REPEAT ) )
                StartTester( m_iSelected );
        }
        else if( key.Ascii >= '1' && key.Ascii <= '0' + NUM_TESTERS )
            StartTester( key.Ascii - '1' );
        else if( key.Ascii == 'g' || key.Ascii == 'G' ) StartTester( 0 );
        else if( key.Ascii == 'k' || key.Ascii == 'K' ) StartTester( 1 );
        else if( key.Ascii == 'm' || key.Ascii == 'M' ) StartTester( 2 );
        if( m_iLaunching >= 0 )
            return S_OK;
    }

    // ---- Mouse ----
    BYTE bButtons = 0;
    for( DWORD i = 0; i < 4; i++ )
    {
        XINPUT_STATE st;
        if( g_hMouse[i] && ERROR_SUCCESS == XInputGetState( g_hMouse[i], &st ) )
        {
            if( st.dwPacketNumber != g_dwMousePacket[i] )
            {
                g_dwMousePacket[i] = st.dwPacketNumber;
                if( st.DebugMouse.cMickeysX || st.DebugMouse.cMickeysY )
                {
                    m_fCursorX += st.DebugMouse.cMickeysX * 1.5f;
                    m_fCursorY += st.DebugMouse.cMickeysY * 1.5f;
                    m_bCursorShown = TRUE;
                }
            }
            bButtons |= st.DebugMouse.bButtons;
        }
    }
    if( m_fCursorX < 0.0f )   m_fCursorX = 0.0f;
    if( m_fCursorX > 639.0f ) m_fCursorX = 639.0f;
    if( m_fCursorY < 0.0f )   m_fCursorY = 0.0f;
    if( m_fCursorY > 479.0f ) m_fCursorY = 479.0f;
    if( !AnyOpen( g_hMouse ) )
        m_bCursorShown = FALSE;

    if( m_bCursorShown )
    {
        int iHover = CardAt( m_fCursorX, m_fCursorY );
        static int s_iLastHover = -1;
        if( iHover >= 0 && iHover != s_iLastHover )
            Select( iHover, "mouse" );
        s_iLastHover = iHover;

        BOOL bClick = ( bButtons & XINPUT_DEBUG_MOUSE_LEFT_BUTTON ) &&
                      !( m_bLastMouseButtons & XINPUT_DEBUG_MOUSE_LEFT_BUTTON );
        if( bClick && iHover >= 0 )
            StartTester( iHover );
    }
    m_bLastMouseButtons = bButtons;

    return S_OK;
}




//-----------------------------------------------------------------------------
// Drawing helpers (screen-space quads)
//-----------------------------------------------------------------------------
VOID CXBoxSample::DrawQuad( FLOAT x0, FLOAT y0, FLOAT x1, FLOAT y1, DWORD dwColor )
{
    TLVERTEX v[4] =
    {
        { x0, y0, 0.0f, 1.0f, dwColor, 0.0f, 0.0f },
        { x1, y0, 0.0f, 1.0f, dwColor, 0.0f, 0.0f },
        { x0, y1, 0.0f, 1.0f, dwColor, 0.0f, 0.0f },
        { x1, y1, 0.0f, 1.0f, dwColor, 0.0f, 0.0f },
    };
    m_pd3dDevice->SetTexture( 0, NULL );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG2 );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG2 );
    m_pd3dDevice->SetVertexShader( FVF_TLVERTEX );
    m_pd3dDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof(TLVERTEX) );
}

VOID CXBoxSample::DrawFrame( FLOAT x0, FLOAT y0, FLOAT x1, FLOAT y1, FLOAT t, DWORD dwColor )
{
    DrawQuad( x0, y0, x1, y0 + t, dwColor );
    DrawQuad( x0, y1 - t, x1, y1, dwColor );
    DrawQuad( x0, y0 + t, x0 + t, y1 - t, dwColor );
    DrawQuad( x1 - t, y0 + t, x1, y1 - t, dwColor );
}

VOID CXBoxSample::DrawIcon( LPDIRECT3DTEXTURE8 pTex, FLOAT cx, FLOAT cy, FLOAT size, DWORD dwColor )
{
    FLOAT h = size / 2.0f;
    TLVERTEX v[4] =
    {
        { cx - h, cy - h, 0.0f, 1.0f, dwColor, 0.0f, 0.0f },
        { cx + h, cy - h, 0.0f, 1.0f, dwColor, 1.0f, 0.0f },
        { cx - h, cy + h, 0.0f, 1.0f, dwColor, 0.0f, 1.0f },
        { cx + h, cy + h, 0.0f, 1.0f, dwColor, 1.0f, 1.0f },
    };
    m_pd3dDevice->SetTexture( 0, pTex );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE );
    m_pd3dDevice->SetVertexShader( FVF_TLVERTEX );
    m_pd3dDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof(TLVERTEX) );
    m_pd3dDevice->SetTexture( 0, NULL );
}

// Arrow pointer: dark outline triangle with a white one inside.
VOID CXBoxSample::DrawCursor( FLOAT x, FLOAT y )
{
    TLVERTEX o[3] =
    {
        { x - 2.0f,  y - 3.0f,  0.0f, 1.0f, 0xff000000, 0.0f, 0.0f },
        { x + 15.0f, y + 15.0f, 0.0f, 1.0f, 0xff000000, 0.0f, 0.0f },
        { x - 2.0f,  y + 23.0f, 0.0f, 1.0f, 0xff000000, 0.0f, 0.0f },
    };
    TLVERTEX f[3] =
    {
        { x,         y,         0.0f, 1.0f, 0xffffffff, 0.0f, 0.0f },
        { x + 11.0f, y + 13.0f, 0.0f, 1.0f, 0xffffffff, 0.0f, 0.0f },
        { x,         y + 18.0f, 0.0f, 1.0f, 0xffffffff, 0.0f, 0.0f },
    };
    m_pd3dDevice->SetTexture( 0, NULL );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_SELECTARG2 );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2 );
    m_pd3dDevice->SetVertexShader( FVF_TLVERTEX );
    m_pd3dDevice->DrawPrimitiveUP( D3DPT_TRIANGLELIST, 1, o, sizeof(TLVERTEX) );
    m_pd3dDevice->DrawPrimitiveUP( D3DPT_TRIANGLELIST, 1, f, sizeof(TLVERTEX) );
}




HRESULT CXBoxSample::Render()
{
    RenderGradientBackground( 0xff0a2a78, 0xff000814 );

    m_pd3dDevice->SetRenderState( D3DRS_ZENABLE,          FALSE );
    m_pd3dDevice->SetRenderState( D3DRS_CULLMODE,         D3DCULL_NONE );
    m_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
    m_pd3dDevice->SetRenderState( D3DRS_SRCBLEND,         D3DBLEND_SRCALPHA );
    m_pd3dDevice->SetRenderState( D3DRS_DESTBLEND,        D3DBLEND_INVSRCALPHA );
    m_pd3dDevice->SetRenderState( D3DRS_ALPHATESTENABLE,  FALSE );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ADDRESSU,  D3DTADDRESS_CLAMP );
    m_pd3dDevice->SetTextureStageState( 0, D3DTSS_ADDRESSV,  D3DTADDRESS_CLAMP );
    m_pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
    m_pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE );

    // Device status per card
    int nPads = 0;
    for( DWORD i = 0; i < 4; i++ )
        if( m_Gamepad[i].hDevice ) nPads++;
    BOOL bConnected[3] = { nPads > 0, AnyOpen( g_hKeyboard ), AnyOpen( g_hMouse ) };

    FLOAT fPulse = 0.5f + 0.5f * sinf( m_fAppTime * 4.0f );

    // Cards
    for( int i = 0; i < NUM_TESTERS; i++ )
    {
        BOOL  bSel = ( i == m_iSelected );
        FLOAT x0 = CARD_X0 + i * ( CARD_W + CARD_GAP );
        FLOAT y0 = CARD_Y;
        DrawQuad( x0, y0, x0 + CARD_W, y0 + CARD_H, bSel ? 0x903a64c8 : 0x60000000 );
        if( bSel )
        {
            DWORD a = 0xb0 + (DWORD)( 0x4f * fPulse );
            DrawFrame( x0 - 3, y0 - 3, x0 + CARD_W + 3, y0 + CARD_H + 3, 4.0f,
                       ( a << 24 ) | 0x00ffd040 );
        }
        else
            DrawFrame( x0, y0, x0 + CARD_W, y0 + CARD_H, 1.0f, 0x60ffffff );

        LPDIRECT3DTEXTURE8 pTex = m_xprIcons.GetTexture( g_Testers[i].dwIconOffset );
        DrawIcon( pTex, x0 + CARD_W / 2, y0 + 76.0f, bSel ? 136.0f : 120.0f,
                  bSel ? 0xffffffff : 0xc0d0d0d0 );
    }

    if( m_bCursorShown )
        DrawCursor( m_fCursorX, m_fCursorY );

    // Text
    m_Font16.Begin();
    m_Font16.SetScaleFactors( 1.6f, 1.6f );
    m_Font16.DrawText( 320, 44, 0xffffffff, L"Input Testers", XBFONT_CENTER_X );
    m_Font16.SetScaleFactors( 1.0f, 1.0f );
    m_Font16.DrawText( 320, 86, 0xffa0b8e8, L"Choose a tester", XBFONT_CENTER_X );

    for( int i = 0; i < NUM_TESTERS; i++ )
    {
        BOOL  bSel = ( i == m_iSelected );
        FLOAT cx = CARD_X0 + i * ( CARD_W + CARD_GAP ) + CARD_W / 2;
        m_Font16.DrawText( cx, CARD_Y + 150, bSel ? 0xffffffff : 0xffb0b0b0,
                           g_Testers[i].strName, XBFONT_CENTER_X );
    }
    m_Font16.End();

    m_Font12.Begin();
    for( int i = 0; i < NUM_TESTERS; i++ )
    {
        FLOAT cx = CARD_X0 + i * ( CARD_W + CARD_GAP ) + CARD_W / 2;
        m_Font12.DrawText( cx, CARD_Y + 172, 0xffc0c8d8, g_Testers[i].strDesc, XBFONT_CENTER_X );
        WCHAR strStatus[32];
        if( i == 0 && nPads > 1 )
            swprintf( strStatus, L"%d connected", nPads );
        else
            wcscpy( strStatus, bConnected[i] ? L"Connected" : L"Not connected" );
        m_Font12.DrawText( cx, CARD_Y + 190, bConnected[i] ? 0xff60e070 : 0xff808080,
                           strStatus, XBFONT_CENTER_X );
    }

    if( m_iLaunching >= 0 )
    {
        WCHAR str[64];
        swprintf( str, L"Starting the %ls tester...", g_Testers[m_iLaunching].strName );
        m_Font12.DrawText( 320, 356, 0xffffd040, str, XBFONT_CENTER_X );
    }
    else if( m_strError[0] )
        m_Font12.DrawText( 320, 356, 0xffff6060, m_strError, XBFONT_CENTER_X );

    m_Font12.DrawText( 320, 380, 0xffd0d8e8, L"Gamepad: D-pad or stick to choose, A to start", XBFONT_CENTER_X );
    m_Font12.DrawText( 320, 397, 0xffd0d8e8, L"Keyboard: arrow keys to choose, Enter to start (or 1, 2, 3)", XBFONT_CENTER_X );
    m_Font12.DrawText( 320, 414, 0xffd0d8e8, L"Mouse: point at a tester and click", XBFONT_CENTER_X );
    m_Font12.DrawText( 320, 431, 0xff8898b8, L"In a tester, hold LT + RT + BACK to come back here", XBFONT_CENTER_X );
    m_Font12.End();

    m_pd3dDevice->Present( NULL, NULL, NULL, NULL );
    return S_OK;
}
