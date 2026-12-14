/*======================================================================================//
*  ・lighting.cpp
*
*    作成者 アキ  変更日 2026/11/23
*			佐藤  変更日 2026/12/14
*
*
//======================================================================================*/
//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "lighting.h"
#include "camera2d.h"
#include "player.h"
#include "sprite.h"
#include "map.h"
#include <fstream>
#include <vector>
#include <filesystem>
#include <algorithm>

using namespace DirectX;


//*****************************************************************************
// 定数
//*****************************************************************************
// 最初のライトの強さ
// 使い方的に統一して良さそうと思った
static constexpr float LIGHT_RAD_SOFT = 1.0f;


//*****************************************************************************
// グローバル変数
//*****************************************************************************
struct DarknessBuffer
{

    XMFLOAT2 lightPos;
    float lightRadius;
    float lightSoftness;

    float darkness;
    float cornerRadius;
    float edgeSoftness;
    float noiseStrength;

    XMFLOAT2 roomCenter;
    XMFLOAT2 roomHalfSize;

    float time;
    XMFLOAT3 padding;
};
static_assert(sizeof(DarknessBuffer) == 64);

// 設定されたライトの強さ
float setLightRadSoft;
// プレイヤーのライト強さ
float playerLightRadSoft;
// 設定されたライトの時間
int LightTime;

//テスト用
static DARKAREA g_DarkRegion{
    XMFLOAT2(0.0f, 0.0f), //位置
    XMFLOAT2(12.0f, 8.0f),  //サイズ
    0.85f, //アルファ、１＝真っ黒
    LIGHT_RAD_SOFT,  //プレイヤーライト半径 - 遠
    LIGHT_RAD_SOFT   //プレイヤーライト半径 - 近
};
float roundness = 4.0f; //暗いところの角　0.0f～4.0f
static float g_FogTime = 0.0f; 
static float g_EdgeSoftness = 40.0f;
static float g_NoiseStrength = 40.0f;

static ID3D11PixelShader* g_DarknessPS = nullptr;
static ID3D11Buffer* g_DarknessBuffer = nullptr;
static ID3D11BlendState* g_DarknessBlend = nullptr;


//*****************************************************************************
// 初期化
//*****************************************************************************
bool LightingInitialize(ID3D11Device* pDevice)
{
    std::ifstream file("darkness_pixshader.cso",std::ios::binary | std::ios::ate);

    // 設定されたライトの強さ初期化
    setLightRadSoft = 0.0f;
    // プレイヤーのライトの強さ初期化
    playerLightRadSoft = 0.0f;
    // 設定されたライトの時間初期化
    LightTime = 0;


    if (!file) return false;

    std::streamsize size = file.tellg();

    if (size <= 0) return false;

    file.seekg(0, std::ios::beg);

    std::vector<char> data(static_cast<size_t>(size));

    if (!file.read(data.data(), size)) return false;

    HRESULT hr = pDevice->CreatePixelShader(data.data(), data.size(), nullptr, &g_DarknessPS);

    if (FAILED(hr)) return false;
 

    D3D11_BUFFER_DESC bufferDesc{};

    bufferDesc.ByteWidth = sizeof(DarknessBuffer);
    bufferDesc.Usage = D3D11_USAGE_DEFAULT;
    bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    hr = pDevice->CreateBuffer(&bufferDesc, nullptr, &g_DarknessBuffer);

    if (FAILED(hr))   return false;
  

    D3D11_BLEND_DESC blendDesc{};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    hr = pDevice->CreateBlendState(&blendDesc, &g_DarknessBlend);

    if (FAILED(hr)) return false;

    return true;
}
//*****************************************************************************
// 終了処理
//*****************************************************************************
 void LightingFinalize()
{
    if (g_DarknessBlend)
    {
        g_DarknessBlend->Release();
        g_DarknessBlend = nullptr;
    }

    if (g_DarknessBuffer)
    {
        g_DarknessBuffer->Release();
        g_DarknessBuffer = nullptr;
    }

    if (g_DarknessPS)
    {
        g_DarknessPS->Release();
        g_DarknessPS = nullptr;
    }
}
 //*****************************************************************************
 // 更新
 //*****************************************************************************
 void LightingUpdate()
{
    g_FogTime += 1.0f / 60.0f;

    // ライトの広さのセット
    g_DarkRegion.lightRad = LightPowerUpdate();
    g_DarkRegion.lightSoft = LightPowerUpdate();
}
 //*****************************************************************************
 // 描画
 //*****************************************************************************
