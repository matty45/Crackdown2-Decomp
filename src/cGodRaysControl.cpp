#include "VFX/cGodRaysShaders.h"
#include "rws/classfactory.h"
#include "rw/rwmem.h"
#include "unknown/cGodRaysControl.h"
#include "VFX/cSkyDome.h"
#include "VFX/godrays.h"
#include "VFX/ScreenQuad.h"
#include "VFX/VFXTexture.h"
#include "Cmd/cConsoleCommand.h"
#include "Renderer/Display.h"
#include "Renderer/RenderTargets.h"
#include "cd2/memory.h"
#include <stdlib.h>

// The settings (CD2 0x83096418 to 0x83096430), which the control's attributes and the console commands store; the names are
// ours, after the commands. HandleAttributes reaches them all from one address, so they are the file's own.
static int s_nGodRaysEnabled = 1;
static float s_fGodRaysSize = 350.0f;
static float s_fGodRaysEdgeFade = 0.2f;             // the part of the screen at each edge where the rays fade
static float s_fGodRaysMagnificationFactor = 0.71f;
static float s_fGodRaysFalloffFactor = 1.2f;
static float s_fGodRaysCloudBlockFactor = 2.0f;
static int s_nGodRaysSurfaceDivisor = 4;
// CD2 0x83801114 and 0x83801118.
static int s_nGodRaysMode;
static int s_nGodRaysTry;

namespace unknown
{
    RWS::CAttributeHandler *cGodRaysControl::MakeNew(const RWS::CAttributePacket &, bool)
    {
        return new cGodRaysControl;
    }

    const char *cGodRaysControl::RetClassName() const
    {
        return "cGodRaysControl";
    }

    // CD2 0x83801130 (name ours): the god-rays manager singleton RetGodRaysManager creates.
    static cGodRaysManager *s_pGodRaysManager = 0;

    // Forced inline: CD2's deleting destructor (0x827982A0) contains this body. As in cNoiseVolumesControl, CD2 calls
    // the getter first and then tests the singleton itself, not the returned pointer.
    __forceinline cGodRaysControl::~cGodRaysControl()
    {
        RetGodRaysManager();
        if (s_pGodRaysManager)
        {
            delete s_pGodRaysManager;
            s_pGodRaysManager = 0;
        }
        UnLinkMsg(RWS::iMsgRunningTick);
    }

    // CD2's order of the seven commands: 0x838F6288, 0x838F62A8, 0x838F62E8, 0x838F6328, 0x838F6308, 0x838F62C8,
    // 0x838F6348.
    static Cmd::cConsoleCommand s_ModeCmd;
    static Cmd::cConsoleCommand s_TryCmd;
    static Cmd::cConsoleCommand s_CloudBlockFactorCmd;
    static Cmd::cConsoleCommand s_FalloffFactorCmd;
    static Cmd::cConsoleCommand s_MagnificationFactorCmd;
    static Cmd::cConsoleCommand s_SizeCmd;
    static Cmd::cConsoleCommand s_SurfaceDivisorCmd;

    // CD2 0x827978F8.
    cGodRaysManager *RetGodRaysManager()
    {
        if (!s_pGodRaysManager)
        {
            s_pGodRaysManager = new cGodRaysManager;
            s_pGodRaysManager->Initialize();
        }
        return s_pGodRaysManager;
    }

    // CD2 0x82797988.
    bool cGodRaysManager::Initialize()
    {
        m_pRestoreDepthShader = new VFX::cShader_GodRaysRestoreDepth;
        m_pRaysRectShader = new VFX::cShader_GodRaysRaysRect;
        VFX::LoadVFXTexture(g_Display.GetDevice(), "d:\\VFX\\GodRay.png", &m_pRaysRectShader->m_pTexture);
        m_pRadialBlurShader = new VFX::cShader_GodRaysRadialBlur;
        m_pAddRaysShader = new VFX::cShader_GodRaysAddRays;
        s_ModeCmd.Add(L"grmode", VFX::SetGodRaysMode, this, L"", L"vfx", false, 0);
        s_TryCmd.Add(L"grtry", VFX::SetGodRaysTry, this, L"", L"vfx", false, 0);
        s_FalloffFactorCmd.Add(L"grfalloff", VFX::SetGodRaysFalloffFactor, this, L"God Rays Falloff Factor", L"vfx",
            false, 0);
        s_SizeCmd.Add(L"grraysize", VFX::SetGodRaysSize, this, L"God Rays Size", L"vfx", false, 0);
        s_MagnificationFactorCmd.Add(L"grmagf", VFX::SetGodRaysMagnificationFactor, this,
            L"God Rays Magnification Factor", L"vfx", false, 0);
        s_CloudBlockFactorCmd.Add(L"grblock", VFX::SetGodRaysCloudBlockFactor, this, L"God Rays Cloud Block Factor",
            L"vfx", false, 0);
        s_SurfaceDivisorCmd.Add(L"grsurfdiv", VFX::SetGodRaysSurfaceDivisor, this,
            L"God Rays Resolution (Surface divisior)", L"vfx", false, 0);
        return true;
    }

