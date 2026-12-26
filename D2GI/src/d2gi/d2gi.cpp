
#include "../common/common.h"
#include "../common/utils.h"
#include "../common/m3x4.h"
#include "../common/frect.h"
#include "../common/logger.h"
#include "../common/dir.h"

#include "d2gi.h"
#include "d2gi_ddraw.h"
#include "d2gi_prim_flip_surf.h"
#include "d2gi_backbuf_surf.h"
#include "d2gi_blitter.h"
#include "d2gi_prim_single_surf.h"
#include "d2gi_sysmem_surf.h"
#include "d2gi_texture.h"
#include "d2gi_strided_renderer.h"
#include "d2gi_hooks.h"
#include "d2gi/configuration/dialog/dialog.h"
#include "d2gi/window_mode.h"

#include <algorithm>
#include <cmath>

#include <shlwapi.h>
#include <windowsx.h>

#pragma comment(lib, "d3d9.lib")

using D3D9::IDirect3D9;
using ConfigurationDialog = d2gi::configuration::dialog::Dialog;
using d2gi::WindowMode;

float D2GI::m_LastBltX, D2GI::m_LastBltY;

D2GI::D2GI(IDirect3D9* direct3d)
        : direct3d_(direct3d),
          capability_synchronizer_(*direct3d),
          m_Blitter(this),
          m_StridedRenderer(this),
          m_MinimapRenderer(this) {
    m_pDev = NULL;
    m_pBackBufferCopy = NULL;
    m_pBackBufferCopySurf = NULL;
    m_pfnOriginalWndProc = NULL;

    m_eRenderState = RS_UNKNOWN;
    m_bColorKeyEnabled = FALSE;

    ZeroMemory(m_lpCurrentTextures, sizeof(m_lpCurrentTextures));

    m_pDirectDrawProxy = new D2GIDirectDraw(this);
}


D2GI::~D2GI()
{
    ReleaseResources(/*bResettingDevice=*/ false);

    DetachWndProc();

    RELEASE(m_pDev);
    RELEASE(direct3d_);
}

void D2GI::Initialize(bool is_first_time) {
    configuration_.LoadFromFile();
    capability_synchronizer_.SynchronizeConfigurationWithCapabilities(configuration_);

#ifdef DEVICE_CAPS_DUMP
    if (is_first_time)
        capability_synchronizer_.DumpCapabilities();
#endif

    if (is_first_time && configuration_.GetConfiguratorSettings().is_enabled_on_game_startup) {
        ConfigurationDialog dialog(configuration_, capability_synchronizer_);

        dialog.Show();
        configuration_.SaveToFile();
    }

    capability_synchronizer_.ResolveConfigurationAutoValues(configuration_);

    frame_limiter_.SetLimit(configuration_.GetVideoSettings().frame_limit);

    if (is_first_time)
        D2GIHookInjector::InjectHooks(configuration_);
}

Microsoft::WRL::ComPtr<D3D9::IDirect3DSurface9> D2GI::GetScreenshotSource() const
{
    Microsoft::WRL::ComPtr<D3D9::IDirect3DSurface9> result;
    if (m_eRenderState == RS_BACKBUFFER_STREAMING)
    {
        D2GIPrimaryFlippableSurface* pPrimSurf = m_pDirectDrawProxy->GetPrimaryFlippableSurface();
        result = pPrimSurf->GetBackBufferSurface()->GetD3D9WritingSurface();
    }
    else if (m_eRenderState == RS_BACKBUFFER_BLITTING || m_eRenderState == RS_3D_RENDERING)
    {
        m_pDev->GetRenderTarget(0, result.GetAddressOf());
    }

    return result;
}

void D2GI::OnBeginMinimapDraw()
{
    m_eRenderState = RS_3D_RENDERING;
    m_MinimapRenderer.BeginMinimapDraw();
}

void D2GI::OnEndMinimapDraw()
{
    m_eRenderState = RS_3D_RENDERING;
    m_MinimapRenderer.EndMinimapDraw();
}

void D2GI::OnDrawBridgeLightingPrimitive(D3D7::D3DPRIMITIVETYPE pt, DWORD dwFVF, LPVOID pVerts, DWORD dwVertCount, DWORD dwFlags)
{
    // No need to reset the texture and states, other blocks set-up their materials (and those states) again.
    // Not all those states were wrong previously, but let's not rely on the state of the previous effect that was drawn.
    OnTextureSet(0, nullptr);
    m_pDev->SetRenderState(D3D9::D3DRS_DIFFUSEMATERIALSOURCE, D3D9::D3DMCS_COLOR1);
    m_pDev->SetRenderState(D3D9::D3DRS_EMISSIVEMATERIALSOURCE, D3D9::D3DMCS_COLOR1);

    m_pDev->SetRenderState(D3D9::D3DRS_FOGENABLE, TRUE);
    m_pDev->SetRenderState(D3D9::D3DRS_ZENABLE, D3D9::D3DZB_TRUE);
    m_pDev->SetRenderState(D3D9::D3DRS_ZWRITEENABLE, TRUE);
    m_pDev->SetRenderState(D3D9::D3DRS_ZFUNC, D3D9::D3DCMP_LESSEQUAL);

    DrawPrimitive(pt, dwFVF, FALSE, pVerts, dwVertCount, nullptr, 0, dwFlags);
}

VOID D2GI::OnDirectDrawReleased()
{
    delete this;
}


VOID D2GI::OnCooperativeLevelSet(HWND hWnd, DWORD dwFlags)
{
    m_hWnd = hWnd;

    Logger::SetHWND(hWnd);
    AttachWndProc();
    SetupWindow();
}

void D2GI::OnDisplayModeSet(DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwFlags) {
    m_dwOriginalWidth = dwWidth;
    m_dwOriginalHeight = dwHeight;
    m_dwOriginalBPP = dwBPP;

    ResetD3D9Device();

    auto& settings = configuration_.GetVideoSettings();

    m_fWidthScale = (FLOAT)settings.width / (FLOAT)m_dwOriginalWidth;
    m_fHeightScale = (FLOAT)settings.height / (FLOAT)m_dwOriginalHeight;
    m_fAspectRatioScale = ((FLOAT)settings.width / (FLOAT)settings.height);
    m_fAspectRatioScale /= ((FLOAT)m_dwOriginalWidth / (FLOAT)m_dwOriginalHeight);
}

