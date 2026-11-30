/*======================================================================================//
*  ・mapヘッダ
*    マップの状態を表す型と、初期化・更新に使う関数を宣言する。
*
*    作成者 アキ  変更日 2026/11/23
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
#define		TILE_SIZE		(1.5f)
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

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
void MapInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void MapFinalize();
void MapUpdate();
void MapDraw();

void SetTile(float x, float y, float w, float h, int txt);

bool LoadMapCSV(const char* filename);

TILE* GetTile(void);

#endif // !MAP_H#pragma once
