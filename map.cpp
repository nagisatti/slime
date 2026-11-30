/*======================================================================================//
*  ・map.cpp
*
*
*    作成者 アキ  変更日 2026/11/23
*
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <d3d11.h>
#include <DirectXMath.h>
#include "direct3d.h"
#include "map.h"
#include "shader.h"

#include "sprite.h"



//*****************************************************************************
// グローバル変数
//*****************************************************************************
static	ID3D11Device* g_pDevice = NULL;
static	ID3D11DeviceContext* g_pContext = NULL;
static	ID3D11ShaderResourceView* g_Texture;
// 画面サイズ取得
const float SCREEN_WIDTH = (float)Direct3D_GetBackBufferWidth();
const float SCREEN_HEIGHT = (float)Direct3D_GetBackBufferHeight();

float u = 0.0f;
float v = 0.0f;
int txt=0;
TILE Tile[TILE_TOTAL];

int MapChip[MAP_Y][MAP_X] = {
	{0, 0, 0, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 1, 1, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{1, 1, 1, 1, 1, 1, 1, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2},
	{2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2},
	{2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2}
};



//*****************************************************************************
// 初期化
//*****************************************************************************
void MapInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{

	// テクスチャ読み込み
	TexMetadata metadata;
	ScratchImage image;
	LoadFromWICFile(L"Asset\\Texture\\haikei1.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(),
		image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);

	for (int i = 0; i < TILE_TOTAL; i++)
	{
		Tile[i].pos = XMFLOAT2(0.0f, 0.0f);		// 座標
		Tile[i].size = XMFLOAT2(0.0f, 0.0f);	// サイズ
		Tile[i].use = false;					// 使用フラグ
		Tile[i].txt = -1;					// 
		Tile[i].col = XMFLOAT4(1.0f, 1.0f,1.0f,1.0f);							 //

	}

	XMFLOAT2 startPos{ SCREEN_WIDTH/2-10.0f, SCREEN_HEIGHT /2+10.25f};

	//マップチップ配置
	for (int y = 0; y < MAP_Y; y++)
	{
		for (int x = 0; x < MAP_X; x++)
		{
				for (int i = 0; i < TILE_MAX; i++)
				{
					txt = MapChip[y][x];
					switch (txt)
					{
					case 1:
						Tile[MapChip[y][x]].txt = GRASS;
						break;
					case 2:
						Tile[MapChip[y][x]].txt = DIRT;
						break;
					case 3:
						Tile[MapChip[y][x]].txt = STONE;
						break;
					case 4:
						Tile[MapChip[y][x]].txt = WATER;
						break;
					}
					SetTile(
						startPos.x+ x * TILE_SIZE,
						startPos.y-y * TILE_SIZE,
						TILE_SIZE,
						TILE_SIZE,
						txt-1);
				}


			
		}
	}

}

//*****************************************************************************
// 終了処理
//*****************************************************************************
void MapFinalize()
{
	if (g_Texture != NULL)
	{
		g_Texture->Release();
		g_Texture = NULL;
	}

}

//*****************************************************************************
// 更新
//*****************************************************************************
void MapUpdate()
{

}

//*****************************************************************************
// 描画
//*****************************************************************************
void MapDraw()
{
	
	g_pContext = Direct3D_GetDeviceContext();

	g_pContext->PSSetShaderResources(0, 1, &g_Texture);

	for (int i = 0; i < TILE_TOTAL; i++)
	{
		if (Tile[i].use)
		{
			DrawSpriteAq(
				Tile[i].pos,
				Tile[i].size,
				Tile[i].col,
				Tile[i].txt, 4, 4);
		}
	}

}


void SetTile(float x, float y, float w, float h, int txt)
{

	for (int i = 0; i < TILE_TOTAL; i++)
	{
		if (!Tile[i].use&& txt >= 0)
		{
			Tile[i].pos = XMFLOAT2(x, y);				// 座標
			Tile[i].size = XMFLOAT2(w, h);				// サイズ
			Tile[i].use = true;							// 使用フラグ
			Tile[i].txt = txt;							

			break;
		}
	}
}

TILE* GetTile(void)
{
	return Tile;
}
