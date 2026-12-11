/*======================================================================================//
*  ・enemy.h
*    エネミーの種類・状態を表す型と、初期化・更新に使う関数を宣言する。
*
*    作成者 佐藤  変更日 2026/11/23
*    更新者 なし  変更日 2026/00/00
*
*
//======================================================================================*/

//ほぼプレイヤーからのコピー（全体的に後ほど変更する可能性大）

#ifndef ENEMY_H
#define ENEMY_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "character.h"

//*****************************************************************************
// 定数
//*****************************************************************************

//--------------------敵の種類--------------------
enum ENEMY_TYPE {
	DOG = 0,				// タイプ	犬
	LOOSE_WATER_MONSTER,	// タイプ	水を吸い取るモンスター
	CROW,					// タイプ	カラス

	ENEMY_TYPE_MAX			// タイプ	最大（for用）
};


//--------------------計算する定数--------------------
static constexpr float ENEMY_FRAME_TIME{ 1.0f / 60.0f };

//--------------------最大エネミー数--------------------
constexpr int ENEMY_MAX = 100;


//*****************************************************************************
// クラス
//*****************************************************************************
class Enemy : public Character
{
public:
	enum STATE {
		IDLE = 0,
		MOVE,
	};
protected:
	ENEMY_TYPE m_type;
	STATE m_state = IDLE;

	XMFLOAT2 m_velocity{ 0.0f, 0.0f };// 速度
	XMFLOAT2 m_scale{ 1.0f, 1.0f };// 大きさ
	XMFLOAT4 m_color{ 1.0f, 1.0f, 1.0f, 1.0f };//色

	float m_direction{ 1.0f };//体の向き（右1.0f　左-1.0f）
	bool m_isGrounded{ true };//地面にいるか

	bool m_contactTrigger = false;// 接触したとき一回だけ、をする用

	int m_animFrame = 0;// アニメーションフレーム
	int m_animTimer = 0;// アニメーションタイマー


public:

	Enemy(XMFLOAT2 initialPos, float initialHp, ENEMY_TYPE type)
		: Character(initialPos, initialHp), m_type(type) {
	}
	//Enemy(XMFLOAT2 initialPos, float initialHp, ENEMY_TYPE type)
	//	: Character(initialPos, initialHp), m_type(type) {
	//}
	virtual ~Enemy() = default;
	// １体ごと
	virtual void Update();
	virtual void UpdateBehavior()=0;
	virtual void Draw()=0;
	
	void UpdateCollision();


	STATE GetState() const { return m_state; }
	ENEMY_TYPE GetType() const { return m_type; }
	const XMFLOAT2& GetVelocity() const { return m_velocity; }
	const XMFLOAT2& GetScale() const { return m_scale; }
	const XMFLOAT4& GetColor() const { return m_color; }
	float GetDirection() const { return m_direction; }
	bool GetIsGround() const { return m_isGrounded; }
	bool GetContactTrigger() const{ return m_contactTrigger; }


	void SetState(STATE state) { m_state = state; }
	void SetVelocity(const XMFLOAT2& velocity) { m_velocity = velocity; }
	void SetScale(const XMFLOAT2& scale) { m_scale = scale; }
	void SetColor(const XMFLOAT4& color) { m_color = color; }
	void SetDirection(float direction) { m_direction = direction; }
	void SetIsGround(bool isGround) { m_isGrounded = isGround; }
	void SetContactTrigger(bool contactTrigger) { m_contactTrigger = contactTrigger; }
	

};

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
//--------------------基本四天王--------------------

void EnemyInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void EnemyFinalize();
void EnemyUpdate();
void EnemyDraw();

//--------------------その他--------------------

// エネミー作成　
Enemy* CreateEnemy(XMFLOAT2 position, ENEMY_TYPE type);

// エネミーが倒されたとき
void DeleteEnemy(int index);

// Get エネミーの情報
Enemy* const* GetEnemy();

ID3D11ShaderResourceView* EnemyGetTexture();


#endif // ENEMY_H