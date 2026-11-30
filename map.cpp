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
#include <fstream>
#include <sstream>
#include <string>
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

int MapChip[MAP_Y][MAP_X] = {};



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


	if (!LoadMapCSV("asset\\map\\map.csv"))
	{
		assert(false && "Failed to load map.csv");
		return;
	}

	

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
			txt = MapChip[y][x];

			SetTile(
				startPos.x + x * TILE_SIZE,
				startPos.y - y * TILE_SIZE,
				TILE_SIZE,
				TILE_SIZE,
				MapChip[y][x] - 1);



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



bool LoadMapCSV(const char* filename)
{
	std::ifstream file(filename);

	if (!file.is_open())
	{
		MessageBoxA(
			NULL,
			"Cannot open map.csv! Check file path.",
			"CSV ERROR",
			MB_OK
		);

		return false;
	}

	std::string line;

	for (int y = 0; y < MAP_Y; y++)
	{
		if (!std::getline(file, line))
		{
			return false;
		}

		std::stringstream ss(line);
		std::string value;

		for (int x = 0; x < MAP_X; x++)
		{
			if (!std::getline(ss, value, ','))
			{
				return false;
			}

			try
			{
				MapChip[y][x] = std::stoi(value);
				if (MapChip[y][x] < 0 || MapChip[y][x] > 16)
				{
					return false;
				}
			}
			catch (...)
			{
				return false;
			}
		}

		// Reject additional columns
		if (std::getline(ss, value, ','))
		{
			return false;
		}
	}

	// Reject additional rows
	if (std::getline(file, line))
	{
		return false;
	}

	return true;
}
