/*======================================================================================//
*  ・movingRock.h
*     動くブロックの状態の管理
*
*    作成者 菅原  変更日 2026/12/13
*    変更者 大塚　変更日 2026/12/14
*
//======================================================================================*/
#ifndef MOVINGROCK_H
#define MOVINGROCK_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <vector>
#include <DirectXMath.h>
#include <d3d11.h>

using namespace DirectX;

//*****************************************************************************
// 構造体
//*****************************************************************************
// 動く岩
struct MOVING_ROCK
{
	XMFLOAT2 pos;
	XMFLOAT2 size;
};

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
void MovingRockInitalize();
void MovingRockFinalize();
void MovingRockUpdate();
void MovingRockDraw(ID3D11ShaderResourceView* texture);

bool MovingRockCheckCollision(const XMFLOAT2& pos,const XMFLOAT2& size,XMFLOAT2& hitPos,XMFLOAT2& hitSize);
bool MovingRockIsOnTopOf(const XMFLOAT2& pos, const XMFLOAT2& size);

#endif // !MOVINGROCK_H

