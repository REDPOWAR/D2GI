#pragma once

#include <optional>
#include <utility>

#define NOMINMAX
#include <windows.h>

#include "d2gi_common.h"
#include "d2gi_ddraw.h"

#include "d2gi_blitter.h"
#include "d2gi_minimap.h"
#include "d2gi_strided_renderer.h"

#include "d2gi/configuration/configuration.h"
#include "d2gi/configuration/capability_synchronizer.h"
#include "d2gi/frame_limiter.h"

#include <wrl/client.h>


enum RENDERSTATE
{
    RS_UNKNOWN,
    RS_BACKBUFFER_STREAMING,
    RS_PRIMARY_SURFACE_BLITTING,
    RS_BACKBUFFER_BLITTING,
    RS_3D_RENDERING,
};


class D2GISystemMemorySurface;
class D2GIPrimarySingleSurface;
class D2GIBackBufferSurface;
class D2GITexture;

struct MAT3X4;
struct FRECT;


class D2GI {
  public:
    using IDirect3D9 = D3D9::IDirect3D9;
    using Configuration = d2gi::configuration::Configuration;
    using CapabilitySynchronizer = d2gi::configuration::CapabilitySynchronizer;
    using FrameLimiter = d2gi::FrameLimiter;

    // Scoped Begin/EndScene for internal use (+ minimap)
    class SceneScope
    {
      public:
        SceneScope(D2GI* pD2GI)
            : m_pD2GI(pD2GI)
        {
            pD2GI->TryBeginScene();
        }

        ~SceneScope()
        {
            m_pD2GI->TryEndScene();
        }

      private:
        D2GI* const m_pD2GI;
    };

    D2GI(IDirect3D9* direct3d);
    ~D2GI();

    void Initialize(bool is_first_time);

    Configuration& GetConfiguration() { return configuration_; };
    CapabilitySynchronizer& GetCapabilitySynchronizer() { return capability_synchronizer_; }
    D2GIDirectDraw* GetDirectDrawProxy() const { return m_pDirectDrawProxy; }
    IDirect3D9* GetD3D9() const { return direct3d_; }
    D3D9::IDirect3DDevice9* GetD3D9Device() const { return m_pDev; }
    DWORD GetOriginalWidth() const { return m_dwOriginalWidth; }
    DWORD GetOriginalHeight() const { return m_dwOriginalHeight; }
    DWORD GetOriginalBPP() const { return m_dwOriginalBPP; }

    SceneScope BeginSceneScope() { return SceneScope(this); }

    D3D9::IDirect3DSurface9* GetBackBufferCopySurface() const { return m_pBackBufferCopySurf; }
    Microsoft::WRL::ComPtr<D3D9::IDirect3DSurface9> GetScreenshotSource() const;

    void EnableUVOverride(D3D9::D3DTEXTUREADDRESS AddressU, D3D9::D3DTEXTUREADDRESS AddressV) { m_UVOverride.emplace(AddressU, AddressV); }
    void DisableUVOverride() { m_UVOverride.reset(); }

    void OnMapDrawSetViewport(const RECT& viewport) { m_MinimapRenderer.SetViewport(viewport); }
    void OnBeginMinimapDraw();
    void OnEndMinimapDraw();
    void OnAddMinimapLine(float x1, float y1, float x2, float y2, DWORD color) { m_MinimapRenderer.AddMinimapLine(x1, y1, x2, y2, color); }

    void OnDrawBridgeLightingPrimitive(D3D7::D3DPRIMITIVETYPE pt, DWORD dwFVF, LPVOID pVerts, DWORD dwVertCount, DWORD dwFlags);

