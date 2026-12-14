/*======================================================================================//
*  ・crow.h
*
*    作成者 アキ  変更日 2026/12/11
*    更新者 なし  変更日 2026/00/00
*
*
//======================================================================================*/

//ほぼプレイヤーからのコピー（全体的に後ほど変更する可能性大）

#ifndef CROW_H
#define CROW_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "enemy.h"

//*****************************************************************************
// 定数
//*****************************************************************************

//*****************************************************************************
// クラス
//*****************************************************************************
class Crow : public Enemy
{
private:
	// 楕円運動
	float m_ellipseAngle = 0.0f;			// 現在角度
	float m_ellipseStartAngle = 0.0f;		// 開始角度
	XMFLOAT2 m_ellipseCenter{ 0.0f, 0.0f };	// 楕円の中心
	bool m_ellipseInitialized = false;		// 楕円運動初期化済みか
	float m_radiusX = 3.0f;	// 回転広さ横
	float m_radiusY = 1.0f;	// 回転広さ縦
	float m_speed = 0.02f;	// 回転スピード	

	// 鳥系の突進攻撃
	XMFLOAT2 m_birdAttackStartPos{ 0.0f, 0.0f };
	XMFLOAT2 m_birdAttackTargetPos{ 0.0f, 0.0f };

	bool m_birdReturning = false;
	float m_birdAttackCooldown = 0.0f;
	float m_birdAtkBeforeCooldown = 0.0f;





public:

	Crow(XMFLOAT2 position, float hp) 
		: Enemy(position, hp, CROW){}


	void UpdateBehavior() override;
	void Draw() override;




};
















#endif // CROW_H