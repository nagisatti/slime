

/*======================================================================================//
*  ・ゲームオーバー画面
*    ゲームオーバー画像を表示し、コントローラーの－ボタンでタイトル画面へ遷移する。
*
*    変更者 大塚朋希 作成日 2026/11/30
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include	"Manager.h"
#include	"sprite.h"
#include	"keyboard.h"

#include	"GameOver.h"

#include "fade.h"
#include "shader.h"
#include <Xinput.h>

static	ID3D11ShaderResourceView* g_Texture = NULL;	//テクスチャ１枚を表すオブジェクト
static ID3D11Device* g_pDevice = nullptr;
static ID3D11DeviceContext* g_pContext = nullptr;


//*****************************************************************************
// リザルト画面の初期化
//*****************************************************************************
void GameOver_Initialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	g_pDevice = pDevice;
	g_pContext = pContext;

	//テクスチャ読み込みなど
	TexMetadata		metadata;
	ScratchImage	image;
	LoadFromWICFile(L"asset\\texture\\gameover.png", WIC_FLAGS_NONE, &metadata, image);
	CreateShaderResourceView(pDevice, image.GetImages(), image.GetImageCount(), metadata, &g_Texture);
	assert(g_Texture);//読み込み失敗時にダイアログを表示

	//フェードインのセット
	XMFLOAT4	color = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
	SetFade(60.0f, color, FADE_IN, SCENE_GAME);

}
void GameOver_Finalize()
{
	//テクスチャの解放など
	SAFE_RELEASE(g_Texture);

}
//*****************************************************************************
// リザルト画面の更新
//*****************************************************************************
void GameOver_Update()
{
	//キー入力チェック
	//スタートボタンが押されたらシーンを切り替え
	//フェード処理中はキーを受け付けない
	//フェードアウトさせてシーンを切り替える

	if ((IsControllerButtonDownTrigger(XINPUT_GAMEPAD_BACK) ||
		Keyboard_IsKeyDownTrigger(KK_SPACE)) && (GetFadeState() == FADE_NONE))
	{
		XMFLOAT4	color(0.0f, 0.0f, 0.0f, 1.0f);
		SetFade(40.0f, color, FADE_OUT, SCENE_TITLE);
	}

}
//*****************************************************************************
// リザルト画面の描画
//*****************************************************************************
void GameOver_Draw()
{
	// シェーダーを描画パイプラインに設定
	Shader_Begin();

	// 画面サイズ取得
	const float SCREEN_WIDTH = (float)Direct3D_GetBackBufferWidth();
	const float SCREEN_HEIGHT = (float)Direct3D_GetBackBufferHeight();

	// 頂点シェーダーに変換行列を設定
	//drawspriteを使おう！
	Shader_SetMatrix(XMMatrixOrthographicOffCenterLH(
		0.0f,
		SCREEN_WIDTH,
		0.0f,
		SCREEN_HEIGHT,
		0.0f,
		1.0f));
	//---------------------------------------------------


		//テクスチャをセット
	g_pContext->PSSetShaderResources(0, 1, &g_Texture);//g_Textureを使うように設定する

	static XMFLOAT2 texcoord = { 0.0f, 0.0f };

	//スプライト描画
	SetBlendState(BLENDSTATE_NONE);//ブレンド無し
	XMFLOAT4 col = { 1.0f, 1.0f, 1.0f, 1.0f };	//スプライトの色
	XMFLOAT2 pos = { SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };
	XMFLOAT2 size = { SCREEN_WIDTH, SCREEN_HEIGHT };
	DrawSprite(pos, size, col);//1枚絵を表示

}
