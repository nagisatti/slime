/*======================================================================================//
*  ・dog.h
*
*    作成者 アキ  変更日 2026/12/11
*    更新者 なし  変更日 2026/00/00
*
*
//======================================================================================*/

//ほぼプレイヤーからのコピー（全体的に後ほど変更する可能性大）

#ifndef DOG_H
#define DOG_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "enemy.h"

//*****************************************************************************
// クラス
//*****************************************************************************

class Dog :public Enemy
{
private:
	static constexpr float ENEMY_DOG_SPEED_MAX{ 1.0f };// ENEMY_犬	移動の最大速度
	static constexpr XMFLOAT2 ENEMY_DOG_SIZE{ 50.0f, 50.0f };// ENEMY_犬	サイズ
	static constexpr float ENEMY_DOG_JUMP_HEIGHT{ 3.0f };// ENEMY_犬	ジャンプの高さ
	static constexpr float ENEMY_DOG_JUMP_TIME{ 4.89f };// ENEMY_犬		ジャンプの時間
	static constexpr float ENEMY_DOG_JUMP_SPEED{ 1.73f };// ENEMY_犬	ジャンプの初速度
	static constexpr float ENEMY_DOG_GRAVITY{ 0.5f };
public:
	Dog(XMFLOAT2 position, float hp)
		: Enemy(position, hp, DOG){}

void UpdateBehavior() override;
void Draw() override;

};
















#endif // DOG_H