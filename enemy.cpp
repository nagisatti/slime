/*======================================================================================//
*  ・enemy.cpp
*    エネミーの種類別の動き・状態。
*
*    作成者 佐藤  変更日 2026/12/07
*    更新者 アキ  変更日 2026/12/11
*    更新者 大塚  変更日 2026/12/14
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
#include "dog.h"
#include "crow.h"
#include "mole.h"
#include "bat.h"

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
	CreateEnemy(XMFLOAT2{ 8.0f, -0.5f }, MOLE);
	CreateEnemy(XMFLOAT2{ 10.0f, 3.0f }, BAT);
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

			if (g_enemy[i]->ConfirmDelete())
			{
				DeleteEnemy(i);
			}
		}
	}


	if (Keyboard_IsKeyDownTrigger(KK_E))
	{
		DeleteEnemy(0);
	}


}

//*****************************************************************************
// エネミー描画
//*****************************************************************************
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

//*****************************************************************************
// クリエイト等　関数
//*****************************************************************************
//=====エネミー作成=====
Enemy* CreateEnemy(XMFLOAT2 position, ENEMY_TYPE type)
{
	for (int i = 0; i < ENEMY_MAX; i++)
	{
		if (g_enemy[i] != nullptr)
		{
			continue;
		}
		Enemy* enemy = nullptr;
		switch (type)
		{
		case DOG:
			enemy = new Dog(position, 10.0f);
			break;
		case CROW:
			enemy = new Crow(position, 10.0f);
			break;
		case MOLE:
			enemy = new Mole(position, 10.0f);
			break;
		case BAT:
			enemy = new Bat(position, 10.0f);
			break;
		default:
			return nullptr;
		}

		g_enemy[i]=enemy;
		
		return enemy;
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

	delete g_enemy[index];
	g_enemy[index] = nullptr;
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

ID3D11ShaderResourceView* EnemyGetTexture()
{
	return g_Texture;
}
//*****************************************************************************
// エネミーごとのUpdate派生
//*****************************************************************************
void Enemy::Update()
{
	UpdateBehavior();
	UpdateCollision();
}

// プレイヤーとの当たり判定
void Enemy::UpdateCollision()
{
	Player* player = GetPlayer();
	if (!player)return;

	XMFLOAT2 enemyPosition = GetPos();
	XMFLOAT2 enemyScale = GetScale();

	if (GetType() == MOLE)
	{
		Mole* mole = dynamic_cast<Mole*>(this);

		if (mole != nullptr)
		{
			enemyPosition.y -= mole->GetBuriedDepth();
		}
	}

	//bool collision = ((enemyPosition.x - (enemyScale.x / 2) < (player->GetPos().x + (player->GetScale().x / 2))) &&
	//	(enemyPosition.x + (enemyScale.x / 2) > (player->GetPos().x - (player->GetScale().x / 2))) &&
	//	(enemyPosition.y - (enemyScale.y / 2) < (player->GetPos().y + (player->GetScale().y / 2))) &&
	//	(enemyPosition.y + (enemyScale.y / 2) > (player->GetPos().y - (player->GetScale().y / 2))));

	bool collision = CheckBoxCollider(
		enemyPosition,
		player->GetPos(),
		enemyScale,
		player->GetSize()
	);

	if (collision)
	{
		SetColor(XMFLOAT4{ 1.0f, 0.0f, 0.0f, 1.0f });

		PlayerTakeDamage(10.0f);
	}
	else
	{
		SetColor(XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });
	}
}



