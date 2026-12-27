/*======================================================================================//
*  ・breakCeiling.cpp
*    壊れる天井の状態の処理
*
*    作成者 佐藤  変更日 2026/12/11
*	 変更者 大塚  変更日 2026/12/14
*
*
//======================================================================================*/
//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "breakCeiling.h"
#include "map.h"
#include "player.h"
#include "collision.h"
#include "sprite.h"
#include <cmath>

//*****************************************************************************
// 定数
//*****************************************************************************
const int BREAK_CEILING_CHECK_INTERVAL = 180;// 10フレームに1回、近くにいるか確認
const int SHAKE_CEILING_INTERVAL = 160;// 落下20フレーム前から振動
const float SHAKE_CEILING_POWER = 0.050f;// 落下ブロック振動幅
const float SHAKE_CEILING_SPEED = 1.5f;// 落下ブロック振動速度
const float BREAK_CEILING_RANGE_X = TILE_SIZE * 2.0f;// 落下ブロック落下検知横
const float BREAK_CEILING_RANGE_Y = TILE_SIZE * 4.0f;// 落下ブロック落下検知下
const float BREAK_CEILING_GRAVITY = 0.0025f;// 落下時の重力
const float BREAK_CEILING_MAX_SPEED = 0.1f;// 最大落下速度
const float BREAK_CEILING_DAMAGE = 10.0f;// プレイヤーに与えるダメージ

//*****************************************************************************
// グローバル変数
//*****************************************************************************
//落ちるブロック
std::vector<FALL_BLOCK> FallBlocks;

int breakCeilingCheckTimer = 0;// プレイヤーを調べる間隔タイマー
float shakeCeiling = 0.0f;
//プレイヤー感知範囲
//左マイナス　右プラス
//上マイナス　下プラス
XMFLOAT4 ceilngSensingRange = { -BREAK_CEILING_RANGE_X, BREAK_CEILING_RANGE_X,	//横方向
								0.0f, BREAK_CEILING_RANGE_Y };

//*****************************************************************************
// 壊れる天井の初期化
//*****************************************************************************
void BreakCeilingInitialize()
{
	// 落下ブロック初期化
	FallBlocks.clear();
	breakCeilingCheckTimer = 0;


}

