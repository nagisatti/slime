/*======================================================================================//
*  ・item.cpp
*    アイテムの種類別の動き・状態。
*
*    作成者 佐藤  変更日 2026/11/29
*    更新者 なし  変更日 2026/00/00
*
*
//======================================================================================*/

//ほぼプレイヤーからのコピー（全体的に後ほど変更する可能性大）

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "item.h"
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
	Item* g_item[ITEM_MAX]{};
	static	ID3D11ShaderResourceView* g_Texture = NULL;

	ID3D11Device* g_pDevice;
	ID3D11DeviceContext* g_pContext;
}

//*****************************************************************************
// 関数初期化
//*****************************************************************************
void UseDeleteItem();

//*****************************************************************************
// 定数
//*****************************************************************************
static constexpr float COLLISION_MARGIN{ 0.01f };//横の当たり判定の時だけ、高さを少し小さくする量

//*****************************************************************************
// アイテム初期化
//*****************************************************************************
void ItemInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	// アイテム共通リソース初期化

	g_pDevice = pDevice;
	g_pContext = pContext;

	// テクスチャ読み込み
	TexMetadata		metadata;
	ScratchImage	image;
	LoadFromWICFile(L"asset\\texture\\item.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(), image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);//読み込み失敗時にダイアログを表示

	// アイテム作成
	//CreateItem(XMFLOAT2{ 5.0f, 1.0f }, RINGO);
	//CreateItem(XMFLOAT2{ 7.0f, 2.5f }, PAN);
	//CreateItem(XMFLOAT2{ 9.0f, 1.0f }, PAN);
	CreateItem(XMFLOAT2{ 23.0f, 4.5f }, RINGO);
	CreateItem(XMFLOAT2{ 50.5f, 0.65f }, RINGO);
}

//*****************************************************************************
// アイテム終了処理
//*****************************************************************************
void ItemFinalize()
{
	// Item共通リソース解放

	for (int i = 0; i < ITEM_MAX; i++)
	{
		if (g_item[i] != nullptr)
		{
			delete g_item[i];
			g_item[i] = nullptr;
		}
	}

	// テクスチャ解放
	SAFE_RELEASE(g_Texture);
}

//*****************************************************************************
// アイテム更新
//*****************************************************************************
//=====アイテム全体の更新=====
void ItemUpdate()
{
	for (int i = 0; i < ITEM_MAX; i++)
	{
		if (g_item[i] != nullptr)
		{
			g_item[i]->Update();
		}
	}

	if (Keyboard_IsKeyDownTrigger(KK_E))
	{
		DeleteItem(0);
	}

	UseDeleteItem();// 使用ずみアイテムの消去
}

//=====１体ごとに使用しているか確認後更新=====
void Item::Update()
{
	ITEM_TYPE itemType = GetType();
	XMFLOAT2 itemPosition = GetPos();
	XMFLOAT2 itemScale = GetScale();
	float itemDirection = GetDirection();
	XMFLOAT2 itemVelocity = XMFLOAT2(0.0f, 0.0f);
	bool contactTrigger = GetContactTrigger();

	Player* player = GetPlayer();

	// 当たり判定
	if ((itemPosition.x - (itemScale.x / 2) < (player->GetPos().x + (player->GetScale().x / 2))) &&
		(itemPosition.x + (itemScale.x / 2) > (player->GetPos().x - (player->GetScale().x / 2))) &&
		(itemPosition.y - (itemScale.y / 2) < (player->GetPos().y + (player->GetScale().y / 2))) &&
		(itemPosition.y + (itemScale.y / 2) > (player->GetPos().y - (player->GetScale().y / 2))))
	{
		
		SetColor(XMFLOAT4{ 1.0f, 0.5f, 0.0f, 1.0f });// 触れ続けている限り実行
		

		if (contactTrigger == false) // 接触したとき１回
		{
			SetColor(XMFLOAT4{ 0.0f, 0.0f, 1.0f, 1.0f });

			if (player->GetWater() != player->GetMaxWater())
			{
				if ((player->GetWater() + 20.0f) < player->GetMaxWater())
				{
					player->SetWater(player->GetWater() + 20.0f);// 水分値増加
					player->SetPos(XMFLOAT2{ player->GetPos().x, player->GetPos().y + 0.05f });// プレイヤー位置ずらし
				}
				else
				{
					player->SetWater(player->GetMaxWater());
					player->SetPos(XMFLOAT2{ player->GetPos().x, player->GetPos().y + 0.05f });
				}
			}

			SetContactTrigger(true);


			if (itemType == RINGO)				// 仮　タイプがリンゴなら
			{
				SetDelete(true);// 自分に消去の予約
			}
		}
	}
	else
	{
		SetColor(XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });

		SetContactTrigger(false);
	}

	itemPosition.x += itemVelocity.x;
	itemPosition.y += itemVelocity.y;
	SetPos(itemPosition);
}

//*****************************************************************************
// アイテム描画
//*****************************************************************************
//=====全体の描画=====
void ItemDraw()
{
	for (int i = 0; i < ITEM_MAX; i++)
	{
		if (g_item[i] != nullptr)
		{
			g_item[i]->Draw();
		}
	}
}

//=====１体ごとに使用しているか確認後描画=====
void Item::Draw()
{
	XMFLOAT2 enemyScale = GetScale();
	float enemyDirection = GetDirection();

	enemyScale.x *= enemyDirection * 1.5f;
	enemyScale.y *= -1.0 * 1.5f;

	switch (GetType())
	{
	case RINGO:
		m_animFrame = 1;
		break;
	case YUKI:
		m_animFrame = 0.5;
		break;
	case KAGI:
		m_animFrame = 0;
		break;
	case PAN:
		m_animFrame = 2;
		break;
	}

	// アイテム描画
	g_pContext->PSSetShaderResources(0, 1, &g_Texture);//g_Textureを使うように設定する

	DrawSpriteEx(GetPos(), enemyScale, GetColor(), m_animFrame, 4, 4);
}

//*****************************************************************************
// クリエイト等　関数
//*****************************************************************************
//=====アイテム作成=====
Item* CreateItem(XMFLOAT2 position, ITEM_TYPE type)
{
	for (int i = 0; i < ITEM_MAX; i++)
	{
		if (g_item[i] == nullptr)
		{
			g_item[i] = new Item(
				position,
				10.0f,							// とりあえず10。あとでアイテム種類ごとに派生
				type
			);

			return g_item[i];
		}
	}

	// 空きがない
	return nullptr;
}
/* 使うときは
CreateItem(XMFLOAT2(500.0f, 300.0f), DOG);　等
*/

//=====アイテムを消すとき=====
void DeleteItem(int index)
{
	if (index < 0 || index >= ITEM_MAX)
	{
		return;
	}

	if (g_item[index] != nullptr)
	{
		delete g_item[index];
		g_item[index] = nullptr;
	}
}
// 使うときは　DeleteItem(i);　等

Item* const* GetItem()
{
	return g_item;
}
/*

Item* const* item = GetItem();

for (int i = 0; i < ITEM_MAX; i++)
{
	if (item[i] != nullptr)
	{
		XMFLOAT2 pos = item[i]->GetPos();
	}
}		//って感じで使う

*/

//=====使ったアイテムの消滅=====
void UseDeleteItem()
{
	for (int i = 0; i < ITEM_MAX; i++)
	{
		if (g_item[i] != nullptr)
		{
			// Update後に削除確認
			if (g_item[i]->GetDelete())
			{
				DeleteItem(i);
			}
		}
	}
}