VOID D2GI::ReleaseResources(bool bResettingDevice)
{
    m_MinimapRenderer.ReleaseResources(bResettingDevice);

    m_pDirectDrawProxy->ReleaseResources(bResettingDevice);
    m_Blitter.ReleaseResource(bResettingDevice);
    m_StridedRenderer.ReleaseResource(bResettingDevice);

    RELEASE(m_pDepthStencilSurf);
    RELEASE(m_pMSAASurf);

    RELEASE(m_pBackBufferCopySurf);
    RELEASE(m_pBackBufferCopy);
}


VOID D2GI::LoadResources(bool bResettingDevice)
{
    m_pDirectDrawProxy->LoadResources(bResettingDevice);
    m_Blitter.LoadResource(bResettingDevice);
    m_StridedRenderer.LoadResource(bResettingDevice);

    m_MinimapRenderer.LoadResources(bResettingDevice);
}


void D2GI::ResetD3D9Device() {
    if (m_pDev != nullptr) {
        HRESULT hr;
        while ((hr = m_pDev->TestCooperativeLevel()) == D3DERR_DEVICELOST)
            Sleep(50);

        if (FAILED(hr) && hr != D3DERR_DEVICENOTRESET)
            Logger::Error(TEXT("Failed to ready the D3D9 device for resetting"));
    }

    ReleaseResources(/*bResettingDevice=*/ true);

    auto& settings = configuration_.GetVideoSettings();

    D3D9::D3DPRESENT_PARAMETERS present_parameters;
    ZeroMemory(&present_parameters, sizeof(present_parameters));
    present_parameters.AutoDepthStencilFormat = D3D9::D3DFMT_UNKNOWN;
    present_parameters.EnableAutoDepthStencil = false;
    present_parameters.BackBufferCount = 1;
    present_parameters.BackBufferWidth = settings.width;
    present_parameters.BackBufferHeight = settings.height;
    present_parameters.BackBufferFormat = capability_synchronizer_.GetDisplayBufferPixelFormat();
    present_parameters.FullScreen_RefreshRateInHz = settings.IsFullscreenEnabled() ? settings.refresh_rate : D3DPRESENT_RATE_DEFAULT;
    present_parameters.SwapEffect = D3D9::D3DSWAPEFFECT_FLIP;
    present_parameters.Windowed = !settings.IsFullscreenEnabled();
    present_parameters.PresentationInterval = settings.is_vertical_sync_enabled ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;

    if (m_pDev == nullptr) {
        if (FAILED(direct3d_->CreateDevice(D3DADAPTER_DEFAULT, D3D9::D3DDEVTYPE_HAL, m_hWnd,
                                           D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED | D3DCREATE_FPU_PRESERVE,
                                           &present_parameters, &m_pDev))) {
            Logger::Error(T("Failed to create D3D9 device"));
        }

        capability_synchronizer_.SynchronizeWithDevice(*m_pDev);
        capability_synchronizer_.SynchronizeConfigurationWithCapabilities(configuration_);
        
#ifdef DEVICE_CAPS_DUMP
        static bool are_capabilities_dumped = false;
        if (!are_capabilities_dumped) {
            capability_synchronizer_.DumpCapabilities();
            are_capabilities_dumped = true;
        }
#endif
    } else {
        if (FAILED(m_pDev->Reset(&present_parameters)))
            Logger::Error(T("Failed to reset D3D9 device"));
    }

    Logger::Log(T("Setting %ux%u mode (fullscreen: %s)"), present_parameters.BackBufferWidth, present_parameters.BackBufferHeight,
                present_parameters.Windowed ? T("off") : T("on"));

    if (settings.IsAnisotropyEnabled()) {
        Logger::Log(T("Anisotropy: using %ux"), settings.anisotropy_level);
        for (DWORD stage = 0; stage < 8; stage++)
            m_pDev->SetSamplerState(stage, D3D9::D3DSAMP_MAXANISOTROPY, settings.anisotropy_level);
    } else {
        Logger::Log(T("Anisotropy: disabled"));
    }

    if (FAILED(m_pDev->CreateTexture(present_parameters.BackBufferWidth, present_parameters.BackBufferHeight, 1, D3DUSAGE_RENDERTARGET,
                                     present_parameters.BackBufferFormat, D3D9::D3DPOOL_DEFAULT, &m_pBackBufferCopy, NULL))) {
        Logger::Error(TEXT("Failed to create backbuffer copy texture"));
    }

    if (FAILED(m_pBackBufferCopy->GetSurfaceLevel(0, &m_pBackBufferCopySurf)))
        Logger::Error(TEXT("Failed to get backbuffer copy surface"));

    if (settings.IsMsaaEnabled()) {
        if (SUCCEEDED(m_pDev->CreateRenderTarget(present_parameters.BackBufferWidth, present_parameters.BackBufferHeight,
                                                 present_parameters.BackBufferFormat, static_cast<D3D9::D3DMULTISAMPLE_TYPE>(settings.msaa_level),
                                                 0, FALSE, &m_pMSAASurf, nullptr))) {
            m_pDev->SetRenderState(D3D9::D3DRS_MULTISAMPLEANTIALIAS, TRUE);
            m_pDev->SetRenderState(D3D9::D3DRS_ANTIALIASEDLINEENABLE, TRUE);
            m_pDev->SetRenderTarget(0, m_pMSAASurf);
        } else {
            Logger::Error(TEXT("Failed to create the MSAA surface"));
        }
    }

    if (SUCCEEDED(m_pDev->CreateDepthStencilSurface(present_parameters.BackBufferWidth, present_parameters.BackBufferHeight, D3D9::D3DFMT_D24X8,
                                                    static_cast<D3D9::D3DMULTISAMPLE_TYPE>(settings.msaa_level), 0, TRUE, &m_pDepthStencilSurf,
                                                    nullptr))) {
        m_pDev->SetDepthStencilSurface(m_pDepthStencilSurf);
    } else {
        Logger::Error(TEXT("Failed to create the depth/stencil surface"));
    }

    LoadResources(/*bResettingDevice=*/ true);
}

