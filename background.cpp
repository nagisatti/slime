/*======================================================================================//
*  ・background.cpp
*    背景の描画の処理を書いてます
*
*    作成者 大塚  変更日 2026/11/30
*
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <DirectXMath.h>
#include "direct3d.h"
#include "background.h"
#include "sprite.h"
#include "camera2d.h"

//*****************************************************************************
// グローバル変数
//*****************************************************************************
static ID3D11Device* g_pDevice = NULL;
static ID3D11DeviceContext* g_pContext = NULL;
static ID3D11ShaderResourceView* g_Texture;
static CAMERA2D camera;


//*****************************************************************************
// 背景初期化
//*****************************************************************************
void BackGroundInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	// テクスチャ読み込み
	TexMetadata metadata;
	ScratchImage image;
	LoadFromWICFile(L"Asset\\Texture\\background_2.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(),
		image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);

}

//*****************************************************************************
// 背景終了処理
//*****************************************************************************
void BackGroundFinalize()
{
	if (g_Texture != NULL)
	{
		g_Texture->Release();
		g_Texture = NULL;
	}
}

//*****************************************************************************
// 背景更新処理
//*****************************************************************************
void BackGroundUpdate()
{

}

//*****************************************************************************
// 背景描画処理
//*****************************************************************************
void BackGroundDraw()
{
	float left, right, bottom, top;
	Camera2D_GetViewRect(&left, &right, &bottom, &top);

	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_Texture);

	DrawSpriteScroll(
		XMFLOAT2{ (left + right) * 0.5f, (bottom + top) * 0.5f },
		XMFLOAT2{ right - left, top - bottom },
		XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f },
		XMFLOAT2{ 0.0f, 0.0f }
	);

}