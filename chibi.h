/*======================================================================================//
*  ・chibi.h
*    小スライムの管理
*
*    作成者 アキ  変更日 2026/12/14
*    変更者 --　変更日 2026/--/--
*
//======================================================================================*/
#ifndef CHIBI_H
#define CHIBI_H

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <vector>
#include <DirectXMath.h>
#include "character.h"
#include <d3d11.h>

using namespace DirectX;

constexpr int CHIBI_MAX = 100;
//*****************************************************************************
// クラス
//*****************************************************************************
class Chibi : public Character
{
private:
	XMFLOAT2 m_scale{ 1.0f, 1.0f };// 大きさ
	XMFLOAT4 m_color{ 1.0f, 1.0f, 1.0f, 1.0f };//色
	int m_indexNo = 0;

public:
	Chibi(XMFLOAT2 initialPos, float initialHp, int indexNo)
		: Character(initialPos, initialHp), m_indexNo(indexNo){
	}

	~Chibi() = default;

	void Update();
	void Draw();

	int GetIndexNo() const{	return m_indexNo;}

	//STATE GetState() const { return m_state; }
	const XMFLOAT2& GetScale() const { return m_scale; }
	const XMFLOAT4& GetColor() const { return m_color; }


	//void SetState(STATE state) { m_state = state; }
	void SetScale(const XMFLOAT2& scale) { m_scale = scale; }
	void SetColor(const XMFLOAT4& color) { m_color = color; }

	bool ChibiCheckCollision(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize);
};

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
void ChibiInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void ChibiFinalize();
void ChibiUpdate();
void ChibiDraw();

Chibi* const* GetChibi();
Chibi* CreateChibi(XMFLOAT2 position);
void DeleteChibi(int index);

int GetChibiCount();




#endif // !CHIBI_H