/*======================================================================================//
*  ・item.h
*    アイテムの種類・状態を表す型と、初期化・更新に使う関数を宣言する。
*
*    作成者 佐藤  変更日 2026/11/29
*    更新者 三代川  変更日 2026/12/26
*
*
//======================================================================================*/

//ほぼプレイヤーからのコピー（全体的に後ほど変更する可能性大）

#ifndef ITEM_H
#define ITEM_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "character.h"

//*****************************************************************************
// 定数
//*****************************************************************************

//--------------------敵の種類--------------------
enum ITEM_TYPE {
	RINGO = 0,				// タイプ	リンゴ
	YUKI,					// タイプ	雪
	KAGI,					// タイプ	カラス
	PAN,					// タイプ	パン
	KINOMI,					// タイプ	木の実
	GLOWING_ORE,			// タイプ	光る鉱石
	MUSHROOM,				// タイプ	キノコ

	ITEM_TYPE_MAX			// タイプ	最大（for用）
};

//--------------------サイズ--------------------
static constexpr XMFLOAT2 ITEM_DOG_SIZE{ 50.0f, 50.0f };// ITEM	サイズ

//--------------------重力--------------------
static constexpr float ITEM_DOG_GRAVITY{ 0.5f };

//--------------------計算する定数--------------------
static constexpr float ITEM_FRAME_TIME{ 1.0f / 60.0f };

//--------------------最大アイテム数--------------------
constexpr int ITEM_MAX = 100;

//--------------------アイテムの水分回復量--------------------
static constexpr float RINGO_WATER_RECOVERY{ 20.0f };//リンゴの水分回復量
static constexpr float KINOMI_WATER_RECOVERY{ 14.0f };//木の実の水分回復量

//*****************************************************************************
// クラス
//*****************************************************************************
class Item : public Character
{
private:
	ITEM_TYPE m_type = RINGO;

	XMFLOAT2 m_velocity{ 0.0f, 0.0f };// 速度
	XMFLOAT2 m_scale{ 1.0f, 1.0f };// 大きさ
	XMFLOAT4 m_color{ 0.0f, 0.0f, 0.0f, 0.0f };//色

	float m_direction{ 1.0f };//体の向き（右1.0f　左-1.0f）
	bool m_isGrounded{ true };//地面にいるか

	bool m_contactTrigger = false;// 接触したとき一回だけ、をする用

	int m_animFrame = 0;// アニメーションフレーム
	int m_animTimer = 0;// アニメーションタイマー

	bool m_delete = false;// 自分を消すかのフラグ

public:
	Item(XMFLOAT2 initialPos, float initialHp, ITEM_TYPE type)
		: Character(initialPos, initialHp), m_type(type) {
	}
	~Item() = default;

	ITEM_TYPE GetType() const { return m_type; }
	const XMFLOAT2& GetVelocity() const { return m_velocity; }
	const XMFLOAT2& GetScale() const { return m_scale; }
	float GetDirection() const { return m_direction; }
	bool GetIsGround() const { return m_isGrounded; }
	bool GetContactTrigger() const { return m_contactTrigger; }
	bool GetDelete() const { return m_delete; }
	const XMFLOAT4& GetColor() const { return m_color; }

	void SetVelocity(const XMFLOAT2& velocity) { m_velocity = velocity; }
	void SetScale(const XMFLOAT2& scale) { m_scale = scale; }
	void SetDirection(float direction) { m_direction = direction; }
	void SetIsGround(bool isGround) { m_isGrounded = isGround; }
	void SetContactTrigger(bool contactTrigger) { m_contactTrigger = contactTrigger; }
	void SetDelete(bool value) { m_delete = value; }
	void SetColor(const XMFLOAT4& color) { m_color = color; }

	void Update();
	void Draw();
};

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
//--------------------基本四天王--------------------

void ItemInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void ItemFinalize();
void ItemUpdate();
void ItemDraw();

//--------------------その他--------------------

// アイテム作成　
Item* CreateItem(XMFLOAT2 position, ITEM_TYPE type);

// アイテムを消すとき
void DeleteItem(int index);

// Get アイテムの情報
Item* const* GetItem();


#endif // ITEM_H