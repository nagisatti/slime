#pragma once

#include <d3d11.h>
#include <DirectXMath.h>

using namespace DirectX;

// 落下床の初期化・終了処理
void FallingFloorInitialize();
void FallingFloorFinalize();

// 落下床の状態更新と描画
void FallingFloorUpdate();
void FallingFloorDraw(ID3D11ShaderResourceView* texture);

// プレイヤーや岩が落下床に接触しているかを判定する
bool FallingFloorCheckCollision(const XMFLOAT2& pos, const XMFLOAT2& size,
    XMFLOAT2& hitPos, XMFLOAT2& hitSize);
