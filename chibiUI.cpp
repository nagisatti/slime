/*======================================================================================//
*  ・chibi.cpp
*    小スライムのUIの処理を書いてます
*
*    作成者 アキ  変更日 2026/12/14
*
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <DirectXMath.h>
#include "direct3d.h"
#include "sprite.h"
#include "chibiUI.h"
#include "camera2d.h"
#include <string>

//*****************************************************************************
// グローバル変数
//*****************************************************************************
static ID3D11Device* g_pDevice = NULL;
static ID3D11DeviceContext* g_pContext = NULL;
static ID3D11ShaderResourceView* g_Texture = nullptr;
static ID3D11ShaderResourceView* g_NumberTexture = nullptr;

const float screenWidth = static_cast<float>(Direct3D_GetBackBufferWidth());
const float screenHeight = static_cast<float>(Direct3D_GetBackBufferHeight());

//*****************************************************************************
// 初期化
//*****************************************************************************
void ChibiUIInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{

	// テクスチャ読み込み
	TexMetadata metadata;
	ScratchImage image;
	LoadFromWICFile(L"Asset\\Texture\\cat.jpg", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(),
		image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);


	TexMetadata numberMetadata;
	ScratchImage numberImage;
	LoadFromWICFile(L"Asset\\Texture\\number.png",	WIC_FLAGS_NONE,	&numberMetadata,numberImage);
	CreateShaderResourceView(pDevice,numberImage.GetImages(),
		numberImage.GetImageCount(),numberMetadata,&g_NumberTexture);
	assert(g_NumberTexture);

}

//*****************************************************************************
// 終了処理
//*****************************************************************************
void ChibiUIFinalize()
{

	if (g_Texture != nullptr)
	{
		g_Texture->Release();
		g_Texture = nullptr;
	}

	if (g_NumberTexture != nullptr)
	{
		g_NumberTexture->Release();
		g_NumberTexture = nullptr;
	}
}

//*****************************************************************************
// 更新処理
//*****************************************************************************
void ChibiUIUpdate()
{

}

//*****************************************************************************
// 描画処理
//*****************************************************************************
void ChibiUIDraw()
{
	if (!g_Texture)return;

	const float iconSize = 96.0f;
	const float margin = 20.0f;
	float scale = 64.0f * GetCamera2DZoom();

	//アイコン
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_Texture);

	XMFLOAT2 screenPos{ margin + iconSize * 0.5f, margin + iconSize * 0.5f };
	XMFLOAT2 worldPos = Camera2D_ScreenToWorld(screenPos);
	XMFLOAT2 size{ iconSize / scale, iconSize / scale };
	XMFLOAT4 color{1.0f,1.0f,1.0f,1.0f };

	DrawSprite(worldPos, size, color);
	

	//数字
	int count = GetChibiCount();
	XMFLOAT2 numberScreen{	128.0f,	 64.0f	};

	ChibiUINumberDraw(count, numberScreen);

}

void ChibiUINumberDraw(int number, XMFLOAT2 screenPos)
{
	if (!g_NumberTexture)return;

	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_NumberTexture);
	const float digitWidth = 48.0f;
	const float digitHeight = 64.0f;
	float scale = 64.0f * GetCamera2DZoom();
	XMFLOAT2 digitSize{ digitWidth / scale,	digitHeight / scale };
	XMFLOAT4 color{ 1.0f,1.0f,1.0f,1.0f };

	std::string text = std::to_string(number);

	for (int i = 0; i < static_cast<int>(text.size()); i++)
	{
		int digit = text[i] - '0';
		XMFLOAT2 digitScreen{ screenPos.x + i * digitWidth, screenPos.y };
	XMFLOAT2 digitWorld = Camera2D_ScreenToWorld(digitScreen);


		DrawSpriteAq(digitWorld, digitSize, color, digit, 5, 2);
	}

}
