/*======================================================================================//
*  ・enemy.cpp
*    エネミーの種類別の動き・状態。
*
*    作成者 佐藤  変更日 2026/12/07
*    更新者 なし  変更日 2026/00/00
*
*
//======================================================================================*/

//ほぼプレイヤーからのコピー（全体的に後ほど変更する可能性大）

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "enemy.h"
#include <optional>
#include "sprite.h"
#include "controller.h"
#include "keyboard.h"
#include "collision.h"

#include "player.h"
#include "map.h"

//確認用
#include "shader.h"


//*****************************************************************************
// グローバル変数
//*****************************************************************************
namespace
{
	//optional：値が存在するかもしれないし、しないかもしれない（ぬるぽかどうか判断する）
	Enemy* g_enemy[ENEMY_MAX]{};
	static	ID3D11ShaderResourceView* g_Texture = NULL;

	ID3D11Device* g_pDevice;
	ID3D11DeviceContext* g_pContext;
}

//*****************************************************************************
// 関数初期化
//*****************************************************************************


//*****************************************************************************
// 定数
//*****************************************************************************
static constexpr float COLLISION_MARGIN{ 0.01f };//横の当たり判定の時だけ、高さを少し小さくする量
static constexpr float BIRD_DETECTION_RANGE = 5.0f;	// プレイヤーを発見する距離
static constexpr float BIRD_ATTACK_SPEED = 5.0f;	// 突進と帰還の速度
static constexpr float BIRD_ATTACK_COOLDOWN = 3.0f;	// 突進クールタイム
static constexpr float BIRD_RETURN_DISTANCE = 0.05f;// 開始位置への到着判定に使う誤差

//*****************************************************************************
// エネミー初期化
//*****************************************************************************
void EnemyInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	// エネミー共通リソース初期化

	g_pDevice = pDevice;
	g_pContext = pContext;

	// テクスチャ読み込み
	TexMetadata		metadata;
	ScratchImage	image;
	LoadFromWICFile(L"asset\\texture\\suraimu_05.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(), image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);//読み込み失敗時にダイアログを表示
	
	// エネミー作成
	CreateEnemy(XMFLOAT2{ 4.0f, 6.0f }, CROW);
	CreateEnemy(XMFLOAT2{ -4.0f, 2.0f }, DOG);
	CreateEnemy(XMFLOAT2{ 58.0f, 5.0f }, CROW);
	CreateEnemy(XMFLOAT2{ 58.0f, -2.0f }, DOG);
}

//*****************************************************************************
// エネミー終了処理
//*****************************************************************************
void EnemyFinalize()
{
	// Enemy共通リソース解放

	for (int i = 0; i < ENEMY_MAX; i++)
	{
		if (g_enemy[i] != nullptr)
		{
			delete g_enemy[i];
			g_enemy[i] = nullptr;
		}
	}

	// テクスチャ解放
	SAFE_RELEASE(g_Texture);
}

//*****************************************************************************
// エネミー更新
//*****************************************************************************
//=====エネミー全体の更新=====
void EnemyUpdate()
{
	for (int i = 0; i < ENEMY_MAX; i++)
	{
		if (g_enemy[i] != nullptr)
		{
			g_enemy[i]->Update();
		}
	}

	if (Keyboard_IsKeyDownTrigger(KK_E))
	{
		DeleteEnemy(0);
	}
}

