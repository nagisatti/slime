/*======================================================================================//
*  ・map.cpp
*
*
*    作成者 アキ  変更日 2026/12/09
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
#include "player.h"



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
const int MAX_TILE = 6;		//タイル数に合わせた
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

//落ちるブロック
std::vector<FALL_BLOCK> FallBlocks;

int breakCeilingCheckTimer = 0;// プレイヤーを調べる間隔タイマー
float shakeCeiling = 0.0f;
const int BREAK_CEILING_CHECK_INTERVAL = 180;// 10フレームに1回、近くにいるか確認
const int SHAKE_CEILING_INTERVAL = 160;// 落下20フレーム前から振動
const float SHAKE_CEILING_POWER = 0.050f;// 落下ブロック振動幅
const float SHAKE_CEILING_SPEED = 1.5f;// 落下ブロック振動速度
const float BREAK_CEILING_RANGE_X =// 落下ブロック落下検知横
TILE_SIZE * 2.0f;
const float BREAK_CEILING_RANGE_Y =// 落下ブロック落下検知下
TILE_SIZE * 4.0f;
const float BREAK_CEILING_GRAVITY = 0.0025f;// 落下時の重力
const float BREAK_CEILING_MAX_SPEED = 0.1f;// 最大落下速度
const float BREAK_CEILING_DAMAGE = 10.0f;// プレイヤーに与えるダメージ
//プレイヤー感知範囲
//左マイナス　右プラス
//上マイナス　下プラス
XMFLOAT4 ceilngSensingRange = { -BREAK_CEILING_RANGE_X, BREAK_CEILING_RANGE_X,	//横方向
								0.0f, BREAK_CEILING_RANGE_Y };


//*****************************************************************************
// 関数初期化
//*****************************************************************************
// プレイヤー感知
bool PlayerSensing(XMFLOAT2 playerPos, XMFLOAT2 blockPos);
bool PlayerSensing(XMFLOAT2 playerPos, XMFLOAT2 blockPos, XMFLOAT4 sensingRange);

//*****************************************************************************
// 初期化
//*****************************************************************************
void MapInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	// 落下ブロック初期化
	FallBlocks.clear();
	breakCeilingCheckTimer = 0;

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
	// 落下中のブロックを削除
	FallBlocks.clear();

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
	// 通常プレイ中のみ脆い天井を更新
	if (!editMode)
	{
		BreakCeilingUpdate();
	}

	/*	エディタ－操作*/ {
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
		if (editMode && Keyboard_IsKeyDownTrigger(KK_Z))
		{
			MapSaveCSV("asset\\map\\map.csv");
		}
		if (editMode && Keyboard_IsKeyDownTrigger(KK_N))
		{
			AddRow();
		}
		if (editMode && Keyboard_IsKeyDownTrigger(KK_K))
		{
			AddColumn();
		}
		if (editMode && Keyboard_IsKeyDownTrigger(KK_U))
		{
			RemoveRow();
		}
		if (editMode && Keyboard_IsKeyDownTrigger(KK_J))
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

		XMFLOAT2 mouseScreen{ static_cast<float>(mouse.x), static_cast<float>(mouse.y) };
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

			if (Tile[i].txt == BREAK_CEILING - 1)// 脆い天井だけ振動
			{
				if (breakCeilingCheckTimer >= SHAKE_CEILING_INTERVAL)
				{
					float shakeTime =
						static_cast<float>(
							breakCeilingCheckTimer - SHAKE_CEILING_INTERVAL);

					drawPos.x +=
						sinf(shakeTime * SHAKE_CEILING_SPEED) * SHAKE_CEILING_POWER;
				}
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
			}

			DrawSpriteAq(
				drawPos,
				Tile[i].size,
				Tile[i].col,
				txt, 4, 4);
		}
	}

	// 落下中の脆い天井を描画
	BreakCeilingDraw();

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
	case GRASS: //草 
	case DIRT: //土
	case STONE: //石
	case BREAK_CEILING: //脆い天井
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

// 落下ブロックの落下検知範囲
XMFLOAT4 CeilngSensingRange()
{
	//左マイナス　右プラス
	//上マイナス　下プラス
	return XMFLOAT4{ -BREAK_CEILING_RANGE_X, BREAK_CEILING_RANGE_X,	//横方向
						0.0f, BREAK_CEILING_RANGE_Y };				//縦方向
}

// プレイヤー感知
bool PlayerSensing(XMFLOAT2 playerPos, XMFLOAT2 blockPos)
{
	// プレイヤーとの距離
	float distanceX = fabsf(playerPos.x - blockPos.x);

	// プレイヤーがブロックより下なら正になる
	float distanceY = blockPos.y - playerPos.y;

	
	// 横方向の範囲外
	if ((distanceX > BREAK_CEILING_RANGE_X))
	{
		return false;
	}

	// プレイヤーがブロックより上にいる
	if (distanceY < 0.0f)
	{
		return false;
	}

	// 下方向の検知距離より遠い
	if (distanceY > BREAK_CEILING_RANGE_Y)
	{
		return false;
	}

	return true;// 全て該当しないなら感知範囲内
}

bool PlayerSensing(XMFLOAT2 playerPos, XMFLOAT2 blockPos, XMFLOAT4 sensingRange)
{
	// プレイヤーがブロックより右なら正になる
	float distanceX = blockPos.x - playerPos.x;

	// プレイヤーがブロックより下なら正になる
	float distanceY = blockPos.y - playerPos.y;


	// 左方向の範囲外
	if (distanceX < sensingRange.x)
	{
		return false;
	}

	// 右方向の範囲外
	if (distanceX > sensingRange.y)
	{
		return false;
	}

	// 上方向の範囲外
	if (distanceY < sensingRange.z)
	{
		return false;
	}

	// 下方向の範囲外
	if (distanceY > sensingRange.w)
	{
		return false;
	}

	return true;// 全て該当しないなら感知範囲内
}