    // CD2 0x82797D58.
    void cGodRaysManager::Render(void *pView)
    {
        const XMMATRIX *pCamera = static_cast<const XMMATRIX *>(pView);
        D3DDevice *pDevice = g_Display.GetDevice();
        if (!s_nGodRaysEnabled)
            return;
        if (!m_pTexture && !CreateTargets())
            return;
        if (!m_pOcclusionQuery)
            pDevice->CreateQuery(D3DQUERYTYPE_OCCLUSION, &m_pOcclusionQuery);

        // Where the sun is on the screen, from 0 to 1.
        D3DXMATRIX mViewProjection;
        VFX::GetViewProjection(&mViewProjection);
        D3DXMatrixTranspose(&mViewProjection, &mViewProjection);
        XMMATRIX mCamera = *pCamera;
        float fRaysSize = VFX::g_fFarClip * (1.0f / 6.0f) + s_fGodRaysSize;
        // The camera's position is its matrix's fourth row. CD2 adds the position first, which c2 does only when it is read
        // from the matrix here, not through a vector built from _41, _42 and _43.
        const D3DXVECTOR3 &vCameraPosition = reinterpret_cast<const D3DXVECTOR3 &>(mCamera.r[3]);
        D3DXVECTOR3 vSun = vCameraPosition + -VFX::g_vSunDirection * VFX::g_fFarClip;
        float fAlpha = 1.0f;
        D3DXVECTOR3 vProjected;
        D3DXVec3TransformCoord(&vProjected, &vSun, &mViewProjection);
        if (vProjected.x < -1.0f)
            vProjected.x = -1.0f;
        else if (vProjected.x > 1.0f)
            vProjected.x = 1.0f;
        if (vProjected.y < -1.0f)
            vProjected.y = -1.0f;
        else if (vProjected.y > 1.0f)
            vProjected.y = 1.0f;
        D3DXVECTOR2 vCentre((vProjected.x + 1.0f) * 0.5f, (1.0f - vProjected.y) * 0.5f);

        // The rays fade towards the edges of the screen.
        if (vCentre.x >= 1.0f - s_fGodRaysEdgeFade)
            fAlpha = (1.0f - vCentre.x) / s_fGodRaysEdgeFade;
        else if (vCentre.x <= s_fGodRaysEdgeFade)
            fAlpha = vCentre.x / s_fGodRaysEdgeFade;
        if (vCentre.y >= 1.0f - s_fGodRaysEdgeFade)
            fAlpha *= (1.0f - vCentre.y) / s_fGodRaysEdgeFade;
        else if (vCentre.y <= s_fGodRaysEdgeFade)
            fAlpha *= vCentre.y / s_fGodRaysEdgeFade;

        // The last query's result: the sun is visible if more than 50 of the pixels drawn for it were.
        if (m_bQueryIssued && m_pOcclusionQuery)
        {
            D3DOCCLUSIONSTATS stats;
            if (m_pOcclusionQuery->GetData(&stats, sizeof(stats), 0) == S_OK)
            {
                m_bQueryIssued = 0;
                m_bVisible = stats.ZPass > 50;
            }
        }
        int bVisible = m_bVisible;
        if (fAlpha < 0.001f)
            return;

        D3DSurface *pOldColourSurface;
        D3DSurface *pOldDepthSurface;
        pDevice->GetRenderTarget(0, &pOldColourSurface);
        pDevice->GetDepthStencilSurface(&pOldDepthSurface);
        pDevice->SetRenderTarget(0, m_pColourSurface);
        pDevice->SetDepthStencilSurface(m_pDepthSurface);
        if (bVisible)
            pDevice->Clear(0, 0, D3DCLEAR_TARGET, 0, 1.0f, 0);
        VFX::RestoreGodRaysDepth(m_pRestoreDepthShader,
            &g_pRenderTargets->m_Textures[g_TilingMode + g_pRenderTargets->m_nDepthTexture + 1]);
        if (bVisible)
            VFX::cSkyDome::RetInstance()->RenderCloudsToAlpha(*pCamera, s_fGodRaysCloudBlockFactor);

        if (!m_bQueryIssued && m_pOcclusionQuery)
            m_pOcclusionQuery->Issue(D3DISSUE_BEGIN);
        VFX::cShader_GodRaysRaysRect_Traits::Draw(m_pRaysRectShader, *pCamera, vSun,
            D3DXVECTOR3(fRaysSize, fRaysSize, fRaysSize), fAlpha);
        if (!m_bQueryIssued && m_pOcclusionQuery)
        {
            m_pOcclusionQuery->Issue(D3DISSUE_END);
            m_bQueryIssued = 1;
        }

        if (bVisible)
        {
            pDevice->Resolve(D3DRESOLVE_RENDERTARGET0 | D3DRESOLVE_FRAGMENT0, 0, m_pTexture, 0, 0, 0, 0, 0.0f, 0, 0);
            VFX::BlurGodRays(m_pRadialBlurShader, vCentre, m_pTexture);
            pDevice->Resolve(D3DRESOLVE_RENDERTARGET0 | D3DRESOLVE_FRAGMENT0, 0, m_pTexture, 0, 0, 0, 0, 0.0f, 0, 0);
        }
        pDevice->SetDepthStencilSurface(pOldDepthSurface);
        pDevice->SetRenderTarget(0, pOldColourSurface);

        if (bVisible)
        {
            VFX::DrawScreenQuad(m_pAddRaysShader, &g_pRenderTargets->m_Textures[g_TilingMode], m_pTexture, 1.0f, 0xFFFF,
                0, 0);
            if (s_nGodRaysMode)
            {
                // CD2 0x83A064A8.
                static VFX::cShader *s_pPassThroughShader;
                if (!s_pPassThroughShader)
                    s_pPassThroughShader = new VFX::cShader_GodRaysPassThrough;
                VFX::DrawScreenQuad(s_pPassThroughShader, m_pTexture, 0, 0.2f, 0, 0, 0);
            }
            pDevice->Resolve(D3DRESOLVE_RENDERTARGET0 | D3DRESOLVE_FRAGMENT0, 0,
                &g_pRenderTargets->m_Textures[g_TilingMode], 0, 0, 0, 0, 0.0f, 0, 0);
        }
    }

