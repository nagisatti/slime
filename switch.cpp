/*======================================================================================//
*  ・switch.cpp
*    プレイヤーの動きや状態を書いてる
*
*    作成者 三代川  変更日 2026/12/20
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "switch.h"
#include "player.h"
#include "collision.h"
#include <vector>
#include <algorithm>
#include "sprite.h"
#include "shader.h"

//*****************************************************************************
// 定数
//*****************************************************************************
static constexpr XMFLOAT4 COLOR_SWITCH_OFF{ 1.0f, 0.0f, 0.0f, 1.0f };//押されていない：赤
static constexpr XMFLOAT4 COLOR_SWITCH_ON{ 0.0f, 1.0f, 0.0f, 1.0f };//押されている：緑

//*****************************************************************************
// グローバル変数
//*****************************************************************************
static std::vector<Switch> g_switches;//置いたスイッチをまとめて管理
static ID3D11ShaderResourceView* g_whiteTexture = nullptr;

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
static bool IsValidIndex(int index);
static bool IsSwitchHit(const Switch& sw);
static bool OldAllPressed(const int* indices, int count);
static void CreateWhiteTexture();


//*****************************************************************************
// 初期化
//*****************************************************************************
void SwitchInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	g_switches.clear();
	g_switches.reserve(SWITCH_MAX); // 先にメモリを確保しておく

	CreateWhiteTexture();//確認用
	//確認用
	//SwitchCreate(XMFLOAT2{ 2.0f, -0.595f + SWITCH_SIZE.y * 0.5f });
	//SwitchCreate(XMFLOAT2{ 4.0f, -0.595f + SWITCH_SIZE.y * 0.5f });
	SwitchCreate(XMFLOAT2{ 0.0f, 0.5f });
}


//*****************************************************************************
// 終了処理
//*****************************************************************************
void SwitchFinalize()
{
	g_switches.clear();
	SAFE_RELEASE(g_whiteTexture);
}

//*****************************************************************************
// 更新
//*****************************************************************************
void SwitchUpdate()
{
	for (Switch& sw : g_switches)
	{
		//前フレームの状態を保存（「瞬間」判定に使う）
		sw.SetOldPressed(sw.GetIsPressed());

		//押されているか判定
		bool hit = IsSwitchHit(sw);
		sw.SetIsPressed(hit);

		//見た目：押されていれば沈む、離れれば戻る
		float sink = sw.GetSinkY();
		if (hit)
		{
			sink += SWITCH_SINK_SPEED * FRAME_TIME;
		}
		else
		{
			sink -= SWITCH_SINK_SPEED * FRAME_TIME;
		}
		sw.SetSinkY((std::clamp)(sink, 0.0f, SWITCH_SINK_MAX));
	}
}

//*****************************************************************************
// 描画
//*****************************************************************************
void SwitchDraw()
{
	//白テクスチャがなければ描かない
	if (!g_whiteTexture)
	{
		return;
	}

	//白テクスチャをセット（色はDrawSpriteの引数で付ける）
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_whiteTexture);
	SetBlendState(BLENDSTATE_ALFA);

	for (const Switch& sw : g_switches)
	{
		//沈んだ分だけ下げた位置（Y軸は上向きが＋なので-）
		XMFLOAT2 drawPos{ sw.GetPos().x, sw.GetPos().y - sw.GetSinkY() };

		//押されていれば緑、押されていなければ赤
		const XMFLOAT4& color = sw.GetIsPressed() ? COLOR_SWITCH_ON : COLOR_SWITCH_OFF;

		DrawSprite(drawPos, sw.GetSize(), color);
	}
}

//*****************************************************************************
// 配置
//*****************************************************************************
int SwitchCreate(const XMFLOAT2& pos)
{
	if ((int)g_switches.size() >= SWITCH_MAX)
	{
		return -1;//上限
	}
	g_switches.emplace_back(pos);
	return (int)g_switches.size() - 1;//今追加した番号
}

//*****************************************************************************
// 当たり判定（乗れるコライダー）
// ：当たったらtrueを返し、当たったスイッチの位置と大きさを入れる
//*****************************************************************************
bool SwitchHitTest(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize)
{
	for (const Switch& sw : g_switches)
	{
		//沈んだ後の位置で判定する（見た目と当たり判定をそろえる）
		const XMFLOAT2 swPos{ sw.GetPos().x, sw.GetPos().y - sw.GetSinkY() };

		if (CheckBoxCollider(pos, swPos, size, sw.GetSize()))
		{
			hitPos = swPos;
			hitSize = sw.GetSize();
			return true;
		}
	}
	return false;
}

//*****************************************************************************
// 通常版：押されている間
//*****************************************************************************
bool SwitchIsPressed(int index)
{
	if (!IsValidIndex(index))
	{
		return false;
	}
	return g_switches[index].GetIsPressed();
}

//*****************************************************************************
// 通常版：押された瞬間
//*****************************************************************************
bool SwitchIsTriggered(int index)
{
	if (!IsValidIndex(index))
	{
		return false;
	}
	const Switch& sw = g_switches[index];
	return sw.GetIsPressed() && !sw.GetOldPressed();//今押されていて、前は押されていない
}

//*****************************************************************************
// 通常版：離れたら
//*****************************************************************************
bool SwitchIsReleased(int index)
{
	if (!IsValidIndex(index))
	{
		return false;
	}
	const Switch& sw = g_switches[index];
	return !sw.GetIsPressed() && sw.GetOldPressed();//今は離れていて、前は押されていた
}

//*****************************************************************************
// 同時押し版：押されている間
//*****************************************************************************
bool SwitchIsAllPressed(const int* indices, int count)
{
	if (indices == nullptr || count <= 0)
	{
		return false;//不正な引数はfalse
	}

	for (int i = 0; i < count; i++)
	{
		if (!SwitchIsPressed(indices[i]))
		{
			return false;//1つでも押されていなければfalse
		}
	}
	return true;//全部押されていた
}

//*****************************************************************************
// 同時押し版：押された瞬間
//*****************************************************************************
bool SwitchIsAllTriggered(const int* indices, int count)
{
	//今は全部押されているかつ前フレームは全部ではなかった＝そろった瞬間
	return SwitchIsAllPressed(indices, count) && !OldAllPressed(indices, count);
}

//*****************************************************************************
// 番号が正しいかチェック
//*****************************************************************************
static bool IsValidIndex(int index)
{
	return index >= 0 && index < (int)g_switches.size();
}

//*****************************************************************************
// スイッチが何かに押されているか
//*****************************************************************************
static bool IsSwitchHit(const Switch& sw)
{
	//---スイッチ上面のセンサー（押された判定用の薄い箱）---
	//沈んだ後の上面のY座標
	const float topY = sw.GetPos().y - sw.GetSinkY() + sw.GetSize().y * 0.5f;

	//上面から少し上に伸びた薄い箱（足が乗るとここに入る）
	const XMFLOAT2 sensorPos{ sw.GetPos().x, topY + SWITCH_PRESS_MARGIN * 0.5f };
	//左右に少し広げて、端がぴったり接しているだけでも反応するようにする
	const XMFLOAT2 sensorSize{ sw.GetSize().x + SWITCH_PRESS_EDGE * 2.0f, SWITCH_PRESS_MARGIN };

	//---プレイヤー---
	const XMFLOAT2& playerPos = PlayerGetPos();
	const XMFLOAT2 playerSize = GetPlayer()->GetSize();//水分で大きさが変わるので毎回取得

	//引数の順番は（位置A, 位置B, 大きさA, 大きさB）
	const bool hit = CheckBoxCollider(sensorPos, playerPos, sensorSize, playerSize);
	return hit;
}

//*****************************************************************************
// 前のフレームで全部押されていたか
//*****************************************************************************
static bool OldAllPressed(const int* indices, int count)
{
	for (int i = 0; i < count; i++)
	{
		if (!IsValidIndex(indices[i]))
		{
			return false;
		}
		if (!g_switches[indices[i]].GetOldPressed())
		{
			return false;//1つでも押されていなければfalse
		}
	}
	return true;
}

//*****************************************************************************
// 確認用の白いテクスチャを作る関数
//*****************************************************************************
static void CreateWhiteTexture()
{
	const unsigned int pixel = 0xffffffffu;//RGBAすべて255＝白

	//テクスチャの設定
	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = 1;
	desc.Height = 1;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_IMMUTABLE;//作った後は変更しない
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	//中身のデータ（白1ピクセル）
	D3D11_SUBRESOURCE_DATA data{};
	data.pSysMem = &pixel;
	data.SysMemPitch = sizeof(pixel);

	ID3D11Texture2D* texture = nullptr;
	if (FAILED(Direct3D_GetDevice()->CreateTexture2D(&desc, &data, &texture)))
	{
		return;//失敗したら何もしない
	}

	//シェーダーで使える形（SRV）にする
	Direct3D_GetDevice()->CreateShaderResourceView(texture, nullptr, &g_whiteTexture);
	texture->Release();//SRVが持っているので、元のテクスチャは手放してOK
}
