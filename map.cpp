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
#include <cmath>

#include "direct3d.h"
#include "map.h"
#include "shader.h"
#include "collision.h"
#include "keyboard.h"
#include "mouse.h"
#include "sprite.h"
#include "camera2d.h"



//*****************************************************************************
// グローバル変数
//*****************************************************************************
static	ID3D11Device* g_pDevice = NULL;
static	ID3D11DeviceContext* g_pContext = NULL;
static	ID3D11ShaderResourceView* g_Texture;
// 画面サイズ取得
const float SCREEN_WIDTH = (float)Direct3D_GetBackBufferWidth();
const float SCREEN_HEIGHT = (float)Direct3D_GetBackBufferHeight();

//エディター用
int currentTile = 1;
const int MAX_TILE = 4;		//タイル数に合わせた
bool prvL = false;
bool prvR = false;
int prvScroll = 0;
XMFLOAT2 previewPos{ 0.0f, 0.0f };
bool showPreview = false;
XMFLOAT4 previewColor{1.0f,1.0f,1.0f,0.5f};
bool editMode = false;

std::vector<std::vector<int>> MapChip;

std::vector<TILE> Tile;

int MapWidth = 0;
int MapHeight = 0;

XMFLOAT2 startPos;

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

	MapRebuild();
	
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

	if (Keyboard_IsKeyDownTrigger(KK_I))
	{
		editMode = !editMode;
	}
	if (!editMode)
	{
		showPreview = false;
		Mouse_State mouse{};
		Mouse_GetState(&mouse);

		prvL = mouse.leftButton;
		prvR = mouse.rightButton;

		return;
	}

	if (Keyboard_IsKeyDownTrigger(KK_R))
	{
		MapReload();
	}
	
	if (editMode&&Keyboard_IsKeyDownTrigger(KK_Z))
	{
		MapSaveCSV("asset\\map\\map.csv");
	}
	
	if (editMode&&Keyboard_IsKeyDownTrigger(KK_N))
	{
		AddRow();
	}
	
	if (editMode&&Keyboard_IsKeyDownTrigger(KK_K))
	{
		AddColumn();
	}
	
	if (editMode&&Keyboard_IsKeyDownTrigger(KK_U))
	{
		RemoveRow();
	}
	
	if (editMode&&Keyboard_IsKeyDownTrigger(KK_J))
	{
		RemoveColumn();
	}

	Mouse_State mouse{};
	Mouse_GetState(&mouse);
	int mouseScroll = mouse.scrollWheelValue - prvScroll;
	int steps = mouseScroll / WHEEL_DELTA;
	if (mouseScroll != 0)
	{
		if (steps > 0)
		{
			currentTile--;
		}
		else if (steps < 0)
		{
			currentTile++;
		}
		if (currentTile > MAX_TILE)
		{
			currentTile = 1;
		}
		if (currentTile < 1)
		{
			currentTile = MAX_TILE;
		}
	}
	
	XMFLOAT2 mouseScreen{static_cast<float>(mouse.x), static_cast<float>(mouse.y)};

	XMFLOAT2 mouseWorld = Camera2D_ScreenToWorld(mouseScreen);

	int mx = 0;
	int my = 0;

	bool inMap = MouseToMap(mouseWorld, mx, my);
	showPreview = inMap && !mouse.rightButton;

	if (showPreview)
	{
		previewPos = XMFLOAT2(
			startPos.x + mx * TILE_SIZE,
			startPos.y - my * TILE_SIZE
		);
	}

	if (inMap && mouse.leftButton && !prvL)
	{
			SetTile(mx, my, currentTile);
	}
	if (inMap && mouse.rightButton && !prvR)
	{
			SetTile(mx, my, 0);
	}

	prvScroll = mouse.scrollWheelValue;
	prvL = mouse.leftButton;
	prvR = mouse.rightButton;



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

	if (editMode&&showPreview)
	{
		DrawSpriteAq(
			previewPos,
			XMFLOAT2(TILE_SIZE, TILE_SIZE),
			previewColor,
			currentTile - 1,4,4
		);
	}
}


