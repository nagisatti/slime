/*======================================================================================//
*  ・chibi.cpp
*    小スライムの処理を書いてます
*
*    作成者 アキ  変更日 2026/12/14
*
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include <DirectXMath.h>
#include "direct3d.h"
#include "sprite.h"
#include "chibi.h"
#include "collision.h"
#include "player.h"

//*****************************************************************************
// グローバル変数
//*****************************************************************************
static ID3D11Device* g_pDevice = NULL;
static ID3D11DeviceContext* g_pContext = NULL;
static ID3D11ShaderResourceView* g_Texture;

static Chibi* g_chibi[CHIBI_MAX] = {};
static int g_ChibiCount = 0;


//*****************************************************************************
// 初期化
//*****************************************************************************
void ChibiInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	g_ChibiCount = 0;

	// テクスチャ読み込み
	TexMetadata metadata;
	ScratchImage image;
	LoadFromWICFile(L"Asset\\Texture\\cat.jpg", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(),
		image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);


	CreateChibi(XMFLOAT2{ 1.0f,0.0f });
	CreateChibi(XMFLOAT2{ 3.0f,0.0f });

}

//*****************************************************************************
// 終了処理
//*****************************************************************************
void ChibiFinalize()
{
	for (int i = 0; i < CHIBI_MAX; i++)	{DeleteChibi(i);}

	if (g_Texture != nullptr)
	{
		g_Texture->Release();
		g_Texture = nullptr;
	}
}

//*****************************************************************************
// 更新処理
//*****************************************************************************
void ChibiUpdate()
{
	Player* player = GetPlayer();

	if (!player)
	{
		return;
	}

	XMFLOAT2 playerPos = player->GetPos();
	XMFLOAT2 playerSize = player->GetScale();



	for (int i = 0; i < CHIBI_MAX; i++)
	{
		if (g_chibi[i] == nullptr)continue;

		g_chibi[i]->Update();

		XMFLOAT2 hitPos{};
		XMFLOAT2 hitSize{};

		if (g_chibi[i]->ChibiCheckCollision(playerPos, playerSize, hitPos, hitSize))
		{
			g_ChibiCount++;
			DeleteChibi(i);
		}
	}
}

//*****************************************************************************
// 描画処理
//*****************************************************************************
void ChibiDraw()
{
	for (int i = 0; i < CHIBI_MAX; i++)
	{
		if (g_chibi[i] != nullptr) { g_chibi[i]->Draw(); }
	}
}

bool Chibi::ChibiCheckCollision(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize)
{
	if (CheckBoxCollider(pos,GetPos(),size,m_scale))
	{
		hitPos = GetPos();
		hitSize = m_scale;
		return true;
	}
	return false;
}

Chibi* CreateChibi(XMFLOAT2 position)
{
    for (int i = 0; i < CHIBI_MAX; i++)
    {
        if (g_chibi[i] != nullptr){ continue; }

		Chibi* chibi = new Chibi(position, 1.0f, i);
        g_chibi[i] = chibi;
        return chibi;
    }
    return nullptr;
}

void Chibi::Update()
{

}

void Chibi::Draw()
{
	ID3D11DeviceContext* context =
		Direct3D_GetDeviceContext();

	context->PSSetShaderResources(0, 1, &g_Texture);

	DrawSprite(GetPos(), m_scale, m_color);

}

Chibi* const* GetChibi() { return g_chibi; }

void DeleteChibi(int index)
{
	if (index < 0 || index >= CHIBI_MAX){return;}

	delete g_chibi[index];
	g_chibi[index] = nullptr;
}

int GetChibiCount() { return g_ChibiCount; }
