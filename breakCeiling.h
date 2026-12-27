/*======================================================================================//
*  ・breakCeilingヘッダ
*    壊れる天井の状態を管理
*
*    作成者 佐藤  変更日 2026/12/11
*	 変更者 大塚  変更日 2026/12/14
*
*
//======================================================================================*/
#ifndef BREAKCEILING_H
#define BREAKCEILING_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <vector>
#include <d3d11.h>
#include <DirectXMath.h>

using namespace DirectX;

//*****************************************************************************
// クラス
//*****************************************************************************
class FALL_BLOCK
{
public:
	XMFLOAT2 pos;
	XMFLOAT2 size;
	float velocityY;
	int tileID;
	bool use;
	bool damage;
	bool contactTrigger;
};

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
void BreakCeilingInitialize();
void BreakCeilingUpdate();
void BreakCeilingDraw(ID3D11ShaderResourceView* texture);
void BreakCeilingFinalize();
float BreakCeilingGetShakeOffset();

int PlayerSensing(XMFLOAT2 playerPos, XMFLOAT2 playerSize, XMFLOAT2 blockPos, XMFLOAT2 blockSize);

#endif // !BREAKCEILING_H

