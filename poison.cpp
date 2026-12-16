/*======================================================================================//
*  ・poison.cpp
*    毒の処理
*
*    作成者 佐藤  変更日 2026/12/16
*	 変更者	なし  変更日 2026/00/00
*
*
//======================================================================================*/
//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "poison.h"
#include "map.h"
#include "player.h"
#include "collision.h"
#include "sprite.h"
#include <cmath>

#include "breakCeiling.h"

//*****************************************************************************
// 対象オブジェクトの判定内にプレイヤが入ったかどうか
//*****************************************************************************
bool PoisonCheckCollision(XMFLOAT2 playerPos, XMFLOAT2 playerSize, XMFLOAT2 blockPos, XMFLOAT2 blockSize)
{
	if (PlayerSensing(playerPos, playerSize, blockPos, blockSize) == 9)
	{
		return true;// ブロックに重なっている場合　trueを返す
	}
	else
	{
		return false;
	}
}

//*****************************************************************************
// Update
//*****************************************************************************
void PoisonUpdate()
{
	Player* player = GetPlayer();

	const int width = MapGetWidth();
	const int height = MapGetHeight();

	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			// 毒以外は無視
			if (MapGetTile(x, y) != POISON) continue;

			// マップ座標からワールド座標へ変換
			XMFLOAT2 blockPosition = MapToWorld(x, y);

			if (PoisonCheckCollision(player->GetPos(), player->GetSize(), blockPosition, XMFLOAT2{ TILE_SIZE, TILE_SIZE * 0.8f}))
			{
				player->SetPoisonCount(4);		// 毒ダメージ三回
				player->SetPoisonDamage(5.0f);	// 毒ダメージ５ダメ
				player->SetPoisonTimer(0.0f);
			}
		}
	}
}
