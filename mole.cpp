#include "mole.h"
#include "collision.h"
#include "map.h"
#include "sprite.h"
#include "player.h"

//*****************************************************************************
// 定数
//*****************************************************************************
static constexpr float COLLISION_MARGIN{ 0.01f };//横の当たり判定の時だけ、高さを少し小さくする量


static constexpr float MOLE_SENSING_RANGE = 3.0f;
static constexpr float MOLE_SENSING_HEIGHT = 1.0f;

static constexpr float MOLE_EMERGE_SPEED = 0.5f;

static constexpr float MOLE_ATTACK_SPEED = 7.5f;
static constexpr float MOLE_ATTACK_DISTANCE = 6.0f;

static constexpr float MOLE_COOLDOWN_TIME = 2.0f;

static constexpr float MOLE_TURN_WAIT = 2.0f;
static constexpr float MOLE_GROUND_CHECK_DISTANCE = 0.3f;


void Mole::UpdateBehavior()
{
	m_animTimer++;

	if (m_animTimer >= 10)
	{
		m_animTimer = 0;
		m_animFrame++;

		if (m_animFrame >= 3)
		{
			m_animFrame = 0;
		}
	}

	Player* player = GetPlayer();
	XMFLOAT2 enemyPosition = GetPos();
	XMFLOAT2 enemyScale = GetScale();
	XMFLOAT2 enemyVelocity = GetVelocity();
	float enemyDirection = GetDirection();

	//Player* player = GetPlayer();

	float moveSpeed = 0.0f;

	XMFLOAT2 hitPosition{};
	XMFLOAT2 hitSize{};
	int hitTileID = 0;



	// 左右移動速度
	switch (m_moleState)
	{
	case BURIED:
	{
		if (m_turnWaiting)
		{
			moveSpeed = 0.0f;

			m_turnTimer -= FRAME_TIME;

			if (m_turnTimer <= 0.0f)
			{
				m_turnTimer = 0.0f;
				m_turnWaiting = false;

				enemyDirection *= -1.0f;
			}

			break;
		}

		moveSpeed = ENEMY_MOLE_SPEED;

		if (player != nullptr)
		{
			XMFLOAT2 playerPosition = player->GetPos();

			float distanceX =
				playerPosition.x - enemyPosition.x;

			float distanceY =
				playerPosition.y - enemyPosition.y;

			if (distanceX * enemyDirection > 0.0f &&
				distanceX * enemyDirection <= MOLE_SENSING_RANGE &&
				fabsf(distanceY) <= MOLE_SENSING_HEIGHT)
			{
				m_moleState = EMERGING;
			}
		}

		break;
	}
	case EMERGING:
	{
		m_buriedDepth -= MOLE_EMERGE_SPEED * FRAME_TIME;

		if (m_buriedDepth <= 0.0f)
		{
			m_buriedDepth = 0.0f;

			m_attackStartX = enemyPosition.x;
			m_attackDirection = enemyDirection;

			m_moleState = ATTACK;
		}

		break;
	}
	case ATTACK:
	{
		moveSpeed = MOLE_ATTACK_SPEED;

		if (fabsf(enemyPosition.x - m_attackStartX)
			>= MOLE_ATTACK_DISTANCE)
		{
			moveSpeed = 0.0f;

			m_attackCooldown = MOLE_COOLDOWN_TIME;
			m_moleState = COOLDOWN;
		}

		break;
	}
	case COOLDOWN:
	{
		if (m_buriedDepth < 0.5f)
		{
			m_buriedDepth += MOLE_EMERGE_SPEED * FRAME_TIME;

			if (m_buriedDepth > 0.5f)
			{
				m_buriedDepth = 0.5f;
			}
		}

		m_attackCooldown -= FRAME_TIME;

		if (m_attackCooldown <= 0.0f &&
			m_buriedDepth >= 0.5f)
		{
			m_attackCooldown = 0.0f;
			m_moleState = BURIED;
		}

		break;
	}
	}

	if (m_moleState == ATTACK)
	{
		enemyVelocity.x = moveSpeed * m_attackDirection;
	}
	else
	{
		//崖判定
		if (m_moleState == BURIED && !m_turnWaiting)
		{
			XMFLOAT2 checkPos = enemyPosition;

			checkPos.x +=
				enemyDirection *
				(GetScale().x / 2.0f + MOLE_GROUND_CHECK_DISTANCE);

			checkPos.y -=
				GetScale().y / 2.0f + 0.1f;

			XMFLOAT2 checkScale{ 0.1f, 0.1f };

			XMFLOAT2 hitPosition{};
			XMFLOAT2 hitSize{};
			int hitTileID = 0;

			bool hasGround = MapCheckCollision(
				checkPos,
				checkScale,
				hitPosition,
				hitSize,
				hitTileID
			);

			if (!hasGround)
			{
				m_turnWaiting = true;
				m_turnTimer = MOLE_TURN_WAIT;

				moveSpeed = 0.0f;
			}
		}

		enemyVelocity.x = moveSpeed * enemyDirection;
	}
	// 重力
	enemyVelocity.y -= GRAVITY * FRAME_TIME;


	// ---X方向の移動と壁判定---
	enemyPosition.x += enemyVelocity.x * FRAME_TIME;
	// スケール（補正）
	XMFLOAT2 collisionScaleX{ enemyScale.x, enemyScale.y - COLLISION_MARGIN };

	if (MapCheckCollision(
		enemyPosition,
		collisionScaleX,
		hitPosition,
		hitSize,
		hitTileID)
		|| HitTestBody(
			enemyPosition,
			enemyScale,
			hitPosition,
			hitSize))
	{
		if (enemyVelocity.x > 0.0f)
		{
			enemyPosition.x =
				hitPosition.x
				- hitSize.x / 2.0f
				- enemyScale.x / 2.0f;

		}
		else if (enemyVelocity.x < 0.0f)
		{
			enemyPosition.x =
				hitPosition.x
				+ hitSize.x / 2.0f
				+ enemyScale.x / 2.0f;

		}

		if (m_moleState == ATTACK)
		{
			m_attackCooldown = MOLE_COOLDOWN_TIME;
			m_moleState = COOLDOWN;
		}
		else if (m_moleState == BURIED)
		{
			if (!m_turnWaiting)
			{
				m_turnWaiting = true;
				m_turnTimer = MOLE_TURN_WAIT;
			}
		}
		else
		{
			if (enemyVelocity.x > 0.0f)
			{
				enemyDirection = -1.0f;
			}
			else if (enemyVelocity.x < 0.0f)
			{
				enemyDirection = 1.0f;
			}
		}

		enemyVelocity.x = 0.0f;
	}

	// ---Y方向の移動と床・天井判定---
	enemyPosition.y += enemyVelocity.y * FRAME_TIME;

	bool isGrounded = false;

	if (MapCheckCollision(
		enemyPosition,
		enemyScale,
		hitPosition,
		hitSize,
		hitTileID) ||
		HitTestBody(
			enemyPosition,
			collisionScaleX,
			hitPosition,
			hitSize))
	{
		// 落下中に床へ衝突
		if (enemyVelocity.y < 0.0f)
		{
			enemyPosition.y =
				hitPosition.y
				+ hitSize.y / 2.0f
				+ enemyScale.y / 2.0f;

			isGrounded = true;
		}
		// 上昇中に天井へ衝突
		else if (enemyVelocity.y > 0.0f)
		{
			enemyPosition.y =
				hitPosition.y
				- hitSize.y / 2.0f
				- enemyScale.y / 2.0f;
		}

		enemyVelocity.y = 0.0f;
	}

	SetPos(enemyPosition);
	SetVelocity(enemyVelocity);
	SetDirection(enemyDirection);
	SetIsGround(isGrounded);
}




void Mole::Draw()
{
	ID3D11ShaderResourceView* texture = EnemyGetTexture();
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);

	XMFLOAT2 pos = GetPos();
	XMFLOAT2 scale = GetScale();
	pos.y -= m_buriedDepth;
	scale.x *= GetDirection();
	scale.y *= -1.0;

	DrawSpriteEx(
		pos,
		scale,
		GetColor(),
		m_animFrame + 1,
		4, 4);
}