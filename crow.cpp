#include "crow.h"
#include "collision.h"
#include "map.h"
#include "player.h"
#include "sprite.h"

static constexpr float COLLISION_MARGIN{ 0.01f };//横の当たり判定の時だけ、高さを少し小さくする量
static constexpr float BIRD_DETECTION_RANGE = 5.0f;	// プレイヤーを発見する距離
static constexpr float BIRD_ATTACK_SPEED = 5.0f;	// 突進と帰還の速度
static constexpr float BIRD_ATTACK_COOLDOWN = 3.0f;	// 突進クールタイム
static constexpr float BIRD_RETURN_DISTANCE = 0.05f;// 開始位置への到着判定に使う誤差

void Crow::UpdateBehavior()
{

	m_animTimer++;

	if (m_animTimer >= 10)
	{
		m_animTimer = 0;
		m_animFrame++;

		if (m_animFrame >= 2)
		{
			m_animFrame = 0;
		}
	}



	Player* player = GetPlayer();

	if (player == nullptr)
	{
		return;
	}

	XMFLOAT2 enemyPosition = GetPos();

	switch (GetState())
	{
	case IDLE:
	{
		const float radiusX = m_radiusX;
		const float radiusY = m_radiusY;
		const float speed = m_speed;

		// ==============================
		// 楕円移動の初期設定
		// ==============================

		if (!m_ellipseInitialized)
		{
			m_ellipseCenter.x = enemyPosition.x - sinf(m_ellipseStartAngle) * radiusX;

			m_ellipseCenter.y = enemyPosition.y - cosf(m_ellipseStartAngle) * radiusY;

			m_ellipseAngle = m_ellipseStartAngle;

			m_ellipseInitialized = true;
		}


		// ==============================
		// 楕円移動
		// ==============================

		XMFLOAT2 previousPosition = enemyPosition;

		enemyPosition.x = m_ellipseCenter.x + sinf(m_ellipseAngle) * radiusX;

		enemyPosition.y = m_ellipseCenter.y + cosf(m_ellipseAngle) * radiusY;

		m_ellipseAngle += speed;

		SetPos(enemyPosition);


		// ==============================
		// 向き
		// ==============================

		if (previousPosition.x < enemyPosition.x)
		{
			SetDirection(1.0f);
		}
		else if (previousPosition.x > enemyPosition.x)
		{
			SetDirection(-1.0f);
		}


		// ==============================
		// クールタイム
		// ==============================

		if (m_birdAttackCooldown > 0.0f)
		{
			m_birdAttackCooldown -= FRAME_TIME;

			if (m_birdAttackCooldown < 0.0f)
			{
				m_birdAttackCooldown = 0.0f;
			}
		}


		// ==============================
		// プレイヤー検知
		// ==============================

		if (m_birdAttackCooldown <= 0.0f)
		{
			XMFLOAT2 playerPosition = player->GetPos();

			float distanceX = playerPosition.x - enemyPosition.x;

			float distanceY = playerPosition.y - enemyPosition.y;

			float distance = sqrtf(
				distanceX * distanceX +
				distanceY * distanceY
			);

			if (distance <= BIRD_DETECTION_RANGE)
			{
				m_birdAttackStartPos = enemyPosition;
				m_birdAttackTargetPos = playerPosition;

				m_birdReturning = false;

				SetState(MOVE);
			}
		}

		break;
	}


	case MOVE:
	{
		if (m_birdAtkBeforeCooldown >= 60)
		{

			// ==============================
			// 目的地決定
			// ==============================

			XMFLOAT2 destination;

			if (!m_birdReturning)
			{
				destination = m_birdAttackTargetPos;
			}
			else
			{
				destination = m_birdAttackStartPos;
			}


			// ==============================
			// 目的地への距離
			// ==============================

			float distanceX = destination.x - enemyPosition.x;

			float distanceY = destination.y - enemyPosition.y;

			float distance = sqrtf(
				distanceX * distanceX +
				distanceY * distanceY);


			// ==============================
			// 目的地に到着
			// ==============================

			if (distance <= BIRD_RETURN_DISTANCE)
			{
				// 突進先に到着した
				if (!m_birdReturning)
				{
					m_birdReturning = true;
				}

				// 突進開始地点に戻った
				else
				{
					SetPos(m_birdAttackStartPos);

					m_birdReturning = false;

					m_birdAttackCooldown = BIRD_ATTACK_COOLDOWN;

					m_birdAtkBeforeCooldown = 0.0f;

					SetState(IDLE);
				}

				break;
			}


			// ==============================
			// 目的地への方向
			// ==============================

			XMFLOAT2 moveDirection
			{
				distanceX / distance,
				distanceY / distance
			};


			// ==============================
			// 次の位置
			// ==============================

			XMFLOAT2 nextPosition
			{
				enemyPosition.x +
				moveDirection.x *
				BIRD_ATTACK_SPEED *
				FRAME_TIME,

				enemyPosition.y +
				moveDirection.y *
				BIRD_ATTACK_SPEED *
				FRAME_TIME
			};


			// ==============================
			// 突進中の当たり判定
			// ==============================


			if (!m_birdReturning)
			{
				XMFLOAT2 hitPosition{};
				XMFLOAT2 hitSize{};
				int hitTileID = 0;

				bool hitBody = HitTestBody(
					nextPosition, GetScale(),
					hitPosition, hitSize
				);

				bool hitMap = MapCheckCollision(
					nextPosition,
					GetScale(),
					hitPosition,
					hitSize,
					hitTileID
				);

				if (hitMap || hitBody)
				{
					// 突進を中断して帰還状態へ
					m_birdReturning = true;

					break;
				}
			}


			// ==============================
			// 向き
			// ==============================

			if (moveDirection.x > 0.0f)
			{
				SetDirection(1.0f);
			}
			else if (moveDirection.x < 0.0f)
			{
				SetDirection(-1.0f);
			}


			// ==============================
			// 移動
			// ==============================

			SetPos(nextPosition);

			break;
		}
		else
		{
			m_birdAtkBeforeCooldown++;
		}
	}
	}
}



void Crow::Draw()
{
	ID3D11ShaderResourceView* texture = EnemyGetTexture();
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);

	XMFLOAT2 scale = GetScale();

	scale.x *= -(GetDirection());
	scale.y *= -1.0;



	DrawSpriteEx(
		GetPos(),
		scale,
		GetColor(),
		m_animFrame + 6,
		4,
		4);
}