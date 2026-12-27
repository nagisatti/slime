/*======================================================================================//
*  ・map.cpp
*
*
*    作成者 アキ  変更日 2026/12/09
*    変更者 佐藤  変更日 2026/12/16
*			
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "direct3d.h"
#include "map.h"
#include "shader.h"
#include "collision.h"
#include "keyboard.h"
#include "mouse.h"
#include "sprite.h"
#include "camera2d.h"
#include "player.h"
#include "mapEditor.h"
#include "breakCeiling.h"
#include "movingRock.h"
#include "fallingFloor.h"
#include "poison.h"


//*****************************************************************************
// グローバル変数
//*****************************************************************************
static	ID3D11Device* g_pDevice = NULL;
static	ID3D11DeviceContext* g_pContext = NULL;
static	ID3D11ShaderResourceView* g_Texture;
// 画面サイズ取得
const float SCREEN_WIDTH = (float)Direct3D_GetBackBufferWidth();
const float SCREEN_HEIGHT = (float)Direct3D_GetBackBufferHeight();

XMFLOAT2 startPos;

static std::vector<std::vector<int>> MapChip;
static int MapWidth = 0;
static int MapHeight = 0;

std::vector<TILE> Tile;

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
	FallingFloorInitialize();

	// 崩れる天井の初期化
	BreakCeilingInitialize();

	// 動く岩の初期化
	MovingRockInitalize();
	
	// マップのエディタ初期化
	MapEditorInitialize();
}


//*****************************************************************************
// 終了処理
//*****************************************************************************
void MapFinalize()
{
	// 落下中のブロックを削除
	BreakCeilingFinalize();

	// 動く岩の終了処理
	MovingRockFinalize();
	FallingFloorFinalize();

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
	/*	エディタ－操作*/
	MapEditorUpdate();

	// 通常プレイ中のみ脆い天井を更新
	if (!MapEditor())
	{
		BreakCeilingUpdate();
		MovingRockUpdate();
     FallingFloorUpdate();
		PoisonUpdate();
	}
	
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
			XMFLOAT2 drawPos = Tile[i].pos;

			// 脆い天井だけ揺らす
			if (Tile[i].txt == BREAK_CEILING - 1)
			{
				drawPos.x += BreakCeilingGetShakeOffset();
			}

			int txt = 0;
			switch (Tile[i].txt + 1)
			{
			case 0:
				txt = 0;
				break;
			case GRASS:
				txt = GRASS - 1;
				break;
			case DIRT:
				txt = DIRT - 1;
				break;
			case STONE:
				txt = STONE - 1;
				break;
			case WATER:
				txt = WATER - 1;
				break;
			case BREAK_CEILING:
				txt = STONE;
				break;
			case POISON:
				txt = WATER - 1;
				break;
			}

			DrawSpriteAq(
				drawPos,
				Tile[i].size,
				Tile[i].col,
				txt, 4, 4);
		}
	}

	// 落下中の脆い天井を描画
	BreakCeilingDraw(g_Texture);

	// 動く岩の描画
	MovingRockDraw(g_Texture);
	FallingFloorDraw(g_Texture);

	// エディタモードの描画
	MapEditorDraw(g_Texture);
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

// タイルが固体（触れる）か？
bool TileIsSolid(int tileID)
{
	switch (tileID)
	{
	case GRASS: //草 
	case DIRT: //土
	case STONE: //石
	case BREAK_CEILING: //脆い天井
		return true;
	default:
		return false;
	}
}

bool MapCheckTileCollision(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize, int& hitTileID)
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

bool MapCheckCollision(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize, int& hitTileID)
{
	if (MapCheckTileCollision(pos, size, hitPos, hitSize, hitTileID))
	{
		return true;
	}

	// 動く岩の当たっているかの判定
	if (MovingRockCheckCollision(pos, size, hitPos, hitSize))
	{
		hitTileID = 0;
		return true;
	}

	if (FallingFloorCheckCollision(pos, size, hitPos, hitSize))
	{
		hitTileID = FALLING_FLOOR;
		return true;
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
	startPos={ -(TILE_SIZE / 2.0f) * 10, (TILE_SIZE / 2.0f) * 5.0f };

	Tile.reserve(MapWidth * MapHeight);

	for (int y = 0; y < MapHeight; y++)
	{
		for (int x = 0; x < MapWidth; x++)
		{
			int tileID = MapChip[y][x];

            if (tileID <= 0 || tileID == FALLING_FLOOR)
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

XMFLOAT2 MapToWorld(int x, int y)
{
	return XMFLOAT2{
		startPos.x + x * TILE_SIZE,
		startPos.y - y * TILE_SIZE
	};
}

bool MouseToMap(const XMFLOAT2& worldPos,int&mx, int& my)
{
	mx = static_cast<int>(floorf((worldPos.x - startPos.x + TILE_SIZE / 2.0f) / TILE_SIZE));
	my = static_cast<int>(floorf((startPos.y - worldPos.y + TILE_SIZE / 2.0f) / TILE_SIZE));

	return (mx >= 0 && mx < MapWidth &&
			my >= 0 && my < MapHeight);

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

//*****************************************************************************
// マップチップのゲッター
//*****************************************************************************
int MapGetTile(int x, int y)
{
	if (x < 0 || x >= MapWidth || y < 0 || y >= MapHeight) return 0;

	return MapChip[y][x];
}

//*****************************************************************************
// マップチップのセッター
//*****************************************************************************
bool MapSetTile(int x, int y, int tileID)
{
	if (x < 0 || x >= MapWidth || y < 0 || y >= MapHeight) return false;

	if (tileID < 0 || tileID > 16)
	{
		return false;
	}

	if (MapChip[y][x] == tileID)
	{
		return false;
	}

	MapChip[y][x] = tileID;
	return true;
}

//*****************************************************************************
// マップ幅のゲッター
//*****************************************************************************
int MapGetWidth()
{
	return MapWidth;
}

//*****************************************************************************
// マップ高さのゲッター
//*****************************************************************************
int MapGetHeight()
{
	return MapHeight;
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