void SetTile(int x, int y, int tileID)
{
	if (x < 0 || x >= MapWidth || 
		y < 0 || y >= MapHeight)
	{
		return;
	}


	if (tileID < 0 || tileID>16)
	{
		return;
	}
	if (MapChip[y][x] == tileID)
	{
		return;
	}
	MapChip[y][x] = tileID;

	MapRebuild();

}

const std::vector<TILE>& GetTiles()
{
	return Tile;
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


void MapRebuild()
{
	Tile.clear();

	startPos={ -(TILE_SIZE / 2.0f) * 10, (TILE_SIZE / 2.0f) * 5.0f };

	Tile.reserve(MapWidth * MapHeight);

	for (int y = 0; y < MapHeight; y++)
	{
		for (int x = 0; x < MapWidth; x++)
		{
			int tileID = MapChip[y][x];

			if (tileID <= 0)
			{
				continue;
			}

			TILE tile{};

			tile.pos = XMFLOAT2(
				startPos.x + x * TILE_SIZE,
				startPos.y - y * TILE_SIZE
			);

			tile.size = XMFLOAT2(
				TILE_SIZE,
				TILE_SIZE
			);

			tile.use = true;

			// CSV ID ー＞テクスチャ
			tile.txt = tileID - 1;

			tile.col = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

			Tile.push_back(tile);
		}
	}


}


void MapReload()
{
	if (!LoadMapCSV("asset\\map\\map.csv"))
	{
		return;
	}

	MapRebuild();
}



bool MouseToMap(const XMFLOAT2& worldPos,int&mx, int& my)
{
	mx = static_cast<int>(floorf((worldPos.x - startPos.x + TILE_SIZE / 2.0f) / TILE_SIZE));
	my = static_cast<int>(floorf((startPos.y - worldPos.y + TILE_SIZE / 2.0f) / TILE_SIZE));

	return (mx >= 0 && mx < MapWidth &&
			my >= 0 && my < MapHeight);

}


bool MapEditor()
{
	return editMode;
}


void AddRow()
{
	if (MapWidth <= 0)
		return;

	MapChip.push_back(
		std::vector<int>(MapWidth, 0)
	);

	MapHeight++;

	MapRebuild();
}
void AddColumn()
{
	if (MapHeight <= 0)
		return;

	for (auto& row : MapChip)
	{
		row.push_back(0);
	}

	MapWidth++;

	MapRebuild();
}

void RemoveRow()
{
	if (MapHeight <= 1)
		return;

	MapChip.pop_back();

	MapHeight--;

	MapRebuild();
	}
void RemoveColumn()
{
	if (MapWidth <= 1)
		return;

	for (auto& row : MapChip)
	{
		row.pop_back();
	}

	MapWidth--;

	MapRebuild();
}



bool MapSaveCSV(const char* filename)
{
	std::ofstream file(filename);

	if (!file.is_open())
	{
		return false;
	}

	for (int y = 0; y < MapHeight; y++)
	{
		for (int x = 0; x < MapWidth; x++)
		{
			file << MapChip[y][x];

			if (x < MapWidth - 1)
			{
				file << ",";
			}
		}

		file << "\n";
	}

	return file.good();
}



//無視	
	//for (int i = 0; i < static_cast<int>(Tile.size()); i++)
	//{
	//	Tile[i].pos = XMFLOAT2(0.0f, 0.0f);
	//	Tile[i].size = XMFLOAT2(
	//		TILE_SIZE,
	//		TILE_SIZE
	//	);
	//	Tile[i].use = false;
	//	Tile[i].txt = GRASS;
	//	Tile[i].col = XMFLOAT4(
	//		1.0f,
	//		1.0f,
	//		1.0f,
	//		1.0f
	//	);
	//}
	////タイル生成
	//for (int y = 0; y < MapHeight; y++)
	//{
	//	for (int x = 0; x < MapWidth; x++)
	//	{
	//		int tileID = MapChip[y][x];
	//		if (tileID != 0)
	//		{
	//			SetTile(
	//				startPos.x + x * TILE_SIZE,
	//				startPos.y - y * TILE_SIZE,
	//				TILE_SIZE,
	//				TILE_SIZE,
	//				tileID - 1
	//			);
	//		}
	//	}
	//}
	// 
	// 
//TILE* GetTile(void)
//{
//	return Tile.data();
//}