/*======================================================================================//
*  ・movingRock.cpp
*     動くブロックの処理
*
*    作成者 菅原  変更日 2026/12/13
*    変更者 大塚　変更日 2026/12/14
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "direct3d.h"
#include "shader.h"
#include "collision.h"
#include "sprite.h"
#include "camera2d.h"
#include "map.h"
#include "movingRock.h"
#include "player.h"

//*****************************************************************************
// 定数
//*****************************************************************************
static	ID3D11Device* g_pDevice = NULL;
static	ID3D11DeviceContext* g_pContext = NULL;
static	ID3D11ShaderResourceView* g_Texture;

static constexpr float MOVING_ROCK_COLLISION_SCALE = 1.0f;
// 岩の下側をどれだけ当たり判定から外すか。値を大きくすると下側がすり抜けやすくなる。
static constexpr float MOVING_ROCK_BOTTOM_COLLISION_INSET = 0.5f;

//*****************************************************************************
// グローバル変数
//*****************************************************************************
static std::vector<MOVING_ROCK> movingRocks;

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
void GetMovingRockCollisionBox(const MOVING_ROCK& rock, XMFLOAT2& collisionPos, XMFLOAT2& collisionSize);

//*****************************************************************************
// 動く岩の初期化
//*****************************************************************************
void MovingRockInitalize()
{
	movingRocks.clear();
	movingRocks.push_back({MapToWorld(4, 2),XMFLOAT2{ TILE_SIZE, TILE_SIZE }});
}

bool MovingRockIsOnTopOf(const XMFLOAT2& pos, const XMFLOAT2& size)
{
	for (const MOVING_ROCK& rock : movingRocks)
	{
		XMFLOAT2 collisionPos{};
		XMFLOAT2 collisionSize{};
		GetMovingRockCollisionBox(rock, collisionPos, collisionSize);

		const float floorTop = pos.y + size.y * 0.5f;
		const float rockBottom = collisionPos.y - collisionSize.y * 0.5f;
		if (rockBottom >= floorTop - 0.1f && rockBottom <= floorTop + 0.1f &&
			std::abs(collisionPos.x - pos.x) < (collisionSize.x + size.x) * 0.5f)
		{
			return true;
		}
	}

	return false;
}

//*****************************************************************************
// 動く岩の終了処理
//*****************************************************************************
void MovingRockFinalize()
{
	movingRocks.clear();
}

//*****************************************************************************
// 動く岩の更新処理
//*****************************************************************************
void MovingRockUpdate()
{
	Player* player = GetPlayer();
	if (player == nullptr || player->GetState() != Player::WATERMOVE ||	player->GetCurLength() <= 0.0f) return;

	const XMFLOAT2 stretchStart = player->GetStretchStart();
	const XMFLOAT2 stretchTip = player->GetStretchTip();
	const XMFLOAT2 playerSize = player->GetSize();
	const XMFLOAT2 collisionCenter{(stretchStart.x + stretchTip.x) * 0.5f,(stretchStart.y + stretchTip.y) * 0.5f};
	const XMFLOAT2 collisionSize{std::abs(stretchTip.x - stretchStart.x) + playerSize.x,std::abs(stretchTip.y - stretchStart.y) + playerSize.y};
	const XMFLOAT2 pushDirection = player->GetStretchDirection();

	for (MOVING_ROCK& rock : movingRocks)
	{
		XMFLOAT2 rockCollisionPos{};
		XMFLOAT2 rockCollisionSize{};
		GetMovingRockCollisionBox(rock, rockCollisionPos, rockCollisionSize);

		if (!CheckBoxCollider(collisionCenter, rockCollisionPos, collisionSize, rockCollisionSize))
		{
			continue;
		}

		const XMFLOAT2 nextPosition{
			rock.pos.x + pushDirection.x * 0.08f,
			rock.pos.y + pushDirection.y * 0.08f
		};
		XMFLOAT2 hitPos{};
		XMFLOAT2 hitSize{};
		int hitTileID = 0;

		if (!MapCheckTileCollision(nextPosition, rockCollisionSize, hitPos, hitSize, hitTileID))
		{
			rock.pos = nextPosition;
		}
	}
}

//*****************************************************************************
// 動く岩の描画処理
//*****************************************************************************
void MovingRockDraw(ID3D11ShaderResourceView* texture)
{
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);

	for (const MOVING_ROCK& rock : movingRocks)
	{
		DrawSpriteAq(
			rock.pos, rock.size,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f },
			STONE - 1, 4, 4
		);
	}
}

bool MovingRockCheckCollision(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize)
{
	for (const MOVING_ROCK& rock : movingRocks)
	{
		XMFLOAT2 collisionPos{};
		XMFLOAT2 collisionSize{};

		GetMovingRockCollisionBox(rock, collisionPos, collisionSize);

		if (CheckBoxCollider(pos, collisionPos, size, collisionSize))
		{
			hitPos = collisionPos;
			hitSize = collisionSize;
			return true;
		}
	}

	return false;
}

static void GetMovingRockCollisionBox(const MOVING_ROCK& rock, XMFLOAT2& collisionPos, XMFLOAT2& collisionSize)
{
	collisionSize = XMFLOAT2{
		rock.size.x * MOVING_ROCK_COLLISION_SCALE,
		(std::max)(0.01f, rock.size.y * MOVING_ROCK_COLLISION_SCALE - MOVING_ROCK_BOTTOM_COLLISION_INSET)
	};

	// 上端を維持したまま、下端だけを上へ移動する。
	collisionPos = XMFLOAT2{
		rock.pos.x,
		rock.pos.y + MOVING_ROCK_BOTTOM_COLLISION_INSET * 0.5f
	};
}