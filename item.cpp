/*======================================================================================//
*  ・item.cpp
*    アイテムの種類別の動き・状態。
*
*    作成者 佐藤  変更日 2026/11/29
*    更新者 三代川  変更日 2026/12/26
*
*    更新者 大塚  変更日 2026/12/14
*	 更新者 佐藤  変更日 2026/12/14
*	 更新者 菅原  変更日 2026/12/18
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
#include "lighting.h"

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
	static ID3D11ShaderResourceView* g_MushroomTexture = NULL;

	static ID3D11Device* g_pDevice;
	static ID3D11DeviceContext* g_itemContext;
}

//*****************************************************************************
// 関数初期化
//*****************************************************************************
void UseDeleteItem();
static float GetWaterRecovery(ITEM_TYPE type);

//*****************************************************************************
// 定数
//*****************************************************************************
//static constexpr float COLLISION_MARGIN{ 0.01f };//横の当たり判定の時だけ、高さを少し小さくする量
//↑↑↑未使用↑↑↑


//*****************************************************************************
// アイテム初期化
//*****************************************************************************
void ItemInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	// アイテム共通リソース初期化

	g_pDevice = pDevice;
	g_itemContext = pContext;

	// テクスチャ読み込み
	TexMetadata		metadata;
	ScratchImage	image;
	LoadFromWICFile(L"asset\\texture\\item.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(), image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);//読み込み失敗時にダイアログを表示

	LoadFromWICFile(L"asset\\texture\\Mushroom.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(), image.GetImageCount(), metadata, &g_MushroomTexture);
	assert(g_MushroomTexture);//読み込み失敗時にダイアログを表示

	// アイテム作成
	CreateItem(XMFLOAT2{ 3.0f, 1.0f }, GLOWING_ORE);
	//CreateItem(XMFLOAT2{ 7.0f, 2.5f }, PAN);
	//CreateItem(XMFLOAT2{ 9.0f, 1.0f }, PAN);
	CreateItem(XMFLOAT2{ 23.0f, 4.5f }, RINGO);
	CreateItem(XMFLOAT2{ 50.5f, 0.65f }, RINGO);
   CreateItem(XMFLOAT2{ 12.0f, 1.0f }, MUSHROOM);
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
   SAFE_RELEASE(g_MushroomTexture);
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

	//↓↓↓デバッグ用？↓↓↓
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
	// ガード処理
	if (!player) return;

	// 当たり判定
	if (CheckBoxCollider(
		itemPosition,
		player->GetPos(),
		itemScale,
		player->GetSize()))
	{
		
		SetColor(XMFLOAT4{ 1.0f, 0.5f, 0.0f, 1.0f });// 触れ続けている限り実行
		

		if (!contactTrigger) // 接触したとき１回
		{
			SetColor(XMFLOAT4{ 0.0f, 0.0f, 1.0f, 1.0f });

			//水分量が最大でない時
			if (player->GetWater() < player->GetMaxWater())
			{
				//水分回復量を受け取る
				float recovery = GetWaterRecovery(itemType);

				//回復した後の水分量を計算
				float newWater = player->GetWater() + recovery;

				//計算結果が最大を越えて超えていた場合
				if (newWater > player->GetMaxWater())
				{
					//最大値に戻す
					newWater = player->GetMaxWater();
				}

				player->SetWater(newWater);// 水分値増加
				player->SetPos(XMFLOAT2{ player->GetPos().x, player->GetPos().y + 0.05f });// プレイヤー位置ずらし
			}

			SetContactTrigger(true);

			if (itemType == RINGO)				// 仮　タイプがリンゴなら
			{
				SetDelete(true);// 自分に消去の予約
			}
			if (itemType == KINOMI)				// 仮　タイプが木の実なら
			{
				SetDelete(true);// 自分に消去の予約
				PlayerCollectItem(static_cast<int>(itemType));

				SetContactTrigger(true);

			}
			if (itemType != PAN)				// 仮　タイプがパンでないなら
			{
				SetDelete(true);// 自分に消去の予約
			}

			if (itemType == GLOWING_ORE)
			{
				SetLightPower(2.0f, 600);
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
	case KINOMI:
		//m_animFrame = 0;//<<==テクスチャがないためコメントアウト
	case GLOWING_ORE:
		m_animFrame = 0.5;
		break;
    case MUSHROOM:
		m_animFrame = 0;
		break;
	}

	// アイテム描画
    ID3D11ShaderResourceView* itemTexture = GetType() == MUSHROOM ? g_MushroomTexture : g_Texture;
	g_itemContext->PSSetShaderResources(0, 1, &itemTexture);//使用するテクスチャを設定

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

//*****************************************************************************
// アイテムの種類から、水分の回復量を調べる関数
// 引数　：type（アイテムの種類）
// 戻り値：回復する水分量
//*****************************************************************************
static float GetWaterRecovery(ITEM_TYPE type)
{
	//種類に合った定数を返す（定数の中身は item.h にある）
	switch (type)
	{
	case RINGO:		//リンゴ
		return RINGO_WATER_RECOVERY;
	case KINOMI:	//木の実
		return KINOMI_WATER_RECOVERY;
	default:		//想定外の種類は回復しない
		return 0.0f;
	}
}