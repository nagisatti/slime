/*======================================================================================//
*  ・mole.h
*
*    作成者 アキ  変更日 2026/12/11
*    更新者 なし  変更日 2026/00/00
*
*
//======================================================================================*/

#ifndef MOLE_H
#define MOLE_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "enemy.h"

//*****************************************************************************
// クラス
//*****************************************************************************

class Mole :public Enemy
{
private:
	static constexpr float ENEMY_MOLE_SPEED{ 0.5f };// ENEMY_モグラ	移動速度
	static constexpr XMFLOAT2 ENEMY_MOLE_SIZE{ 50.0f, 50.0f };// ENEMY_モグラ	サイズ
	static constexpr float ENEMY_MOLE_JUMP_HEIGHT{ 3.0f };// ENEMY_モグラ	ジャンプの高さ
	static constexpr float ENEMY_MOLE_JUMP_TIME{ 4.89f };// ENEMY_モグラ		ジャンプの時間
	static constexpr float ENEMY_MOLE_JUMP_SPEED{ 1.73f };// ENEMY_モグラ	ジャンプの初速度
	static constexpr float ENEMY_MOLE_GRAVITY{ 0.5f };

	enum MOLE_STATE
	{
		BURIED,
		EMERGING,
		ATTACK,
		COOLDOWN
	};
	MOLE_STATE m_moleState = BURIED;

	float m_buriedDepth = 0.5f;
	float m_attackStartX = 0.0f;
	float m_attackDirection = 1.0f;
	float m_attackCooldown = 0.0f;

	float m_turnTimer = 0.0f;
	bool m_turnWaiting = false;

public:
	Mole(XMFLOAT2 position, float hp)
		: Enemy(position, hp, MOLE) {
	}

	void UpdateBehavior() override;
	void Draw() override;

	float GetBuriedDepth() const { return m_buriedDepth; }
	void SetBuriedDepth(float depth) { m_buriedDepth = depth; }
};

#endif // !MOLE_H
