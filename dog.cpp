#include "dog.h"
#include "collision.h"
#include "map.h"
#include "sprite.h"
#include "player.h"


static constexpr float COLLISION_MARGIN{ 0.01f };//横の当たり判定の時だけ、高さを少し小さくする量


void Dog::UpdateBehavior()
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


	XMFLOAT2 enemyPosition = GetPos();
	XMFLOAT2 enemyScale = GetScale();
	XMFLOAT2 enemyVelocity = GetVelocity();
	float enemyDirection = GetDirection();

	//Player* player = GetPlayer();

	const float moveSpeed = 1.0f;

	XMFLOAT2 hitPosition{};
	XMFLOAT2 hitSize{};
	int hitTileID = 0;


	// 左右移動速度
	enemyVelocity.x = moveSpeed * enemyDirection;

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

			enemyDirection = -1.0f;
		}
		else if (enemyVelocity.x < 0.0f)
		{
			enemyPosition.x =
				hitPosition.x
				+ hitSize.x / 2.0f
				+ enemyScale.x / 2.0f;

			enemyDirection = 1.0f;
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
		hitTileID)
		|| HitTestBody(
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




void Dog::Draw()
{
	ID3D11ShaderResourceView* texture = EnemyGetTexture();
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);

	XMFLOAT2 scale = GetScale();

	scale.x *= GetDirection();
	scale.y *= -1.0;



	DrawSpriteEx(
		GetPos(),
		scale,
		GetColor(),
		m_animFrame + 1,
		4,
		4);
}

