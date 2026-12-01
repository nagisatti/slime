
/*======================================================================================//
*  ・シーン管理ヘッダ
*    タイトル、ゲーム、リザルト、ポーズ画面の状態と管理関数を宣言する。
*
*    作成者 菅原 変更日 2026/11/22
* 　更新者 大塚朋希 変更日 2026/11/30
//======================================================================================*/
#pragma once

#include <Windows.h>

enum SCENE
{
	SCENE_NONE = 0,		//何もなし
	SCENE_TITLE,			//タイトルシーン
	SCENE_GAME,			//ゲームシーン
	SCENE_RESULT,			//リザルトシーン
	SCENE_PAUSE,			//ポーズシーン
	SCENE_GAMEOVER		//ゲームオーバーシーン
};

void	Manager_Initialize();
void	Manager_Finalize();
void	Manager_Update();
void	Manager_Draw();

void	SetScene(SCENE scene);
bool IsControllerButtonDownTrigger(WORD button);