//=====１体ごとに使用しているか確認後更新=====
void Enemy::Update()
{
	ENEMY_TYPE enemyType = GetType();
	XMFLOAT2 enemyPosition = GetPos();
	XMFLOAT2 enemyScale = GetScale();
	float enemyDirection = GetDirection();
	XMFLOAT2 enemyVelocity = XMFLOAT2(0.0f, 0.0f);
	bool contactTrigger = GetContactTrigger();

	Player* player = GetPlayer();


	// アニメーション
	m_animTimer++;

	if (m_animTimer >= 10)// 10フレームに一回
	{
		m_animTimer = 0;

		m_animFrame++;

		switch (enemyType)
		{
		case DOG:
			if (m_animFrame >= 3)
			{
				m_animFrame = 0;
			}
				break;
		case CROW:
			if (m_animFrame >= 2)
			{
				m_animFrame = 0;
			}
				break;
		}
		
	}

	// タイプごとの動きの派生
	switch (enemyType)
	{
	case DOG:
		DogUpdate();
		break;
	case CROW:
		CrowUpdate();
		break;
	case LOOSE_WATER_MONSTER:
		break;
	}
	
	// プレイヤーとの当たり判定
	if ((enemyPosition.x - (enemyScale.x / 2) < (player->GetPos().x + (player->GetScale().x / 2))) &&
		(enemyPosition.x + (enemyScale.x / 2) > (player->GetPos().x - (player->GetScale().x / 2))) &&
		(enemyPosition.y - (enemyScale.y / 2) < (player->GetPos().y + (player->GetScale().y / 2))) &&
		(enemyPosition.y + (enemyScale.y / 2) > (player->GetPos().y - (player->GetScale().y / 2))))
	{
		SetColor(XMFLOAT4{ 1.0f, 0.0f, 0.0f, 1.0f });// 触れ続けている限り実行

		if (contactTrigger == false) // 接触したとき１回
		{
			SetColor(XMFLOAT4{ 0.0f, 0.0f, 1.0f, 1.0f });

			if ((player->GetWater() - 10.0f) > 0.0f)
			{
				player->SetWater(player->GetWater() - 10.0f);// 水分値減少
			}
			else
			{
				player->SetWater(0.0f);
			}

			SetContactTrigger(true);
		}
	}
	else
	{
		SetColor(XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });
		SetContactTrigger(false);
	}
}

//*****************************************************************************
// エネミー描画
//*****************************************************************************
//=====全体の描画=====
void EnemyDraw()
{
	for (int i = 0; i < ENEMY_MAX; i++)
	{
		if (g_enemy[i] != nullptr)
		{
			g_enemy[i]->Draw();
		}
	}
}

//=====１体ごとに使用しているか確認後描画=====
void Enemy::Draw()
{
	ENEMY_TYPE enemyType = GetType();
	XMFLOAT2 enemyScale = GetScale();
	float enemyDirection = GetDirection();

	enemyScale.x *= enemyDirection;
	enemyScale.y *= -1.0;
	

	// 敵描画
	g_pContext->PSSetShaderResources(0, 1, &g_Texture);//g_Textureを使うように設定する

	switch (enemyType)
	{
	case DOG:
		DrawSpriteEx(GetPos(), enemyScale, GetColor(), m_animFrame + 1, 4, 4);
		break;
	case CROW:
		enemyScale.x *= -1.0;
		DrawSpriteEx(GetPos(), enemyScale, GetColor(), m_animFrame + 6, 4, 4);
		break;
	}
}

//*****************************************************************************
// クリエイト等　関数
//*****************************************************************************
//=====エネミー作成=====
Enemy* CreateEnemy(XMFLOAT2 position, ENEMY_TYPE type)
{
	for (int i = 0; i < ENEMY_MAX; i++)
	{
		if (g_enemy[i] == nullptr)
		{
			g_enemy[i] = new Enemy(
				position,
				10.0f,							// とりあえず10。あとでエネミー種類ごとに派生
				type
			);

			return g_enemy[i];
		}
	}

	// 空きがない
	return nullptr;
}
/* 使うときは
CreateEnemy(XMFLOAT2(500.0f, 300.0f), DOG);　等
*/

//=====エネミーが倒されたとき=====
void DeleteEnemy(int index)
{
	if (index < 0 || index >= ENEMY_MAX)
	{
		return;
	}

	if (g_enemy[index] != nullptr)
	{
		delete g_enemy[index];
		g_enemy[index] = nullptr;
	}
}
// 使うときは　DeleteEnemy(i);　等

Enemy* const* GetEnemy()
{
	return g_enemy;
}
/*

Enemy* const* enemy = GetEnemy();

for (int i = 0; i < ENEMY_MAX; i++)
{
	if (enemy[i] != nullptr)
	{
		XMFLOAT2 pos = enemy[i]->GetPos();
	}
}		//って感じで使う

*/

//*****************************************************************************
// エネミーごとのUpdate派生
//*****************************************************************************

void Enemy::DogUpdate()
{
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


void Enemy::CrowUpdate()
{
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
		if (m_dirdAtkBeforeColldown >= 60)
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

					m_dirdAtkBeforeColldown = 0.0f;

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
			m_dirdAtkBeforeColldown++;
		}
	}
	}
}