void LightingDraw()
{
    if (!g_DarknessPS ||
        !g_DarknessBuffer ||
        !g_DarknessBlend)
        return;

    ID3D11DeviceContext* context = Direct3D_GetDeviceContext();

    XMFLOAT2 playerScreen = Camera2D_WorldToScreen(PlayerGetPos());
    XMFLOAT2 roomScreen = Camera2D_WorldToScreen(g_DarkRegion.pos);

    float scale = 64.0f * GetCamera2DZoom();

    DarknessBuffer data{};

    data.lightPos = playerScreen;
    data.lightRadius = g_DarkRegion.lightRad * scale;
    data.lightSoftness = g_DarkRegion.lightSoft * scale;
    data.darkness = g_DarkRegion.darkness;
    data.roomCenter = roomScreen;
    data.roomHalfSize = XMFLOAT2(
        g_DarkRegion.size.x * scale * 0.5f,
        g_DarkRegion.size.y * scale * 0.5f);
    data.cornerRadius = (std::min)(roundness * scale,
        (std::min)(data.roomHalfSize.x, data.roomHalfSize.y));
    data.time = g_FogTime;
    data.edgeSoftness = g_EdgeSoftness;
    data.noiseStrength = g_NoiseStrength;

    context->UpdateSubresource(g_DarknessBuffer, 0, nullptr, &data, 0, 0);

    ID3D11PixelShader* oldPS = nullptr;
    ID3D11Buffer* oldBuffer = nullptr;
    ID3D11BlendState* oldBlend = nullptr;

    FLOAT oldBlendFactor[4]{};
    UINT oldSampleMask = 0;

    context->PSGetShader(&oldPS, nullptr, nullptr);
    context->PSGetConstantBuffers(2, 1, &oldBuffer);

    context->OMGetBlendState(&oldBlend, oldBlendFactor, &oldSampleMask);

    context->PSSetShader(g_DarknessPS, nullptr, 0);

    context->PSSetConstantBuffers(2, 1, &g_DarknessBuffer);

    const FLOAT blendFactor[4] = { 0, 0, 0, 0 };

    context->OMSetBlendState(g_DarknessBlend, blendFactor, 0xffffffff);

    float marginPixels = g_NoiseStrength + g_EdgeSoftness + 5.0f;

    float marginWorld = marginPixels / scale;

    XMFLOAT2 drawSize{
        g_DarkRegion.size.x + marginWorld * 2.0f,
        g_DarkRegion.size.y + marginWorld * 2.0f };


    DrawSprite(g_DarkRegion.pos,drawSize, XMFLOAT4(1, 1, 1, 1));


    context->PSSetShader(oldPS, nullptr, 0);
    context->PSSetConstantBuffers(2, 1, &oldBuffer);

    context->OMSetBlendState(oldBlend, oldBlendFactor, oldSampleMask);

    if (oldPS) oldPS->Release();
    if (oldBuffer) oldBuffer->Release();
    if (oldBlend) oldBlend->Release();

}

// ライトの強さの設定
// power    強さ　１以上なら強化　　-１以下なら弱体化
// time     設定する時間      60で1秒
void SetLightPower(float power, int time)
{
    setLightRadSoft = power;

    LightTime = time;
}


float LightPowerUpdate()
{
    if (LightTime > 0)// 設定されたライトの時間が 0より上なら
    {// プレイヤーのライトがセットされたライトより小さいなら
        if (setLightRadSoft > playerLightRadSoft)
        {
            playerLightRadSoft += setLightRadSoft / 50.0f;// ぶわっと広がる
        }
        else if (setLightRadSoft < playerLightRadSoft)// setより広がってしまったら
        {
            playerLightRadSoft = setLightRadSoft;
        }

        LightTime--;
    }
    else if((LightTime == 0) && (setLightRadSoft != 0.0f))// 設定されたライトの時間が 0かつsetが0でないなら
    {// プレイヤーのライトが初期設定ライトより大きいなら
        if (LIGHT_RAD_SOFT < playerLightRadSoft)
        {
            playerLightRadSoft -= setLightRadSoft / 1000.0f;// じわじわと狭める
        }
        else if (LIGHT_RAD_SOFT >= playerLightRadSoft)// 初期設定より狭まってしまったら
        {
            setLightRadSoft = 0.0f;
        }
    }
    else
    {
        playerLightRadSoft = LIGHT_RAD_SOFT;//全て該当しないなら初期設定
    }

    return playerLightRadSoft;
}

