/*======================================================================================//
*  ・switchヘッダ
*    プレイヤーの状態を表す型と、初期化・更新に使う関数を宣言する。
*
*    作成者 三代川  変更日 2026/12/20
*
//======================================================================================*/
#ifndef SWITCH_H
#define SWITCH_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <d3d11.h>
#include <DirectXMath.h>
using namespace DirectX;

//*****************************************************************************
// 定数
//*****************************************************************************
static constexpr XMFLOAT2 SWITCH_SIZE{ 0.5f, 0.5f };//スイッチの大きさ
static constexpr float SWITCH_SINK_MAX{ 0.2f };//最大の沈み量
static constexpr float SWITCH_SINK_SPEED{ 1.0f };//沈む/戻る速さ
static constexpr int SWITCH_MAX{ 16 };//置けるスイッチの最大数
static constexpr float SWITCH_PRESS_MARGIN{ 0.1f };//上面センサーの厚さ（乗っているとみなす範囲）
static constexpr float SWITCH_PRESS_EDGE{ 0.05f };//センサーを左右に広げる量（端が接しているだけでも押せるようにする）


//*****************************************************************************
// クラス
//*****************************************************************************
class Switch
{
private:
	XMFLOAT2 m_pos{ 100.0f, 0.0f };//元の位置
	XMFLOAT2 m_size{ SWITCH_SIZE };
	float m_sinkY{ 0.0f };//どれだけ沈んでいるか
	bool m_isPressed{ false };//今押されているか
	bool m_oldPressed{ false };//前押されていたか


public:
	Switch(XMFLOAT2 pos) : m_pos(pos){}
	~Switch() = default;

	const XMFLOAT2& GetPos() const { return m_pos; }
	const XMFLOAT2& GetSize() const { return m_size; }
	float GetSinkY() const { return m_sinkY; }
	bool GetIsPressed() const { return m_isPressed; }
	bool GetOldPressed() const { return m_oldPressed; }

	void SetPos(const XMFLOAT2& pos) { m_pos = pos; }
	void SetSinkY(float sinkY) { m_sinkY = sinkY; }
	void SetIsPressed(bool isPressed) { m_isPressed = isPressed; }
	void SetOldPressed(bool OldPressed) { m_oldPressed = OldPressed; }

};

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
void SwitchInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void SwitchFinalize();
void SwitchUpdate();
void SwitchDraw();
int SwitchCreate(const XMFLOAT2& pos);
bool SwitchHitTest(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize);//乗れる当たり判定

//----通常版（外部から呼ぶ用）----
bool SwitchIsPressed(int index);//乗っている間ずっとtrue
bool SwitchIsTriggered(int index);//押された瞬間だけtrue
bool SwitchIsReleased(int index);//離れた瞬間だけtrue

//----同時押し版（外部から呼ぶ用）----
//indices：判定したいスイッチ番号の配列/count：配列の個数
bool SwitchIsAllPressed(const int* indices, int count);//全部押されている間ずっとtrue
bool SwitchIsAllTriggered(const int* indices, int count);//全部そろった瞬間だけtrue


#endif // SWITC_H