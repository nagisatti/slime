/*======================================================================================//
*  ・map.cpp
*
*
*    作成者 アキ  変更日 2026/11/23
*			アキ  変更日 2026/12/03
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <d3d11.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <DirectXMath.h>
#include "direct3d.h"
#include "map.h"
#include "shader.h"
#include "collision.h"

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

std::vector<std::vector<int>> MapChip;

std::vector<TILE> Tile;

int MapWidth = 0;
int MapHeight = 0;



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

	
	XMFLOAT2 startPos{ -(TILE_SIZE / 2.0f)*10, ((MapHeight - 1) * TILE_SIZE) / 2.0f};
	// Allocate enough tiles for the map
	Tile.clear();
	Tile.resize(MapWidth * MapHeight);

	// Initialize tiles
	for (int i = 0; i < static_cast<int>(Tile.size()); i++)
	{
		Tile[i].pos = XMFLOAT2(0.0f, 0.0f);

		Tile[i].size = XMFLOAT2(
			TILE_SIZE,
			TILE_SIZE
		);

		Tile[i].use = false;
		Tile[i].txt = GRASS;

		Tile[i].col = XMFLOAT4(
			1.0f,
			1.0f,
			1.0f,
			1.0f
		);
	}

	// Generate map tiles
	for (int y = 0; y < MapHeight; y++)
	{
		for (int x = 0; x < MapWidth; x++)
		{
			int tileID = MapChip[y][x];

			if (tileID != 0)
			{
				SetTile(
					startPos.x+x * TILE_SIZE,
					startPos.y-y * TILE_SIZE,
					TILE_SIZE,
					TILE_SIZE,
					tileID-1
				);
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

	for (int i = 0; i < static_cast<int>(Tile.size()); i++)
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
	for (int i = 0; i < static_cast<int>(Tile.size()); i++)
	{
		if (!Tile[i].use)
		{
			Tile[i].pos = XMFLOAT2(x, y);
			Tile[i].size = XMFLOAT2(w, h);
			Tile[i].use = true;
			Tile[i].txt = txt;

			break;
		}
	}
}

TILE* GetTile(void)
{
	return Tile.data();
}

bool TileIsSolid(int tileID)
{
	switch (tileID)
	{
	case 1: //草 
	case 2: //土
	case 3: //石

		return true;
	default:
		return false;
	}
}

bool MapCheckCollision(const DirectX::XMFLOAT2& pos, const DirectX::XMFLOAT2& size, DirectX::XMFLOAT2& hitPos, DirectX::XMFLOAT2& hitSize, int& hitTileID)
{
	hitTileID = 0; 

	for (const TILE& tile : Tile)
	{
		if (!tile.use)
		{
			continue;
		}
		int tileID = tile.txt + 1;

		if (!TileIsSolid(tileID))
		{
			continue;
		}

		//AABB 
		if (CheckBoxCollider(pos, tile.pos, size, tile.size))
		{
			hitPos = tile.pos;
			hitSize = tile.size;
			hitTileID = tileID;
			return true;
		}
	}
	return false;
}

int GetTileType(const XMFLOAT2& pos, const XMFLOAT2& size)
{
	for (const TILE& tile : Tile)
	{
		if (!tile.use)
		{
			continue;
		}

		if (CheckBoxCollider(
			pos,
			tile.pos,
			size,
			tile.size))
		{
			return tile.txt + 1;
		}
	}

	return 0; // No tile
}

bool LoadMapCSV(const char* filename)
{
	std::ifstream file(filename);

	if (!file.is_open())
	{
		return false;
	}

	std::vector<std::vector<int>> newMap;
	std::string line;
	int expectedWidth = -1;

	while (std::getline(file, line))
	{
		if (line.empty())
		{
			return false;
		}

		std::stringstream ss(line);
		std::string value;

		std::vector<int> row;

		while (std::getline(ss, value, ','))
		{
			try
			{
				size_t parsed = 0;
				int tileID = std::stoi(value, &parsed);

				if (value.find_first_not_of(" \t\r", parsed)
					!= std::string::npos)
				{
					return false;
				}

				if (tileID < 0 || tileID >16)
				{
					return false;
				}

				row.push_back(tileID);
			}
			catch (...)
			{
				return false;
			}
		}

		if (row.empty() || line.back() == ',')
		{
			return false;
		}

		if (expectedWidth == -1)
		{
			expectedWidth = static_cast<int>(row.size());
		}
		else if (static_cast<int>(row.size()) != expectedWidth)
		{
			return false;
		}

		newMap.push_back(row);
	}

	if (newMap.empty())
	{
		return false;
	}

	MapWidth = expectedWidth;
	MapHeight = static_cast<int>(newMap.size());

	MapChip = std::move(newMap);

	return true;
}