void D2GI::OnViewportSet(D3D7::LPD3DVIEWPORT7 pVP) {
    D3D9::D3DVIEWPORT9 sD3D9Viewport;
    FRECT frtVP, frtScaledVP;

    frtVP = FRECT((FLOAT)pVP->dwX, (FLOAT)pVP->dwY,
        (FLOAT)(pVP->dwX + pVP->dwWidth), (FLOAT)(pVP->dwY + pVP->dwHeight));
    ScaleFRect(&frtVP, &frtScaledVP);

    auto& settings = configuration_.GetVideoSettings();

    // ugly piece of shit
    if (pVP->dwX != 0 && pVP->dwY != 0 
        && pVP->dwWidth != m_dwOriginalWidth && pVP->dwHeight != m_dwOriginalHeight)
    {
        frtScaledVP.fLeft = std::max(0.0f, std::floor(frtScaledVP.fLeft - 0.5f));
        frtScaledVP.fTop = std::max(0.0f, std::floor(frtScaledVP.fTop - 0.5f));
        frtScaledVP.fRight = std::min((FLOAT)settings.width, std::ceil(frtScaledVP.fRight + 0.5f));
        frtScaledVP.fBottom = std::min((FLOAT)settings.height, std::ceil(frtScaledVP.fBottom + 0.5f));
    }

    sD3D9Viewport.X = (DWORD)frtScaledVP.fLeft;
    sD3D9Viewport.Y = (DWORD)frtScaledVP.fTop;
    sD3D9Viewport.Width = (DWORD)(frtScaledVP.GetWidth());
    sD3D9Viewport.Height = (DWORD)(frtScaledVP.GetHeight());
    sD3D9Viewport.MinZ = pVP->dvMinZ;
    sD3D9Viewport.MaxZ = pVP->dvMaxZ;
    m_pDev->SetViewport(&sD3D9Viewport);
}

VOID D2GI::OnBackBufferLock(BOOL bRead)
{
    if(bRead)
    {
        auto SceneScope = BeginSceneScope();

        D2GIBackBufferSurface* pBackBuf = m_pDirectDrawProxy->GetPrimaryFlippableSurface()->GetBackBufferSurface();

        Microsoft::WRL::ComPtr<D3D9::IDirect3DSurface9> pRT;
        m_pDev->GetRenderTarget(0, pRT.GetAddressOf());
        m_pDev->StretchRect(pRT.Get(), NULL, m_pBackBufferCopySurf, NULL, D3D9::D3DTEXF_LINEAR);
        m_Blitter.Blit(pBackBuf->GetD3D9ReadingSurface(), NULL, m_pBackBufferCopy, NULL, FALSE);
    }else
        m_eRenderState = RS_BACKBUFFER_STREAMING;
}

void D2GI::OnFlip()
{
    if (m_eRenderState == RS_BACKBUFFER_STREAMING) {
        D3D9::IDirect3DTexture9* backbuffer_texture = m_pDirectDrawProxy->GetPrimaryFlippableSurface()
            ->GetBackBufferSurface()
            ->GetD3D9WritingTexture();

        BlitToBackbufferAndPresent(nullptr, backbuffer_texture, nullptr);
    } else if (m_eRenderState == RS_BACKBUFFER_BLITTING || m_eRenderState == RS_3D_RENDERING) {
        if (m_pMSAASurf)
        {
            Microsoft::WRL::ComPtr<D3D9::IDirect3DSurface9> pRT;
            m_pDev->GetBackBuffer(0, 0, D3D9::D3DBACKBUFFER_TYPE_MONO, pRT.GetAddressOf());
            m_pDev->StretchRect(m_pMSAASurf, NULL, pRT.Get(), NULL, D3D9::D3DTEXF_NONE);
        }
        Present();
    }
}

void D2GI::OnSystemMemorySurfaceBlitOnPrimarySingle(D2GISystemMemorySurface* source, RECT* source_rect,
                                                    D2GIPrimarySingleSurface* destination, RECT* destination_rect)
{
    m_eRenderState = RS_PRIMARY_SURFACE_BLITTING;

    if (destination->GetBPP() != 8)
        return;

    source->UpdateWithPalette(destination->GetPalette());

    FRECT float_source_rect = source_rect == nullptr
        ? FRECT(0, 0, (float)source->GetWidth(), (float)source->GetHeight())
        : FRECT(*source_rect);

    FRECT float_destination_rect;
    if (destination_rect == nullptr) {
        ScaleFRect(nullptr, &float_destination_rect);
    } else {
        float_destination_rect = FRECT(*destination_rect);
        ScaleFRect(&float_destination_rect, &float_destination_rect);
    }

    BlitToBackbufferAndPresent(&float_destination_rect, source->RequestGPUTexture(), &float_source_rect);
}

VOID D2GI::OnClear(DWORD dwCount, D3D7::LPD3DRECT pRects, DWORD dwFlags, D3D7::D3DCOLOR col, D3D7::D3DVALUE z, DWORD dwStencil)
{
    D3D9::D3DRECT* pScaledRects = static_cast<D3D9::D3DRECT*>(_malloca(dwCount * sizeof(*pScaledRects)));

    for (DWORD i = 0; i < dwCount; i++)
    {
        ScaleD3D9Rect(&pRects[i], &pScaledRects[i]);
    }

    m_pDev->Clear(dwCount, pScaledRects, dwFlags, col, z, dwStencil);

    _freea(pScaledRects);
}


VOID D2GI::OnLightEnable(DWORD i, BOOL bEnable)
{
    m_pDev->LightEnable(i, bEnable);
}


VOID D2GI::OnSysMemSurfaceBltOnBackBuffer(D2GISystemMemorySurface* pSrc, RECT* pSrcRT, D2GIBackBufferSurface* pDst, RECT* pDstRT)
{
    D3D9::D3DSURFACE_DESC sSrcDesc, sDstDesc;
    FRECT frtSrc, frtDst;
    FRECT frtScaledDst;

    m_eRenderState = RS_BACKBUFFER_BLITTING;
    auto SceneScope = BeginSceneScope();

    Microsoft::WRL::ComPtr<D3D9::IDirect3DSurface9> pRT;
    m_pDev->GetRenderTarget(0, pRT.GetAddressOf());
    D3D9::IDirect3DTexture9* pSrcTexture = pSrc->RequestGPUTexture();

    pSrcTexture->GetLevelDesc(0, &sSrcDesc);
    pRT->GetDesc(&sDstDesc);
    if (pSrcRT != nullptr)
        frtSrc = FRECT(*pSrcRT);
    else
        frtSrc = FRECT(0, 0, (FLOAT)sSrcDesc.Width, (FLOAT)sSrcDesc.Height);

    if (pDstRT != nullptr)
    {
        frtDst = FRECT(*pDstRT);

        // If we have any cached floating point X/Y values, add them before scaling.
        // This is useful for smooth scrolling minimap icons.
        float integralX, integralY;
        const float fracX = std::modf(m_LastBltX, &integralX);
        const float fracY = std::modf(m_LastBltY, &integralY);

        frtDst.fLeft += fracX;
        frtDst.fRight += fracX;
        frtDst.fTop += fracY;
        frtDst.fBottom += fracY;
    }
    else
        frtDst = FRECT(0, 0, (FLOAT)sDstDesc.Width, (FLOAT)sDstDesc.Height);

    ScaleFRect(&frtDst, &frtScaledDst);
    m_Blitter.Blit(pRT.Get(), &frtScaledDst,
        pSrcTexture, &frtSrc, pSrc->HasColorKeyConversion());
}


