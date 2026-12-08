/*======================================================================================//
*  ・mapヘッダ
*    マップの状態を表す型と、初期化・更新に使う関数を宣言する。
*
*    作成者 アキ  変更日 2026/11/23
*			アキ  変更日 2026/12/03
*
*
//======================================================================================*/
#ifndef MAP_H
#define MAP_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************


//*****************************************************************************
// 定数
//*****************************************************************************

//#define		MAP_X			(30)
//#define		MAP_Y			(11)
#define		TILE_SIZE		(1.25f)
#define		TEXTURE_SIZE	(0.25f)

extern std::vector<std::vector<int>> MapChip;

extern int MapWidth;
extern int MapHeight;

enum TILESET
{
	GRASS = 1,
	DIRT,
	STONE,
	WATER,
	BREAK_CEILING,


	GOAL,
	TILE_MAX
};

//*****************************************************************************
// クラス
//*****************************************************************************

class TILE
{
public:
	XMFLOAT2 pos;	// 表示座標
	XMFLOAT2 size;  // 
	bool use;
	XMFLOAT4 col;
	int txt;

};

class FALL_BLOCK
{
public:
	XMFLOAT2 pos;
	XMFLOAT2 size;
	float velocityY;
	int tileID;
	bool use;
	bool damage;
	bool contactTrigger;
};

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
void MapInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void MapFinalize();
void MapUpdate();
void MapDraw();

bool TileIsSolid(int tileID);
bool MapCheckCollision(	
	const DirectX::XMFLOAT2& pos,
	const DirectX::XMFLOAT2& size,
	DirectX::XMFLOAT2& hitPos,
	DirectX::XMFLOAT2& hitSize,
	int& hitTileID);
int GetTileType(const DirectX::XMFLOAT2& pos, const DirectX::XMFLOAT2& size);

void SetTile(int x, int y, int tileID);
void MapReload();
void MapRebuild();
bool MouseToMap(const XMFLOAT2& worldPos, int& mx, int& my);
bool MapEditor();

void AddRow();
void AddColumn();
void RemoveRow();
void RemoveColumn();

bool MapSaveCSV(const char* filename);
bool LoadMapCSV(const char* filename);

const std::vector<TILE>& GetTiles();


void BreakCeilingUpdate();
void BreakCeilingDraw();

bool CheckFallBlockDamage(
	const DirectX::XMFLOAT2& playerPos,
	const DirectX::XMFLOAT2& playerSize);

#endif // !MAP_H#pragma once