void BreakCeilingUpdate()
{
	Player* player = GetPlayer();

	// プレイヤーが存在しない場合
	if (player == nullptr)
	{
		return;
	}

	XMFLOAT2 playerPosition =
		player->GetPos();

	XMFLOAT2 playerScale =
		player->GetScale();

	// ==================================================
	// 一定間隔でプレイヤーが近くにいるか確認
	// ==================================================
	breakCeilingCheckTimer++;

	if (breakCeilingCheckTimer >=
		BREAK_CEILING_CHECK_INTERVAL)
	{
		breakCeilingCheckTimer = 0;

		bool mapChanged = false;

		for (int y = 0; y < MapHeight; y++)
		{
			for (int x = 0; x < MapWidth; x++)
			{
				// 脆い天井以外は無視
				if (MapChip[y][x] !=
					BREAK_CEILING)
				{
					continue;
				}

				// マップ座標からワールド座標へ変換
				XMFLOAT2 blockPosition
				{
					startPos.x + x * TILE_SIZE,
					startPos.y - y * TILE_SIZE
				};

				// プレイヤー感知
				if (!PlayerSensing(playerPosition, blockPosition, ceilngSensingRange))
				{
					continue;
				}

				//PlayerSensing(GetPlayer()->GetPos(), blockPosition);// <-これ？
				// ==========================================
				// 落下ブロックを作成
				// ==========================================
				FALL_BLOCK newBlock{};

				newBlock.pos =
					blockPosition;

				newBlock.size =
					XMFLOAT2(TILE_SIZE, TILE_SIZE);

				newBlock.velocityY = 0.0f;

				newBlock.tileID = MapChip[y][x];

				newBlock.use = true;
				newBlock.contactTrigger = false;

				FallBlocks.push_back(newBlock);

				// 通常マップから一時的に消す
				MapChip[y][x] = 0;

				mapChanged = true;
			}
		}

		// 複数ブロックが落ちても、再構築は1回だけ
		if (mapChanged)
		{
			MapRebuild();
		}
	}

	// ==================================================
	// 落下ブロックの更新
	// ==================================================
	bool landedBlockExists = false;

	for (FALL_BLOCK& block : FallBlocks)
	{
		if (!block.use)
		{
			continue;
		}

		// ==========================================
		// 重力
		// ==========================================
		block.velocityY -=
			BREAK_CEILING_GRAVITY;

		if (block.velocityY <
			-BREAK_CEILING_MAX_SPEED)
		{
			block.velocityY =
				-BREAK_CEILING_MAX_SPEED;
		}

		// ==========================================
		// Y方向へ移動
		// ==========================================
		block.pos.y +=
			block.velocityY;

		// ==========================================
		// ブロック側からプレイヤーとの接触判定
		// ==========================================
		bool hitPlayer =
			CheckBoxCollider(
				block.pos,
				playerPosition,
				block.size,
				playerScale);

		if (hitPlayer)
		{
			// 落下中かつ接触した瞬間だけダメージ
			if (block.velocityY < 0.0f &&
				!block.contactTrigger)
			{
				float nextWater =
					player->GetWater() -
					BREAK_CEILING_DAMAGE;

				if (nextWater > 0.0f)
				{
					player->SetWater(nextWater);
				}
				else
				{
					player->SetWater(0.0f);
				}

				block.contactTrigger = true;
			}
		}
		else
		{
			// プレイヤーから離れた
			block.contactTrigger = false;
		}

		// ==========================================
		// 地面・他タイルとの接触判定
		// ==========================================
		XMFLOAT2 hitPosition{};
		XMFLOAT2 hitSize{};
		int hitTileID = 0;

		bool hitMap =
			MapCheckCollision(
				block.pos,
				block.size,
				hitPosition,
				hitSize,
				hitTileID);

		if (!hitMap)
		{
			continue;
		}

		// 落下中に地面へ接触
		if (block.velocityY < 0.0f)
		{
			// 地面の上へ位置補正
			block.pos.y =
				hitPosition.y +
				hitSize.y / 2.0f +
				block.size.y / 2.0f;

			block.velocityY = 0.0f;

			// 着地位置をマップ座標へ変換
			int mapX = 0;
			int mapY = 0;

			if (MouseToMap(
				block.pos,
				mapX,
				mapY))
			{
				// 位置が空なら再ブロック化
				if (MapChip[mapY][mapX] == 0)
				{
					MapChip[mapY][mapX] = DIRT;// 落っこちた後

					block.use = false;
					landedBlockExists = true;
				}
			}
		}
	}

	// 着地したブロックをマップへ反映
	if (landedBlockExists)
	{
		MapRebuild();
	}

	// ==================================================
	// 使用終了した落下ブロックを削除
	// ==================================================
	for (auto it = FallBlocks.begin();
		it != FallBlocks.end();)
	{
		if (!it->use)
		{
			it = FallBlocks.erase(it);
		}
		else
		{
			++it;
		}
	}
}

// 落下中ブロックの描画
void BreakCeilingDraw()
{
	for (const FALL_BLOCK& block : FallBlocks)
	{
		if (!block.use)
		{
			continue;
		}

		

		DrawSpriteAq(
			block.pos,
			block.size,
			XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
			WATER - 1, // block.tileID - 1 に後で変更
			4,
			4
		);
	}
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