VOID D2GI::OnSysMemSurfaceBltOnTexture(D2GISystemMemorySurface* pSrc, RECT* pSrcRT, D2GITexture* pDst, RECT* pDstRT)
{
    // MULTITHREADED_ACCESS
    const POINT destPoint = pDstRT != nullptr ? POINT{ pDstRT->left, pDstRT->top } : POINT{ 0, 0 };
    if (FAILED(m_pDev->UpdateSurface(pSrc->GetSystemMemSurface(), pSrcRT, pDst->GetD3D9Surface(), &destPoint)))
        Logger::Error(TEXT("Failed to blit the surface"));
}


void D2GI::OnSceneBegin()
{
    // Some old game versions can call BeginScene/EndScene pairs with nothing between
    // or just with back buffer write inside. So we should track RS_3D_RENDERING state
    // on DrawPrimitive calls (instead of scene begin/end calls), otherwise we can
    // lose RS_BACKBUFFER_STREAMING state and get FMVs broken.
    TryBeginScene();
}


VOID D2GI::TryBeginScene()
{
    if (m_SceneBeginCount++ == 0)
    {
        m_pDev->BeginScene();
    }
}


void D2GI::OnSceneEnd()
{
    TryEndScene();
}


VOID D2GI::TryEndScene()
{
    if (m_SceneBeginCount > 0 && --m_SceneBeginCount == 0)
    {
        m_pDev->EndScene();
    }
}


