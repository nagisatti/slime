#pragma once

#include <d3d11.h>
#include "direct3d.h"
#include <DirectXMath.h>
using namespace DirectX;

// 構造体
struct Sprite2D
{
	XMFLOAT2 pos;
	XMFLOAT2 scale;
};



//プロトタイプ宣言
void DrawSprite(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col);
void DrawSpriteCrop(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col, float texRight);
void DrawSpriteCropUV(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col,
 float texLeft, float texRight, float texTop, float texBottom);
void DrawSpriteEx(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col, int bno, int wc, int hc, float texW = 0.0f, float texH = 0.0f);
void InitializeSprite();	//スプライト初期化
void FinalizeSprite();	//スプライト終了
void DrawSpriteScroll(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col,
										XMFLOAT2 texcoord);

void DrawSpriteExRotation(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col, int bno, int wc, int hc, float radian);

void DrawSprite(XMFLOAT2 size, XMFLOAT4 col, int bno, int wc, int hc);//行列使用版

void DrawSpriteAq(XMFLOAT2 pos, XMFLOAT2 size,
	XMFLOAT4 col, int bno, int wc, int hc);


void DrawSpriteTxt(XMFLOAT2 pos, XMFLOAT2 size, float tx, float ty, float ts);

// 伸びる身体の描画
void DrawSpriteUV(XMFLOAT2 pos,XMFLOAT2 size,XMFLOAT4 color,XMFLOAT2 uvMin,XMFLOAT2 uvMax,float radian = 0.0f);