//*****************************************************************************
// 壊れる天井の更新
//*****************************************************************************
void BreakCeilingUpdate()
{
	Player* player = GetPlayer();

	// プレイヤーが存在しない場合
	if (player == nullptr)
	{
		return;
	}

	XMFLOAT2 playerPosition = player->GetPos();

	XMFLOAT2 playerSize = player->GetSize();

	// ==================================================
	// 一定間隔でプレイヤーが近くにいるか確認
	// ==================================================
	breakCeilingCheckTimer++;

	if (breakCeilingCheckTimer >= BREAK_CEILING_CHECK_INTERVAL)
	{
		breakCeilingCheckTimer = 0;

		bool mapChanged = false;

		const int width = MapGetWidth();
		const int height = MapGetHeight();

		for (int y = 0; y < height; y++)
		{
			for (int x = 0; x < width; x++)
			{
				// 脆い天井以外は無視
				if (MapGetTile(x, y) != BREAK_CEILING) continue;

				// マップ座標からワールド座標へ変換
				XMFLOAT2 blockPosition = MapToWorld(x, y);
				
				/*XMFLOAT2 blockPosition
				{
					startPos.x + x * TILE_SIZE,
					startPos.y - y * TILE_SIZE
				};*/

				// プレイヤー感知
				if (PlayerSensing(playerPosition, playerSize, blockPosition, XMFLOAT2{ TILE_SIZE, TILE_SIZE }) != 4) continue;

				//PlayerSensing(GetPlayer()->GetPos(), blockPosition);// <-これ？
				// ==========================================
				// 落下ブロックを作成
				// ==========================================
				FALL_BLOCK newBlock{};

				newBlock.pos = blockPosition;

				newBlock.size = XMFLOAT2(TILE_SIZE, TILE_SIZE);

				newBlock.velocityY = 0.0f;

				newBlock.tileID = MapGetTile(x, y);

				newBlock.use = true;
				newBlock.contactTrigger = false;

				FallBlocks.push_back(newBlock);

				// 通常マップから一時的に消す
				MapSetTile(x, y, 0);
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
		if (!block.use)	continue;

		// ==========================================
		// 重力
		// ==========================================
		block.velocityY -= BREAK_CEILING_GRAVITY;

		if (block.velocityY < -BREAK_CEILING_MAX_SPEED)
		{
			block.velocityY = -BREAK_CEILING_MAX_SPEED;
		}

		// ==========================================
		// Y方向へ移動
		// ==========================================
		block.pos.y += block.velocityY;

		// ==========================================
		// ブロック側からプレイヤーとの接触判定
		// ==========================================
		bool hitPlayer =
			CheckBoxCollider(
				block.pos,
				playerPosition,
				block.size,
				playerSize);

		if (hitPlayer)
		{
			// 落下中かつ接触した瞬間だけダメージ
			if (block.velocityY < 0.0f && !block.contactTrigger)
			{

				PlayerTakeDamage(BREAK_CEILING_DAMAGE);
				/*float nextWater =
					player->GetWater() -
					BREAK_CEILING_DAMAGE;

				if (nextWater > 0.0f)
				{
					player->SetWater(nextWater);
				}
				else
				{
					player->SetWater(0.0f);
				}*/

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
				if (MapGetTile(mapX, mapY) == 0)
				{
					if (MapSetTile(mapX, mapY, DIRT))
					{
						block.use = false;
						landedBlockExists = true;
					}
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

//*****************************************************************************
// 壊れる天井の描画
//*****************************************************************************
void BreakCeilingDraw(ID3D11ShaderResourceView* texture)
{
	// テクスチャ設定
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);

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

//*****************************************************************************
// 壊れる天井の終了処理
//*****************************************************************************
void BreakCeilingFinalize()
{
	FallBlocks.clear();
}

//*****************************************************************************
// 下予告の揺れによるX方向のずれを返す
//*****************************************************************************
float BreakCeilingGetShakeOffset()
{
	if (breakCeilingCheckTimer < SHAKE_CEILING_INTERVAL) return 0.0f;
	
	const float shakeTime = static_cast<float>(breakCeilingCheckTimer - SHAKE_CEILING_INTERVAL);

	return std::sin(shakeTime * SHAKE_CEILING_SPEED) * SHAKE_CEILING_POWER;
}

//*****************************************************************************
// 対象オブジェクトの判定内にプレイヤが入ったかどうか
//*****************************************************************************
int PlayerSensing(XMFLOAT2 playerPos, XMFLOAT2 playerSize, XMFLOAT2 blockPos, XMFLOAT2 blockSize)
{
	// プレイヤーの範囲
	float playerLeft = playerPos.x - playerSize.x / 2.0f;
	float playerRight = playerPos.x + playerSize.x / 2.0f;
	float playerTop = playerPos.y + playerSize.y / 2.0f;
	float playerBottom = playerPos.y - playerSize.y / 2.0f;
	// ブロックの範囲
	float blockLeft = blockPos.x - blockSize.x / 2.0f;
	float blockRight = blockPos.x + blockSize.x / 2.0f;
	float blockTop = blockPos.y + blockSize.y / 2.0f;
	float blockBottom = blockPos.y - blockSize.y / 2.0f;
	// 左右の判定
	bool left = playerRight < blockLeft;
	bool right = playerLeft > blockRight;

	// 上下の判定
	bool up = playerBottom > blockTop;
	bool down = playerTop < blockBottom;

	// 斜め方向
	if (left && up)    return 5; // 左上
	if (right && up)   return 6; // 右上
	if (left && down)  return 7; // 左下
	if (right && down) return 8; // 右下
	// 左右
	if (left)  return 1;
	if (right) return 2;
	// 上下
	if (up)   return 3;
	if (down) return 4;
	// どの方向にも該当しない = 重なっている
	return 9;
}




