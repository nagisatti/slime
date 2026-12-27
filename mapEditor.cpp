/*======================================================================================//
*  ・mapEditorヘッダ
*    マップエディタのファイル読み込み等を管理
*
*    作成者 アキ  変更日 2026/12/09
*    変更者 大塚　変更日 2026/12/14
*
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <d3d11.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <DirectXMath.h>
#include <cmath>
#include "keyboard.h"
#include "mouse.h"
#include "camera2d.h"
#include "sprite.h"

#include "map.h"
#include "mapEditor.h"

//*****************************************************************************
// グローバル変数
//*****************************************************************************
namespace
{
	int currentTile = 1;
	const int MAX_TILE = 6;		//タイル数に合わせた
	bool prvL = false;
	bool prvR = false;
	int prvScroll = 0;
	XMFLOAT2 previewPos{ 0.0f, 0.0f };
	bool showPreview = false;
	XMFLOAT4 previewColor{ 1.0f,1.0f,1.0f,0.5f };
	bool editMode = false;
}

//*****************************************************************************
// エディタ初期化
//*****************************************************************************
void MapEditorInitialize()
{
	editMode = false;
	showPreview = false;
	currentTile = 1;
	previewPos = XMFLOAT2{ 0.0f, 0.0f };

	Mouse_State mouse{};
	Mouse_GetState(&mouse);

	prvL = mouse.leftButton;
	prvR = mouse.rightButton;
	prvScroll = mouse.scrollWheelValue;
}

//*****************************************************************************
// エディタ更新
//*****************************************************************************
void MapEditorUpdate()
{	
	if (Keyboard_IsKeyDownTrigger(KK_I))
	{
		editMode = !editMode;
	}
	if (!editMode)
	{
		showPreview = false;
		Mouse_State mouse{};
		Mouse_GetState(&mouse);
		prvScroll = mouse.scrollWheelValue;
		prvL = mouse.leftButton;
		prvR = mouse.rightButton;
		return;
	}
	if (Keyboard_IsKeyDownTrigger(KK_R))
	{
		MapReload();
	}
	if (editMode && Keyboard_IsKeyDownTrigger(KK_Z))
	{
		MapSaveCSV("asset\\map\\map.csv");
	}
	if (editMode && Keyboard_IsKeyDownTrigger(KK_N))
	{
		AddRow();
	}
	if (editMode && Keyboard_IsKeyDownTrigger(KK_K))
	{
		AddColumn();
	}
	if (editMode && Keyboard_IsKeyDownTrigger(KK_U))
	{
		RemoveRow();
	}
	if (editMode && Keyboard_IsKeyDownTrigger(KK_J))
	{
		RemoveColumn();
	}

	Mouse_State mouse{};
	Mouse_GetState(&mouse);
	int mouseScroll = mouse.scrollWheelValue - prvScroll;
	int steps = mouseScroll / WHEEL_DELTA;
	if (mouseScroll != 0)
	{
		if (steps > 0)
		{
			currentTile--;
		}
		else if (steps < 0)
		{
			currentTile++;
		}
		if (currentTile > MAX_TILE)
		{
			currentTile = 1;
		}
		if (currentTile < 1)
		{
			currentTile = MAX_TILE;
		}
	}

	XMFLOAT2 mouseScreen{ static_cast<float>(mouse.x), static_cast<float>(mouse.y) };
	XMFLOAT2 mouseWorld = Camera2D_ScreenToWorld(mouseScreen);

	int mx = 0;
	int my = 0;

	bool inMap = MouseToMap(mouseWorld, mx, my);
	showPreview = inMap && !mouse.rightButton;

	if (showPreview)
	{
		previewPos = MapToWorld(mx, my);
	}
	if (inMap && mouse.leftButton && !prvL)
	{
		SetTile(mx, my, currentTile);
	}
	if (inMap && mouse.rightButton && !prvR)
	{
		SetTile(mx, my, 0);
	}

	prvScroll = mouse.scrollWheelValue;
	prvL = mouse.leftButton;
	prvR = mouse.rightButton;
	
}

//*****************************************************************************
// エディタ描画
//*****************************************************************************
void MapEditorDraw(ID3D11ShaderResourceView* texture)
{
	if (!editMode || !showPreview) return;

	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &texture);

	SetBlendState(BLENDSTATE_ALFA);

	DrawSpriteEx(
		previewPos,
		XMFLOAT2{ TILE_SIZE, TILE_SIZE },
		previewColor,
		currentTile - 1,
		4, 4
	);
}

//*****************************************************************************
// エディタ編集中かどうか
//*****************************************************************************
bool MapEditor()
{
	return editMode;
}


