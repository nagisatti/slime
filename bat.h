/*======================================================================================//
*  ・bat.h
*
*    作成者 アキ  変更日 2026/12/11
*    更新者 なし  変更日 2026/00/00
*
*
//======================================================================================*/

//ほぼプレイヤーからのコピー（全体的に後ほど変更する可能性大）

#ifndef BAT_H
#define BAT_H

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
class Bat : public Enemy
{
private:

	XMFLOAT2 m_startPos{};
	float m_targetY = 0.0f;
	float m_waveMid = 0.0f;
	float m_waveTime = 0.0f;


	//調整
	float m_detectionRange = 8.0f;
	float m_dropSpeed = 8.0f;
	float m_flySpeed = 5.0f;
	float m_waveFrq = 1.5f;
	float m_waveSize = 0.7f;




	void StartAttack(const XMFLOAT2& playerPos, float dt);
	void FlyAttack(float dt);
	bool IsOutsideScreen() const;

public:

	Bat(XMFLOAT2 position, float hp)
		: Enemy(position, hp, BAT) {
	}


	void UpdateBehavior() override;
	void Draw() override;


};





#endif // BAT_H
