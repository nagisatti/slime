/*======================================================================================//
*  ・mapヘッダ
*    マップの状態を表す型と、初期化・更新に使う関数を宣言する。
*
*    作成者 アキ  変更日 2026/11/23
*			佐藤  変更日 2026/12/16
*           大塚  変更日 2026/12/27
*
//======================================================================================*/
#ifndef MAP_H
#define MAP_H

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

using namespace DirectX;

//*****************************************************************************
// 定数
//*****************************************************************************

//#define		MAP_X			(30)
//#define		MAP_Y			(11)
#define		TILE_SIZE		(1.25f)
#define		TEXTURE_SIZE	(0.25f)

enum TILESET
{
	GRASS = 1,
	DIRT,
	STONE,
	WATER,
	BREAK_CEILING,
	POISON = 9,
	FALLING_FLOOR,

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

	XMFLOAT2 GetPos() { return pos; }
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
	const XMFLOAT2& pos,
	const XMFLOAT2& size,
	XMFLOAT2& hitPos,
	XMFLOAT2& hitSize,
	int& hitTileID);
int GetTileType(const XMFLOAT2& pos, const XMFLOAT2& size);

XMFLOAT2 MapToWorld(int x, int y);

void SetTile(int x, int y, int tileID);
void MapReload();
void MapRebuild();
bool MouseToMap(const XMFLOAT2& worldPos, int& mx, int& my);


void AddRow();
void AddColumn();
void RemoveRow();
void RemoveColumn();

bool MapSaveCSV(const char* filename);
bool LoadMapCSV(const char* filename);

bool MapCheckTileCollision(const XMFLOAT2& pos, const XMFLOAT2& size,XMFLOAT2& hitPos, XMFLOAT2& hitSize, int& hitTileID);

int  MapGetTile(int x, int y);
bool MapSetTile(int x, int y, int tileID);
int MapGetWidth();
int MapGetHeight();

const std::vector<TILE>& GetTiles();

#endif // !MAP_H#pragma once
