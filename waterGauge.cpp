/*======================================================================================//
*  ・waterGaugecpp
*    プレイヤーの水分ゲージの処理
*
*    作成者 大塚  変更日 2026/12/14
*
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <DirectXMath.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include "direct3d.h"
#include "camera2d.h"
#include "sprite.h"
#include "waterGauge.h"

//*****************************************************************************
// 定数
//*****************************************************************************
static constexpr float WATER_GAUGE_WIDTH{ 1000.0f };
static constexpr float WATER_GAUGE_HEIGHT{ 78.0f };
static constexpr float WATER_GAUGE_BOTTOM{ 42.0f };
static constexpr float WATER_GAUGE_RADIUS{ 18.0f };
static constexpr float WATER_GAUGE_INSET_X{ 12.0f };
static constexpr float WATER_GAUGE_INSET_Y{ 30.0f };
static constexpr XMFLOAT4 COLOR_WATER_GAUGE{ 0.62f, 0.88f, 0.92f, 1.0f };

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
static void DrawScreenRect(float x, float y, float width, float height, const XMFLOAT4& color);
static void DrawScreenRectCrop(float x, float y, float width, float height, float texRight, const XMFLOAT4& color);

//*****************************************************************************
// グローバル変数
//*****************************************************************************
static ID3D11ShaderResourceView* g_waterTexture = nullptr;
static ID3D11ShaderResourceView* g_waterFillTexture = nullptr;

//*****************************************************************************
// 水分ゲージ初期化
//*****************************************************************************
void WaterGaugeInitialize(ID3D11Device* device)
{
	TexMetadata metadata;
	ScratchImage image;

	// 水分ゲージの外枠テクスチャ
	metadata = {};
	image.Release();
	HRESULT hr = LoadFromWICFile(L"asset\\texture\\Water.png", WIC_FLAGS_NONE, &metadata, image);
	if (SUCCEEDED(hr))
	{
		CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_waterTexture);
	}

	// 水分ゲージの水色部分テクスチャ
	metadata = {};
	image.Release();
	hr = LoadFromWICFile(L"asset\\texture\\Water1.png", WIC_FLAGS_NONE, &metadata, image);
	if (SUCCEEDED(hr))
	{
		CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_waterFillTexture);
	}
}

//*****************************************************************************
// 水分ゲージ終了処理
//*****************************************************************************
void WaterGaugeFinalize()
{
	SAFE_RELEASE(g_waterTexture);
	SAFE_RELEASE(g_waterFillTexture);
}

//*****************************************************************************
// 水分ゲージ描画
//*****************************************************************************
static void DrawScreenRect(float x, float y, float width, float height, const XMFLOAT4& color)
{
	const XMFLOAT2 worldPos = Camera2D_ScreenToWorld(XMFLOAT2{ x, y });
	const XMFLOAT2 worldRight = Camera2D_ScreenToWorld(XMFLOAT2{ x + width, y });
	const XMFLOAT2 worldBottom = Camera2D_ScreenToWorld(XMFLOAT2{ x, y + height });

	DrawSprite(worldPos,
		XMFLOAT2{ std::abs(worldRight.x - worldPos.x), std::abs(worldBottom.y - worldPos.y) },
		color);
}

static void DrawScreenRectCrop(float x, float y, float width, float height, float texRight, const XMFLOAT4& color)
{
	const XMFLOAT2 worldPos = Camera2D_ScreenToWorld(XMFLOAT2{ x, y });
	const XMFLOAT2 worldRight = Camera2D_ScreenToWorld(XMFLOAT2{ x + width, y });
	const XMFLOAT2 worldBottom = Camera2D_ScreenToWorld(XMFLOAT2{ x, y + height });

	DrawSpriteCrop(worldPos,
		XMFLOAT2{ std::abs(worldRight.x - worldPos.x), std::abs(worldBottom.y - worldPos.y) },
		color,
		texRight);
}

void WaterGaugeDraw(float water, float maxWater)
{
	const float waterRate = maxWater > 0.0f	? (std::clamp)(water / maxWater, 0.0f, 1.0f) : 0.0f;

	const float screenWidth = static_cast<float>(Direct3D_GetBackBufferWidth());
	const float screenHeight = static_cast<float>(Direct3D_GetBackBufferHeight());
	const float gaugeX = screenWidth * 0.5f;
	const float gaugeY = screenHeight - WATER_GAUGE_BOTTOM - WATER_GAUGE_HEIGHT * 0.5f;
	const float innerWidth = WATER_GAUGE_WIDTH - WATER_GAUGE_INSET_X * 2.0f;
	const float innerLeft = gaugeX - WATER_GAUGE_WIDTH * 0.5f + WATER_GAUGE_INSET_X;

	if (waterRate > 0.0f)
	{
		const float waterWidth = innerWidth * waterRate;

		if (g_waterFillTexture)
		{
			Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_waterFillTexture);
			DrawScreenRectCrop(innerLeft + waterWidth * 0.5f, gaugeY - 1.0f, waterWidth, WATER_GAUGE_HEIGHT,
				waterRate,
				XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });
		}
	}

	if (g_waterTexture)
	{
		Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_waterTexture);
		DrawScreenRect(gaugeX, gaugeY, WATER_GAUGE_WIDTH, WATER_GAUGE_HEIGHT,XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });
	}
}