    // CD2 0x82798340. The command names are ours, after the settings they store.
    enum
    {
        CMD_Enabled,
        CMD_SurfaceDivisorShift,
        CMD_Size,
        CMD_CloudBlockFactor,
        CMD_FalloffFactor,
        CMD_EdgeFade,
        CMD_MagnificationFactor
    };

    void cGodRaysControl::HandleAttributes(const RWS::CAttributePacket &attributes)
    {
        for (RWS::CAttributeCommandIterator it(attributes, "cGodRaysControl"); !it.IsFinished(); ++it)
        {
            switch (it->GetCommandId())
            {
            case CMD_Enabled:
                s_nGodRaysEnabled = it->GetAs_Int32();
                break;
            case CMD_SurfaceDivisorShift:
                {
                    int nDivisor = 1 << it->GetAs_Int32();
                    if (nDivisor != s_nGodRaysSurfaceDivisor)
                    {
                        s_nGodRaysSurfaceDivisor = nDivisor;
                        if (s_pGodRaysManager)
                            s_pGodRaysManager->CreateTargets();
                    }
                }
                break;
            case CMD_Size:
                s_fGodRaysSize = it->GetAs_Real();
                break;
            case CMD_CloudBlockFactor:
                s_fGodRaysCloudBlockFactor = it->GetAs_Real();
                break;
            case CMD_FalloffFactor:
                s_fGodRaysFalloffFactor = it->GetAs_Real();
                break;
            case CMD_MagnificationFactor:
                s_fGodRaysMagnificationFactor = it->GetAs_Real();
                break;
            case CMD_EdgeFade:
                s_fGodRaysEdgeFade = it->GetAs_Real();
                break;
            }
        }
    }

    static RWS::CClassFactory::CRegistrar cGodRaysControlRegistrar(
        "cGodRaysControl", cGodRaysControl::MakeNew, 0x1c, false);
}

namespace VFX
{
    void SetGodRaysCloudBlockFactor(void *, wchar_t *argument)
    {
        s_fGodRaysCloudBlockFactor = static_cast<float>(_wtof(argument));
    }

    void SetGodRaysFalloffFactor(void *, wchar_t *argument)
    {
        s_fGodRaysFalloffFactor = static_cast<float>(_wtof(argument));
    }

    void SetGodRaysMagnificationFactor(void *, wchar_t *argument)
    {
        s_fGodRaysMagnificationFactor = static_cast<float>(_wtof(argument));
    }

    void SetGodRaysSize(void *, wchar_t *argument)
    {
        s_fGodRaysSize = static_cast<float>(_wtof(argument));
    }

    void SetGodRaysSurfaceDivisor(void *context, wchar_t *argument)
    {
        int divisor = _wtoi(argument);
        if (divisor & 1)
            return;
        if (divisor < 1)
            divisor = 0;
        else if (divisor > 16)
            divisor = 16;
        if (divisor != s_nGodRaysSurfaceDivisor)
        {
            s_nGodRaysSurfaceDivisor = divisor;
            static_cast<unknown::cGodRaysManager *>(context)->CreateTargets();
        }
    }

    void SetGodRaysMode(void *, wchar_t *argument)
    {
        s_nGodRaysMode = _wtoi(argument);
    }

    void SetGodRaysTry(void *, wchar_t *argument)
    {
        s_nGodRaysTry = _wtoi(argument);
    }

    // CD2 0x82797560.
    void BlurGodRays(cShader *pShader, const D3DXVECTOR2 &vCentre, D3DTexture *pTexture)
    {
        float constants[3][4] =
        {
            { vCentre.x, vCentre.y, 0.0f, 0.0f },
            { s_fGodRaysFalloffFactor, 0.0f, 0.0f, 0.0f },
            { s_fGodRaysMagnificationFactor, 0.0f, 0.0f, 0.0f }
        };
        g_Display.GetDevice()->SetPixelShaderConstantF(0, constants[0], 3);
        DrawScreenQuad(pShader, pTexture, 0, 1.0f, 0xFFFF, 0, 0);
    }
}