VOID D2GI::OnRenderStateSet(D3D7::D3DRENDERSTATETYPE eState, DWORD dwValue)
{
    switch (eState)
    {
        case D3D7::D3DRENDERSTATE_CULLMODE:
            m_pDev->SetRenderState(D3D9::D3DRS_CULLMODE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_TEXTUREPERSPECTIVE:
            break;
        case D3D7::D3DRENDERSTATE_COLORKEYENABLE:
            m_bColorKeyEnabled = dwValue;
            break;
        case D3D7::D3DRENDERSTATE_ZENABLE:
            m_pDev->SetRenderState(D3D9::D3DRS_ZENABLE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_SHADEMODE:
            m_pDev->SetRenderState(D3D9::D3DRS_SHADEMODE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_DITHERENABLE:
            m_pDev->SetRenderState(D3D9::D3DRS_DITHERENABLE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_SRCBLEND:
            m_pDev->SetRenderState(D3D9::D3DRS_SRCBLEND, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_DESTBLEND:
            m_pDev->SetRenderState(D3D9::D3DRS_DESTBLEND, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_ALPHABLENDENABLE:
            m_pDev->SetRenderState(D3D9::D3DRS_ALPHABLENDENABLE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_SPECULARENABLE:
            m_pDev->SetRenderState(D3D9::D3DRS_SPECULARENABLE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_COLORVERTEX:
            m_pDev->SetRenderState(D3D9::D3DRS_COLORVERTEX, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_AMBIENTMATERIALSOURCE:
            m_pDev->SetRenderState(D3D9::D3DRS_AMBIENTMATERIALSOURCE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_SPECULARMATERIALSOURCE:
            m_pDev->SetRenderState(D3D9::D3DRS_SPECULARMATERIALSOURCE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_EMISSIVEMATERIALSOURCE:
            m_pDev->SetRenderState(D3D9::D3DRS_EMISSIVEMATERIALSOURCE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_DIFFUSEMATERIALSOURCE:
            m_pDev->SetRenderState(D3D9::D3DRS_DIFFUSEMATERIALSOURCE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_ALPHATESTENABLE:
            m_pDev->SetRenderState(D3D9::D3DRS_ALPHATESTENABLE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_FOGENABLE:
            m_pDev->SetRenderState(D3D9::D3DRS_FOGENABLE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_FOGCOLOR:
            m_pDev->SetRenderState(D3D9::D3DRS_FOGCOLOR, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_FOGVERTEXMODE:
            m_pDev->SetRenderState(D3D9::D3DRS_FOGVERTEXMODE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_FOGSTART:
            m_pDev->SetRenderState(D3D9::D3DRS_FOGSTART, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_FOGEND:
            m_pDev->SetRenderState(D3D9::D3DRS_FOGEND, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_AMBIENT:
            m_pDev->SetRenderState(D3D9::D3DRS_AMBIENT, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_ZWRITEENABLE:
            m_pDev->SetRenderState(D3D9::D3DRS_ZWRITEENABLE, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_ZFUNC:
            m_pDev->SetRenderState(D3D9::D3DRS_ZFUNC, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_CLIPPING:
            m_pDev->SetRenderState(D3D9::D3DRS_CLIPPING, dwValue);
            break;
        case D3D7::D3DRENDERSTATE_TEXTUREFACTOR:
            m_pDev->SetRenderState(D3D9::D3DRS_TEXTUREFACTOR, dwValue);
            break;
    }
}

void D2GI::OnTextureStageSet(DWORD i, D3D7::D3DTEXTURESTAGESTATETYPE eState, DWORD dwValue) {
    switch (eState)
    {
        case D3D7::D3DTSS_COLOROP:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_COLOROP, dwValue);
            break;
        case D3D7::D3DTSS_COLORARG1:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_COLORARG1, dwValue);
            break;
        case D3D7::D3DTSS_COLORARG2:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_COLORARG2, dwValue);
            break;
        case D3D7::D3DTSS_ALPHAOP:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_ALPHAOP, dwValue);
            break;
        case D3D7::D3DTSS_ALPHAARG1:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_ALPHAARG1, dwValue);
            break;
        case D3D7::D3DTSS_ALPHAARG2:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_ALPHAARG2, dwValue);
            break;
        case D3D7::D3DTSS_BUMPENVMAT00:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_BUMPENVMAT00, dwValue);
            break;
        case D3D7::D3DTSS_BUMPENVMAT01:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_BUMPENVMAT01, dwValue);
            break;
        case D3D7::D3DTSS_BUMPENVMAT10:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_BUMPENVMAT10, dwValue);
            break;
        case D3D7::D3DTSS_BUMPENVMAT11:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_BUMPENVMAT11, dwValue);
            break;
        case D3D7::D3DTSS_TEXCOORDINDEX:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_TEXCOORDINDEX, dwValue);
            break;
        case D3D7::D3DTSS_BUMPENVLSCALE:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_BUMPENVLSCALE, dwValue);
            break;
        case D3D7::D3DTSS_BUMPENVLOFFSET:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_BUMPENVLOFFSET, dwValue);
            break;
        case D3D7::D3DTSS_TEXTURETRANSFORMFLAGS:
            m_pDev->SetTextureStageState(i, D3D9::D3DTSS_TEXTURETRANSFORMFLAGS, dwValue);
            break;

        case D3D7::D3DTSS_ADDRESS:
            if (m_UVOverride.has_value())
            {
                m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSU, m_UVOverride->first);
                m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSV, m_UVOverride->second);
                break;
            }

            // UV debug - press Shift+T to paint all out-of-bounds UV coordinates purple,
            // then look for 1px seams in the vegetation.
#ifdef _DEBUG
            if (dwValue == D3D9::D3DTADDRESS_WRAP)
            {
                using namespace D3D9;
                static bool bDebugEnabled = false;
                static bool bHotkeyPressed = false;
                if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0 && (GetAsyncKeyState(0x54) & 0x8000) != 0)
                {
                    if (!bHotkeyPressed)
                    {
                        bDebugEnabled = !bDebugEnabled;
                        bHotkeyPressed = true;
                    }
                }
                else
                {
                    bHotkeyPressed = false;
                }

                if (bDebugEnabled)
                {
                    using namespace D3D9;
                    m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSU, D3D9::D3DTADDRESS_BORDER);
                    m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSV, D3D9::D3DTADDRESS_BORDER);
                    m_pDev->SetSamplerState(i, D3D9::D3DSAMP_BORDERCOLOR, D3DCOLOR_RGBA(255, 0, 255, 255));
                    break;
                }
            }
#endif

            m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSU, dwValue);
            m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSV, dwValue);
            break;
        case D3D7::D3DTSS_ADDRESSU:
            m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSU, dwValue);
            break;
        case D3D7::D3DTSS_ADDRESSV:
            m_pDev->SetSamplerState(i, D3D9::D3DSAMP_ADDRESSV, dwValue);
            break;
        case D3D7::D3DTSS_BORDERCOLOR:
            m_pDev->SetSamplerState(i, D3D9::D3DSAMP_BORDERCOLOR, dwValue);
            break;
        case D3D7::D3DTSS_MAGFILTER:
            {
                const auto linear_filter = configuration_.GetVideoSettings().IsAnisotropyEnabled() && capability_synchronizer_.IsMagnifyingAnisotropySupported()
                    ? D3D9::D3DTEXF_ANISOTROPIC
                    : D3D9::D3DTEXF_LINEAR;

                const D3D9::D3DTEXTUREFILTERTYPE aeMagTexFMap[] =
                {
                    D3D9::D3DTEXF_NONE,
                    D3D9::D3DTEXF_POINT,
                    linear_filter,
                    D3D9::D3DTEXF_PYRAMIDALQUAD,
                    D3D9::D3DTEXF_GAUSSIANQUAD,
                    D3D9::D3DTEXF_ANISOTROPIC,
                };

                m_pDev->SetSamplerState(i, D3D9::D3DSAMP_MAGFILTER, aeMagTexFMap[dwValue]);
            }
            break;
        case D3D7::D3DTSS_MINFILTER:
            {
                const auto linear_filter = configuration_.GetVideoSettings().IsAnisotropyEnabled() && capability_synchronizer_.IsMinifyingAnisotropySupported()
                    ? D3D9::D3DTEXF_ANISOTROPIC
                    : D3D9::D3DTEXF_LINEAR;

                const D3D9::D3DTEXTUREFILTERTYPE aeMinTexFMap[] =
                {
                    D3D9::D3DTEXF_NONE,
                    D3D9::D3DTEXF_POINT,
                    linear_filter,
                    D3D9::D3DTEXF_ANISOTROPIC,
                };

                m_pDev->SetSamplerState(i, D3D9::D3DSAMP_MINFILTER, aeMinTexFMap[dwValue]);
            }
            break;
        case D3D7::D3DTSS_MIPFILTER:
            {
                static const D3D9::D3DTEXTUREFILTERTYPE aeMipTexFMap[] =
                {
                    D3D9::D3DTEXF_NONE,
                    D3D9::D3DTEXF_NONE,
                    D3D9::D3DTEXF_POINT,
                    D3D9::D3DTEXF_LINEAR,
                };
                m_pDev->SetSamplerState(i, D3D9::D3DSAMP_MIPFILTER, aeMipTexFMap[dwValue]);
            }
            break;
        case D3D7::D3DTSS_MIPMAPLODBIAS:
            m_pDev->SetSamplerState(i, D3D9::D3DSAMP_MIPMAPLODBIAS, dwValue);
            break;
        case D3D7::D3DTSS_MAXMIPLEVEL:
            m_pDev->SetSamplerState(i, D3D9::D3DSAMP_MAXMIPLEVEL, dwValue);
            break;
        case D3D7::D3DTSS_MAXANISOTROPY:
            // If we force anisotropy, don't let the game change it
            if (!configuration_.GetVideoSettings().IsAnisotropyEnabled())
                m_pDev->SetSamplerState(i, D3D9::D3DSAMP_MAXANISOTROPY, dwValue);
            break;
    }
}

#include <cassert>

VOID D2GI::OnTextureSet(DWORD i, D2GITexture* pTex)
{
    m_lpCurrentTextures[i] = pTex;

    if (pTex != nullptr)
    {
        assert(pTex->GetType() != ST_SYSMEM);
    }

    m_pDev->SetTexture(i, pTex == NULL ? NULL : pTex->GetD3D9Texture());
}


BOOL D2GI::OnDeviceValidate(DWORD* pdw)
{
    return SUCCEEDED(m_pDev->ValidateDevice(pdw));
}


VOID D2GI::OnTransformSet(D3D7::D3DTRANSFORMSTATETYPE eType, D3D7::D3DMATRIX* pMatrix)
{
    switch (eType)
    {
        case D3D7::D3DTRANSFORMSTATE_WORLD:
            m_pDev->SetTransform(D3D9::D3DTS_WORLD, (D3D9::D3DMATRIX*)pMatrix);
            break;
        case D3D7::D3DTRANSFORMSTATE_WORLD1:
            m_pDev->SetTransform(D3D9::D3DTS_WORLD1, (D3D9::D3DMATRIX*)pMatrix);
            break;
        case D3D7::D3DTRANSFORMSTATE_WORLD2:
            m_pDev->SetTransform(D3D9::D3DTS_WORLD2, (D3D9::D3DMATRIX*)pMatrix);
            break;
        case D3D7::D3DTRANSFORMSTATE_WORLD3:
            m_pDev->SetTransform(D3D9::D3DTS_WORLD3, (D3D9::D3DMATRIX*)pMatrix);
            break;
        default:
            m_pDev->SetTransform((D3D9::D3DTRANSFORMSTATETYPE)eType, (D3D9::D3DMATRIX*)pMatrix);
            break;
    }
}


VOID D2GI::OnLightSet(DWORD i, D3D7::LPD3DLIGHT7 pLight)
{
    m_pDev->SetLight(i, (D3D9::D3DLIGHT9*)pLight);
}


VOID D2GI::OnMaterialSet(D3D7::LPD3DMATERIAL7 pMaterial)
{
    m_pDev->SetMaterial((D3D9::D3DMATERIAL9*)pMaterial);
}


VOID D2GI::OnClipStatusSet(D3D7::LPD3DCLIPSTATUS pStatus)
{
}


VOID D2GI::Present()
{
    // In D3D7 it was allowed to call Present inside a BeginScene/EndScene pair, but in D3D9 it's not.
    bool bRestartScene = false;
    if (m_SceneBeginCount > 0)
    {
        m_pDev->EndScene();
        bRestartScene = true;
    }

    const HRESULT present_result = m_pDev->Present(NULL, NULL, NULL, NULL);
    if (present_result == D3DERR_DEVICELOST) {
        Logger::Log(T("D3D9 device is lost, resetting it..."));
        ResetD3D9Device();
    }

    if (bRestartScene)
    {
        m_pDev->BeginScene();
    }

    frame_limiter_.Limit();
}


VOID D2GI::OnIndexedPrimitiveStridedDraw(
    D3D7::D3DPRIMITIVETYPE pt, DWORD dwFVF, D3D7::LPD3DDRAWPRIMITIVESTRIDEDDATA pData,
    DWORD dwCount, LPWORD pIdx, DWORD dwIdxCount, DWORD dwFlags)
{
    DrawPrimitive(pt, dwFVF, TRUE, pData, dwCount, pIdx, dwIdxCount, dwFlags);
}


VOID D2GI::OnPrimitiveStridedDraw(
    D3D7::D3DPRIMITIVETYPE pt, DWORD dwFVF, D3D7::LPD3DDRAWPRIMITIVESTRIDEDDATA pData,
    DWORD dwCount, DWORD dwFlags)
{
    DrawPrimitive(pt, dwFVF, TRUE, pData, dwCount, NULL, 0, dwFlags);
}

void D2GI::OnPrimitiveDraw(D3D7::D3DPRIMITIVETYPE pt, DWORD dwFVF, LPVOID pVerts, DWORD dwVertCount, DWORD dwFlags) {
    void* vertexMemory = nullptr;

    const bool bNeedsRHWFixup = (dwFVF & D3DFVF_XYZRHW) != 0;
    const bool bNeedsPointSizeFixup = pt == D3D7::D3DPT_POINTLIST && (dwFVF & D3DFVF_RESERVED1) != 0;
    if (bNeedsRHWFixup || bNeedsPointSizeFixup)
    {
        const size_t uStride = CalcFVFStride(dwFVF);
        const size_t uSize = uStride * dwVertCount;

        vertexMemory = _malloca(uSize);
        memcpy(vertexMemory, pVerts, uSize);

        if (bNeedsRHWFixup)
        {
            float* pV = static_cast<float*>(vertexMemory);
            for (size_t i = 0; i < dwVertCount; i++)
            {
                pV[0] *= m_fWidthScale;
                pV[1] *= m_fHeightScale;

                pV = reinterpret_cast<float*>(reinterpret_cast<char*>(pV) + uStride);
            }
        }
        if (bNeedsPointSizeFixup)
        {
            const float scaledPointSize = configuration_.GetVideoSettings().height / 480.0f; // Keep constant size relative to the lowest base resolution

            float* pPointSize = reinterpret_cast<float*>(static_cast<char*>(vertexMemory) + CalcOffsetToPSize(dwFVF));
            for (size_t i = 0; i < dwVertCount; i++)
            {
                *pPointSize = scaledPointSize;

                pPointSize = reinterpret_cast<float*>(reinterpret_cast<char*>(pPointSize) + uStride);
            }
        }
        pVerts = vertexMemory;
    }

    DrawPrimitive(pt, dwFVF, FALSE, pVerts, dwVertCount, NULL, 0, dwFlags);
    _freea(vertexMemory);
}

VOID D2GI::OnIndexedPrimitiveDraw(D3D7::D3DPRIMITIVETYPE pt, DWORD dwFVF, LPVOID pVerts, DWORD dwVertCount, LPWORD pIdx, DWORD dwIdxCount, DWORD dwFlags)
{
    DrawPrimitive(pt, dwFVF, FALSE, pVerts, dwVertCount, pIdx, dwIdxCount, dwFlags);
}


BOOL D2GI::OnRenderStateGet(D3D7::D3DRENDERSTATETYPE eState, DWORD* pValue)
{
    switch (eState)
    {
        case D3D7::D3DRENDERSTATE_CULLMODE:
            m_pDev->GetRenderState(D3D9::D3DRS_CULLMODE, pValue);
            return TRUE;
    }

    return FALSE;
}


VOID D2GI::DrawPrimitive(D3D7::D3DPRIMITIVETYPE pt, DWORD dwFVF, BOOL bStrided, VOID* pVertexData,
    DWORD dwVertexCount, WORD* pIndexData, DWORD dwIndexCount, DWORD dwFlags)
{
    m_eRenderState = RS_3D_RENDERING;

    DWORD        dwAlphaTestEnable, dwAlphaTestFunc, dwAlphaTestRef;
    D2GITexture* pTexture = m_lpCurrentTextures[0];

    BOOL bEmulateColorKey = (m_bColorKeyEnabled && pTexture != NULL && pTexture->HasColorKeyConversion());
    BOOL fixAlpha = configuration_.GetVideoSettings().is_alpha_fix_enabled && (pTexture != NULL && pTexture->GetD2GIPixelFormat() == D2GIPF_16_4444);


    if (bEmulateColorKey || fixAlpha)
    {
        m_pDev->GetRenderState(D3D9::D3DRS_ALPHATESTENABLE, &dwAlphaTestEnable);
        m_pDev->GetRenderState(D3D9::D3DRS_ALPHAFUNC, &dwAlphaTestFunc);
        m_pDev->GetRenderState(D3D9::D3DRS_ALPHAREF, &dwAlphaTestRef);
        m_pDev->SetRenderState(D3D9::D3DRS_ALPHATESTENABLE, TRUE);
        m_pDev->SetRenderState(D3D9::D3DRS_ALPHAFUNC, D3D9::D3DCMP_GREATEREQUAL);
        m_pDev->SetRenderState(D3D9::D3DRS_ALPHAREF, fixAlpha ? 0x1 : 0x80);
    }

    if (bStrided)
    {
        if (pIndexData != NULL)
        {
            m_StridedRenderer.DrawIndexedPrimitiveStrided(pt, dwFVF,
                (D3D7::D3DDRAWPRIMITIVESTRIDEDDATA*)pVertexData, dwVertexCount,
                pIndexData, dwIndexCount, dwFlags);
        }
        else
        {
            m_StridedRenderer.DrawPrimitiveStrided(pt, dwFVF,
                (D3D7::D3DDRAWPRIMITIVESTRIDEDDATA*)pVertexData, dwVertexCount, dwFlags);
        }
    }
    else
    {
        UINT uVertexStride, uPrimCount;

        uVertexStride = CalcFVFStride(dwFVF);
        uPrimCount = CalcPrimitiveCount(pt, (pIndexData != NULL) ? dwIndexCount : dwVertexCount);

        m_pDev->SetFVF(dwFVF);
        if (pIndexData != NULL)
        {
            m_pDev->DrawIndexedPrimitiveUP((D3D9::D3DPRIMITIVETYPE)pt, 0, dwVertexCount,
                uPrimCount, pIndexData, D3D9::D3DFMT_INDEX16, pVertexData, uVertexStride);
        }
        else
        {
            auto SceneScope = BeginSceneScope();
            m_pDev->DrawPrimitiveUP((D3D9::D3DPRIMITIVETYPE)pt, uPrimCount, pVertexData, uVertexStride);
        }
    }

    if (bEmulateColorKey || fixAlpha)
    {
        m_pDev->SetRenderState(D3D9::D3DRS_ALPHATESTENABLE, dwAlphaTestEnable);
        m_pDev->SetRenderState(D3D9::D3DRS_ALPHAFUNC, dwAlphaTestFunc);
        m_pDev->SetRenderState(D3D9::D3DRS_ALPHAREF, dwAlphaTestRef);
    }
}

void D2GI::ScaleFRect(FRECT* pSrc, FRECT* pOut) {
    auto& settings = configuration_.GetVideoSettings();

    if (pSrc == NULL) {
        pOut->fLeft = pOut->fTop = 0;
        pOut->fRight = (FLOAT)settings.width;
        pOut->fBottom = (FLOAT)settings.height;
        return;
    }

    pOut->fLeft = (pSrc->fLeft * m_fWidthScale);
    pOut->fTop = (pSrc->fTop * m_fHeightScale);
    pOut->fRight = (pSrc->fRight * m_fWidthScale);
    pOut->fBottom = (pSrc->fBottom * m_fHeightScale);
}

void D2GI::ScaleRect(RECT* pSrc, RECT* pOut) {
    auto& settings = configuration_.GetVideoSettings();

    if (pSrc == NULL) {
        pOut->left = pOut->top = 0;
        pOut->right = settings.width;
        pOut->bottom = settings.height;
        return;
    }

    pOut->left = pSrc->left * settings.width / m_dwOriginalWidth;
    pOut->top = pSrc->top * settings.height / m_dwOriginalHeight;
    pOut->right = pSrc->right * settings.width / m_dwOriginalWidth;
    pOut->bottom = pSrc->bottom * settings.height / m_dwOriginalHeight;
}

VOID D2GI::AttachWndProc()
{
    if (m_pfnOriginalWndProc != NULL)
        return;

    m_pfnOriginalWndProc = (WNDPROC)GetWindowLong(m_hWnd, GWL_WNDPROC);
    SetWindowLong(m_hWnd, GWL_WNDPROC, (LONG)WndProc_Static);
    SetWindowLong(m_hWnd, GWL_USERDATA, (LONG)this);
}


VOID D2GI::DetachWndProc()
{
    if (m_pfnOriginalWndProc == NULL)
        return;

    SetWindowLong(m_hWnd, GWL_WNDPROC, (LONG)m_pfnOriginalWndProc);
    SetWindowLong(m_hWnd, GWL_USERDATA, 0);
    m_pfnOriginalWndProc = NULL;
}


LRESULT D2GI::WndProc_Static(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    return ((D2GI*)GetWindowLong(hWnd, GWL_USERDATA))->WndProc(hWnd, uMsg, wParam, lParam);
}

LRESULT D2GI::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg)
    {
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_MBUTTONDBLCLK:
        {
            auto& settings = configuration_.GetVideoSettings();

            INT x = GET_X_LPARAM(lParam);
            INT y = GET_Y_LPARAM(lParam);

            x = x * m_dwOriginalWidth / settings.width;
            y = y * m_dwOriginalHeight / settings.height;

            lParam = MAKELPARAM(x, y);
            break;
        }
        case WM_GETMINMAXINFO:
        case WM_NCACTIVATE:
        case WM_ACTIVATE:
        case WM_ACTIVATEAPP:
            return DefWindowProc(hWnd, uMsg, wParam, lParam);
    }

    return CallWindowProc(m_pfnOriginalWndProc, hWnd, uMsg, wParam, lParam);
}