    void OnDirectDrawReleased();
    void OnCooperativeLevelSet(HWND, DWORD);
    void OnDisplayModeSet(DWORD, DWORD, DWORD, DWORD dwFlags);
    void OnViewportSet(D3D7::LPD3DVIEWPORT7);
    void OnFlip();
    void OnBackBufferLock(BOOL bRead);
    void OnSystemMemorySurfaceBlitOnPrimarySingle(D2GISystemMemorySurface*, RECT*, D2GIPrimarySingleSurface*, RECT*);
    void OnClear(DWORD dwCount, D3D7::LPD3DRECT lpRects, DWORD dwFlags, D3D7::D3DCOLOR col, D3D7::D3DVALUE z, DWORD dwStencil);
    void OnLightEnable(DWORD, BOOL);
    void OnSysMemSurfaceBltOnBackBuffer(D2GISystemMemorySurface*, RECT*, D2GIBackBufferSurface*, RECT*);
    void OnSysMemSurfaceBltOnTexture(D2GISystemMemorySurface*, RECT*, D2GITexture*, RECT*);
    void OnSceneBegin();
    void OnSceneEnd();
    void OnRenderStateSet(D3D7::D3DRENDERSTATETYPE, DWORD);
    void OnTextureStageSet(DWORD, D3D7::D3DTEXTURESTAGESTATETYPE, DWORD);
    void OnTextureSet(DWORD, D2GITexture*);
    BOOL OnDeviceValidate(DWORD*);
    void OnTransformSet(D3D7::D3DTRANSFORMSTATETYPE, D3D7::LPD3DMATRIX);
    void OnLightSet(DWORD, D3D7::LPD3DLIGHT7);
    void OnMaterialSet(D3D7::LPD3DMATERIAL7);
    void OnClipStatusSet(D3D7::LPD3DCLIPSTATUS);
    void OnIndexedPrimitiveStridedDraw(D3D7::D3DPRIMITIVETYPE, DWORD, D3D7::LPD3DDRAWPRIMITIVESTRIDEDDATA, DWORD, LPWORD, DWORD, DWORD);
    void OnPrimitiveStridedDraw(D3D7::D3DPRIMITIVETYPE, DWORD, D3D7::LPD3DDRAWPRIMITIVESTRIDEDDATA, DWORD, DWORD);
    void OnPrimitiveDraw(D3D7::D3DPRIMITIVETYPE, DWORD, LPVOID, DWORD, DWORD);
    void OnIndexedPrimitiveDraw(D3D7::D3DPRIMITIVETYPE, DWORD, LPVOID, DWORD, LPWORD, DWORD, DWORD);
    BOOL OnRenderStateGet(D3D7::D3DRENDERSTATETYPE, DWORD*);
    void OnTransformsSetup(VOID* pThis, MAT3X4* pmView, MAT3X4* pmProj);
    std::vector<D3D9::D3DDISPLAYMODE> GetDisplayModes();
    void OnDisplayModeEnum(LPVOID pArg, D3D7::LPDDENUMMODESCALLBACK2 pCallback);

    // These are public and static so the assembly hooks can write here easily.
    static float m_LastBltX, m_LastBltY;

  private:
    void ResetD3D9Device();
    void ReleaseResources(bool bResettingDevice);
    void LoadResources(bool bResettingDevice);
    void TryBeginScene();
    void TryEndScene();
    void Present();
    void DrawPrimitive(D3D7::D3DPRIMITIVETYPE, DWORD dwFVF, BOOL bStrided, void* pVertexData,
                       DWORD dwVertexCount, WORD* pIndexData, DWORD dwIndexCount, DWORD dwFlags);
    void ScaleFRect(FRECT* pSrc, FRECT* pOut);
    void ScaleRect(RECT* pSrc, RECT* pOut);
    static LRESULT CALLBACK WndProc_Static(HWND, UINT, WPARAM, LPARAM);
    LRESULT WndProc(HWND, UINT, WPARAM, LPARAM);
    void AttachWndProc();
    void DetachWndProc();
    void ScaleD3D9Rect(const D3D7::D3DRECT* pSrc, D3D9::D3DRECT* pOut);
    void SetupWindow();
    void BlitToBackbufferAndPresent(FRECT* backbuffer_rect, D3D9::IDirect3DTexture9* texture, FRECT* texture_rect);

    IDirect3D9* direct3d_;

    Configuration configuration_;
    CapabilitySynchronizer capability_synchronizer_;

    FrameLimiter frame_limiter_;

    // Object ownership is inverted here - D2GIDirectDraw owns the outer D2GI,
    // so DO NOT touch m_pDirectDrawProxy from D2GI's destructor!
    D2GIDirectDraw* m_pDirectDrawProxy;

    D3D9::IDirect3DDevice9* m_pDev;
    D3D9::IDirect3DTexture9* m_pBackBufferCopy;
    D3D9::IDirect3DSurface9* m_pBackBufferCopySurf;
    D3D9::IDirect3DSurface9* m_pDepthStencilSurf = nullptr;

    D3D9::IDirect3DSurface9* m_pMSAASurf = nullptr;

    HWND m_hWnd;
    WNDPROC m_pfnOriginalWndProc;
    DWORD m_dwOriginalWidth, m_dwOriginalHeight, m_dwOriginalBPP;

    FLOAT m_fAspectRatioScale, m_fWidthScale, m_fHeightScale;

    RENDERSTATE m_eRenderState;
    int32_t m_SceneBeginCount = 0;
    BOOL m_bColorKeyEnabled;
    D2GITexture* m_lpCurrentTextures[8];

    D2GIBlitter m_Blitter;
    D2GIStridedPrimitiveRenderer m_StridedRenderer;

    std::optional<std::pair<D3D9::D3DTEXTUREADDRESS, D3D9::D3DTEXTUREADDRESS>> m_UVOverride;

    D2GIMinimapRenderer m_MinimapRenderer;
};
