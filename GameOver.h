
/*======================================================================================//
*  ・ゲームオーバー画面ヘッダ
*    ゲームオーバー画面の初期化、更新、描画、終了関数を宣言する。
*
*    作成者 大塚朋希 作成日 2026/11/30
//======================================================================================*/
#pragma once

#include "direct3d.h"


// リザルト画面のライフサイクル関数
void GameOver_Initialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void GameOver_Finalize();
void GameOver_Update();
void GameOver_Draw();