void D2GI::ScaleD3D9Rect(const D3D7::D3DRECT* pSrc, D3D9::D3DRECT* pOut) {
    auto& settings = configuration_.GetVideoSettings();

    if (pSrc == nullptr) {
        pOut->x1 = pOut->y1 = 0;
        pOut->x2 = settings.width;
        pOut->y2 = settings.height;
        return;
    }

    pOut->x1 = pSrc->x1 * settings.width / m_dwOriginalWidth;
    pOut->y1 = pSrc->y1 * settings.height / m_dwOriginalHeight;
    pOut->x2 = pSrc->x2 * settings.width / m_dwOriginalWidth;
    pOut->y2 = pSrc->y2 * settings.height / m_dwOriginalHeight;
}

VOID D2GI::OnTransformsSetup(VOID* pThis, MAT3X4* pmView, MAT3X4* pmProj)
{
    pmProj->_11 /= m_fAspectRatioScale;
}

void D2GI::SetupWindow() {
    auto& settings = configuration_.GetVideoSettings();

    DWORD style;
    DWORD extended_style;
    if (settings.window_mode == WindowMode::Windowed) {
        style = WS_VISIBLE | WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        extended_style = WS_EX_OVERLAPPEDWINDOW;
    } else {
        style = WS_VISIBLE | WS_POPUP;
        extended_style = 0;
    }

    const int window_width = settings.width;
    const int window_height = settings.height;
    const int window_x = (static_cast<int>(capability_synchronizer_.GetSystemDisplayWidth()) - window_width) / 2;
    const int window_y = (static_cast<int>(capability_synchronizer_.GetSystemDisplayHeight()) - window_height) / 2;

    RECT window_rect = {window_x, window_y, window_x + window_width, window_y + window_height};
    AdjustWindowRectEx(&window_rect, style, FALSE, extended_style);

    SetWindowLong(m_hWnd, GWL_STYLE, style);
    SetWindowLong(m_hWnd, GWL_EXSTYLE, extended_style);
    SetWindowPos(m_hWnd, HWND_TOP, window_rect.left, window_rect.top, window_rect.right - window_rect.left, window_rect.bottom - window_rect.top, SWP_DRAWFRAME);
    
    // The window is already active, but the original WndProc didn't let the window style to change the first time - invalidate the nonclient area to force it to repaint.
    SendMessage(m_hWnd, WM_NCACTIVATE, TRUE, NULL);
}

