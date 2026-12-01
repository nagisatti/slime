/*======================================================================================//
*  ・enemy.cpp
*    エネミーの種類別の動き・状態。
*
*    作成者 佐藤  変更日 2026/11/30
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
	LoadFromWICFile(L"asset\\texture\\enemi-tojyanpu.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(), image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);//読み込み失敗時にダイアログを表示
	
	// エネミー作成
	CreateEnemy(XMFLOAT2{ 1.0f, 1.0f }, DOG);
	CreateEnemy(XMFLOAT2{ -2.0f, 6.0f }, CROW);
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

		if (m_animFrame >= 3)
		{
			m_animFrame = 0;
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
	XMFLOAT2 enemyScale = GetScale();
	float enemyDirection = GetDirection();

	enemyScale.x *= enemyDirection * 2.0f;
	enemyScale.y *= -1.0 * 2.0f;
	

	// 敵描画
	g_pContext->PSSetShaderResources(0, 1, &g_Texture);//g_Textureを使うように設定する

	DrawSpriteEx(GetPos(), enemyScale, GetColor(), m_animFrame, 3, 3);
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
	float enemyDirection = GetDirection();
	XMFLOAT2 enemyVelocity = XMFLOAT2(0.0f, 0.0f);

	//Player* player = GetPlayer();


	if (enemyDirection == 1.0f)
	{
		if (enemyPosition.x <= 1.5f)
		{
			enemyVelocity.x += 0.01f;
		}
		else
		{
			enemyVelocity.x = 0.0f;
			SetDirection(-1.0f);
		}
	}
	else if (enemyDirection == -1.0f)
	{
		if (enemyPosition.x >= -4.0f)
		{
			enemyVelocity.x += -0.01f;
		}
		else
		{
			enemyVelocity.x = 0.0f;
			SetDirection(1.0f);
		}
	}

	enemyPosition.x += enemyVelocity.x;
	enemyPosition.y += enemyVelocity.y;
	SetPos(enemyPosition);
}

void Enemy::CrowUpdate()
{
	XMFLOAT2 enemyPosition = GetPos();
	XMFLOAT2 enemyScale = GetScale();
	float enemyDirection = GetDirection();
	XMFLOAT2 enemyVelocity = XMFLOAT2(0.0f, 0.0f);

	//Player* player = GetPlayer();

	m_radiusX = 3.0f;
	m_radiusY = 1.0f;
	m_speed = 0.02f;

	if (!m_ellipseInitialized)// 楕円運動の初期設定
	{
		m_ellipseCenter.x =		// 楕円運動の中心X
			enemyPosition.x - sinf(m_ellipseStartAngle) * m_radiusX;

		m_ellipseCenter.y =		// 楕円運動の中心Y
			enemyPosition.y - cosf(m_ellipseStartAngle) * m_radiusY;

		m_ellipseAngle = m_ellipseStartAngle;

		m_ellipseInitialized = true;
	}

	enemyPosition.x = m_ellipseCenter.x +sinf(m_ellipseAngle) * m_radiusX;
	enemyPosition.y = m_ellipseCenter.y + cosf(m_ellipseAngle) * m_radiusY;

	m_ellipseAngle += m_speed;

	if (GetPos().x < enemyPosition.x)
	{
		enemyDirection = 1.0f;
	}
	else if (GetPos().x > enemyPosition.x)
	{
		enemyDirection = -1.0f;
	}

	SetPos(enemyPosition);
	SetDirection(enemyDirection);
}