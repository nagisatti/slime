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
	static constexpr float ENEMY_MOLE_SPEED_MAX{ 1.0f };// ENEMY_犬	移動の最大速度
	static constexpr XMFLOAT2 ENEMY_MOLE_SIZE{ 50.0f, 50.0f };// ENEMY_犬	サイズ
	static constexpr float ENEMY_MOLE_JUMP_HEIGHT{ 3.0f };// ENEMY_犬	ジャンプの高さ
	static constexpr float ENEMY_MOLE_JUMP_TIME{ 4.89f };// ENEMY_犬		ジャンプの時間
	static constexpr float ENEMY_MOLE_JUMP_SPEED{ 1.73f };// ENEMY_犬	ジャンプの初速度
	static constexpr float ENEMY_MOLE_GRAVITY{ 0.5f };
public:
	Mole(XMFLOAT2 position, float hp)
		: Enemy(position, hp, MOLE) {
	}

	void UpdateBehavior() override;
	void Draw() override;

};

#endif // !MOLE_H