std::vector<D3D9::D3DDISPLAYMODE> D2GI::GetDisplayModes() {
    std::vector<D3D9::D3DDISPLAYMODE> displayModes;
    INT                                  i, nNum;
    D3D9::IDirect3D9*                  pD3D9 = GetD3D9();

    nNum = pD3D9->GetAdapterModeCount(D3DADAPTER_DEFAULT, D3D9::D3DFMT_X8R8G8B8);

    for (i = 0; i < nNum; i++)
    {
        D3D9::D3DDISPLAYMODE sDMode;

        if (SUCCEEDED(pD3D9->EnumAdapterModes(D3DADAPTER_DEFAULT, D3D9::D3DFMT_X8R8G8B8, i, &sDMode)))
        {
            displayModes.push_back(sDMode);
        }
    }

    return displayModes;
}

VOID D2GI::OnDisplayModeEnum(LPVOID pArg, D3D7::LPDDENUMMODESCALLBACK2 pCallback)
{
    typedef std::vector<D3D7::DDSURFACEDESC2> DModeContainer;

    INT                  i, nNum;
    DModeContainer       descs(g_asStdDisplayModes, g_asStdDisplayModes + g_uStdDisplayModesCount);
    D3D9::IDirect3D9*    pD3D9 = GetD3D9();

    nNum = pD3D9->GetAdapterModeCount(D3DADAPTER_DEFAULT, D3D9::D3DFMT_X8R8G8B8);
    
    for (i = 0; i < nNum; i++)
    {
        D3D9::D3DDISPLAYMODE sDMode;
        D3D7::DDSURFACEDESC2 sDMDesc;

        if (SUCCEEDED(pD3D9->EnumAdapterModes(D3DADAPTER_DEFAULT, D3D9::D3DFMT_X8R8G8B8, i, &sDMode)))
        {
            if (IsStdDisplayMode(sDMode.Width, sDMode.Height))
                continue;

            ZeroMemory(&sDMDesc, sizeof(sDMDesc));
            sDMDesc.dwSize = sizeof(sDMDesc);
            sDMDesc.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_REFRESHRATE | DDSD_PITCH | DDSD_PIXELFORMAT;
            sDMDesc.dwWidth = sDMode.Width;
            sDMDesc.dwHeight = sDMode.Height;
            sDMDesc.lPitch = sDMode.Width;
            sDMDesc.ddpfPixelFormat = g_pf8_Pal;

            descs.push_back(sDMDesc);

            sDMDesc.lPitch = sDMode.Width * sizeof(UINT16);
            sDMDesc.ddpfPixelFormat = g_pf16_565;

            descs.push_back(sDMDesc);
        }
    }

    for (D3D7::DDSURFACEDESC2& desc : descs)
    {
        if (pCallback(&desc, pArg) == DDENUMRET_CANCEL)
            break;
    }
}

void D2GI::BlitToBackbufferAndPresent(FRECT* backbuffer_rect, D3D9::IDirect3DTexture9* texture, FRECT* texture_rect)
{
    // It's better not to use ComPtr here: we must release backbuffer before Present()
    // call as Reset() call may happen inside.
    D3D9::IDirect3DSurface9* backbuffer;
    m_pDev->GetBackBuffer(0, 0, D3D9::D3DBACKBUFFER_TYPE_MONO, &backbuffer);

    // Instead of using StretchRect() we should implement it via blitter.
    // StretchRect() may not support magnifying operation on some GPUs,
    // and it seems that it can be bugged in some device drivers.
    // Shader-based blitter is more stable solution.
    TryBeginScene();
    m_Blitter.Blit(backbuffer, backbuffer_rect, texture, texture_rect, false);
    TryEndScene();

    backbuffer->Release();

    Present();
}
