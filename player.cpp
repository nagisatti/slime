/*======================================================================================//
*  ・player.cpp
*    プレイヤーの動きや状態を書いてる
*
*    作成者 大塚  変更日 2026/12/14
*    更新者 三代川  変更日 2026/12/20
*    更新者 アキ  変更日 2026/12/03
*	 更新者 佐藤  変更日 2026/12/16
*	 更新者 菅原  変更日 2026/12/18
*
//======================================================================================*/

//*****************************************************************************
// インクルードファイル
//*****************************************************************************
#include "player.h"
#include <optional>
#include "sprite.h"
#include "controller.h"
#include "keyboard.h"
#include "collision.h"
#include "camera2d.h"
#include "enemy.h"
#include "Manager.h"
#include <cmath>
#include <vector>
#include "fade.h"
#include "map.h"
#include "item.h"
#include "waterGauge.h"
#include "switch.h"

//確認用
#include "shader.h"

//*****************************************************************************
// 定数
//*****************************************************************************
static constexpr int BUTTON_A{ 0 };// 切り離しボタン
static constexpr int BUTTON_B{ 1 };//ジャンプボタン
static constexpr int BUTTON_X{ 2 };//変身解除ボタン
static constexpr int BUTTON_Y{ 3 };//ダッシュボタン
static constexpr float COLLISION_MARGIN{ 0.01f };//横の当たり判定の時だけ、高さを少し小さくする量
static constexpr XMFLOAT4 COLOR_PLAYER{ 1.0f, 1.0f, 1.0f, 1.0f };
static constexpr XMFLOAT4 COLOR_BLOCK{ 0.5f, 0.5f, 0.5f, 1.0f };
static constexpr float MIN_WATER_GAGE{ 20.0f }; // 特殊移動時に必要な最低限の水分量
static constexpr float STICK_DEDZONE{ 0.2f };//スティック入力の最小範囲（これ以上小さい数値は0.0fとみなす）
static constexpr float PLAYER_DEAD_LINE{ -5.0f };//プレイヤーが死亡判定をくらうY座標

//--------------------テクスチャのコマ数上限--------------------
static constexpr int MOVE_FRAME_MAX{ 7 };//移動テクスチャの上限
static constexpr int JUMP_FRAME_MAX{ 8 };//ジャンプテクスチャの上限
static constexpr int DASH_FRAME_MAX{ 6 };//ダッシュテクスチャの上限

static constexpr int JUMP_TAKEOFF_LAST{ 2 };//踏み切りの最後のコマ
static constexpr int JUMP_RISE_FRAME{ 3 };//上昇中のコマ
static constexpr int JUMP_APEX_FRAME{ 4 };//頂上のコマ
static constexpr int JUMP_FALL_FRAME{ 5 };//落下中のコマ
static constexpr int JUMP_LAND_FIRST{ 6 };//着地の最初のコマ
static constexpr int JUMP_LAND_LAST{ 8 };//着地の最後のコマ

//--------------------ジャンプ--------------------
static constexpr float JUMP_APEX_RANGE{ 1.0f };//頂点とみなす速さの値
static constexpr int JUMP_ANIM_WAIT{ 4 };//何フレームごとにコマを進めるか


//--------------------跡関係--------------------
static constexpr int TRAIL_MAX{ 32 };//同時に出せる量
static constexpr float TRAIL_INTERVAL{ 2.0f };//何秒ごとに跡を残すのか
static constexpr float TRAIL_LIFE{ 1.5f };//跡が消えるまでの時間
static constexpr int TRAIL_FRAME{ 5 };//コマ数
static constexpr float TRAIL_BOTTOM_MARGIN{ 0.0f };//隙間の割合（浮くなら大きくする）（仮）
static constexpr float TRAIL_BACK_RATE{ 0.9f };//後ろにずらす量

//--------------------無敵時間--------------------
static constexpr float INVINCIBLE_TIME{ 2.0f };//無敵時間
static constexpr float INVINCIBLE_ALPHA{ 0.6f };//無敵時のα値

//--------------------毒--------------------
static constexpr float POISON_COOLTIME{ 3.0f };// 毒のクールタイム
static constexpr int POISON_COUNT{ 5 };
static constexpr float POISON_DAMAGE{ 5.0f };

struct Trail
{
	bool used;//使っているか
	XMFLOAT2 pos;//跡を出した位置
	XMFLOAT2 size;//跡の大きさ
	float direction;//向き
	float life;//消えるまでの残り時間
};

static Trail g_trails[TRAIL_MAX] = {};//跡を入れておく配列


struct TestBlock
{
	XMFLOAT2 pos;//中心サイズ
	XMFLOAT2 size;//サイズ
};

//static constexpr TestBlock TEST_BLOCKS[] =
//{
//	{{ 0.0f, 0.25f}, {20.0f, 0.5f}},  // 床   :上面の高さ y=0.5。横は20単位で画面を埋める
//	{{ 2.5f, 1.0f }, { 0.5f, 1.0f}},  // 壁   :床の上に立つ(y=0.5～1.5)
//	{{-1.8f, 1.8f }, { 1.2f, 0.3f}},  // 足場 :宙に浮いてる板
//};

//*****************************************************************************
// グローバル変数
//*****************************************************************************
namespace
{
	//optional：値が存在するかもしれないし、しないかもしれない（ぬるぽかどうか判断する）
	std::optional<Player> g_player;
	std::vector<DetachedBody> detachedBody;

	// 変形中の経過時間
	float g_transformTimer = 0.0f; 
}

//プレイヤー専用のテクスチャ
static ID3D11ShaderResourceView* g_playerTexture = nullptr;
static ID3D11ShaderResourceView* g_playerJumpTexture = nullptr;
static ID3D11ShaderResourceView* g_playerDashTexture = nullptr;
static ID3D11ShaderResourceView* g_formTexture = nullptr;
static ID3D11ShaderResourceView* g_effectTexture = nullptr;

static ID3D11ShaderResourceView* g_stretchTexture = nullptr;
static ID3D11ShaderResourceView* g_stretchVerticalTexture = nullptr;

static	ID3D11Device* g_pDevice = NULL;
static	ID3D11DeviceContext* g_pContext = NULL;

static float g_invincibleTimer = 0.0f;//無敵の残り時間

static int g_jumpAnimCount = 0;//コマ用の待ちカウンタ
static bool g_isLanding = false;//着地アニメを再生中か

//*****************************************************************************
// プロトタイプ宣言
//*****************************************************************************
#pragma region Prototypes
//--------------------状態ごとの関数--------------------
static void PlayerIdle(Player& player);
static void PlayerMove(Player& player);
static void PlayerJump(Player& player);
static void PlayerDash(Player& player);
static void PlayerWaterMove(Player& player);
static void PlayerDead(Player& player);
//--------------------状態を切り替える--------------------
static void StartJump(Player& player);
static void StartDash(Player& player);
//--------------------入力--------------------
static float GetInputX();
static bool IsJumpPressed();
static bool IsDashPressed();
//--------------------その他の関数--------------------
static void ApplyMoveInput(Player& player);
static bool CheckJumpAndDash(Player& player);
static bool CheckPlayerDead(const Player& player);
static void ApplyGravity(Player& player);
static void MoveAndCollide(Player& player);
//static bool HitTestField(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize);
static bool MapCollision(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize,int& hitTileID);
static bool HitEnemy(const XMFLOAT2& pos, const XMFLOAT2& size);
static void ConsumeWater(Player& player, float stretchDistance);
static void StartStretch(Player& player);
static void UpdateStretchTip(Player& player, const XMFLOAT2& direction);
static float LimitStretchLength(Player& player, float nextLength);
static void DrawStretchBody(const XMFLOAT2& start,const XMFLOAT2& tip,const XMFLOAT2& size);
static void TransformCollectedItem(const Player& player);
static void DrawCollisionDebug(const Player& player);

//--------------------跡の関数--------------------
static void SpaenTrail(const XMFLOAT2& pos, const XMFLOAT2& size, float direction);
static void UpdateTrails();
static void DrawTrails();

//--------------------無敵関数--------------------
static void UpdateDamage(Player& player);

//--------------------ジャンプ関数--------------------
static bool StepJumpAnim();

#pragma endregion

//*****************************************************************************
// 初期化
//*****************************************************************************
void PlayerInitialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
	g_pDevice = pDevice;
	g_pContext = pContext;

	g_transformTimer = 0.0f;

	//emplace：凄い便利になった「new」みたいな感じ
	g_player.emplace(XMFLOAT2{ 0.0f, 2.0f }, 10.0f);

	// 水分量の初期化
	g_player->SetWater(100.0f);

	for (int i = 0; i < TRAIL_MAX; i++)
	{
		g_trails[i].used = false;
	}

	//移動
	TexMetadata metadata;
	ScratchImage image;
	HRESULT hr = LoadFromWICFile(L"asset\\texture\\slimeMove_02.png", WIC_FLAGS_IGNORE_SRGB, &metadata, image);
	if (SUCCEEDED(hr))
	{
		hr = CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_playerTexture);
	}

	//ジャンプ
	metadata = {};
	image.Release();
	hr = LoadFromWICFile(L"asset\\texture\\jump.png", WIC_FLAGS_IGNORE_SRGB, &metadata, image);
	if (SUCCEEDED(hr))
	{
		hr = CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_playerJumpTexture);
	}

	//ダッシュ
	metadata = {};
	image.Release();
	hr = LoadFromWICFile(L"asset\\texture\\jyanputohurikotohensin_02_2.png", WIC_FLAGS_IGNORE_SRGB, &metadata, image);
	if (SUCCEEDED(hr))
	{
		hr = CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_playerDashTexture);
	}

   // アイテム変身用テクスチャ
	metadata = {};
	image.Release();
	hr = LoadFromWICFile(L"asset\\texture\\jyanputohurikotohensin.png", WIC_FLAGS_IGNORE_SRGB, &metadata, image);
	if (SUCCEEDED(hr))
	{
      CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_formTexture);
	}

	//跡
	metadata = {};
	image.Release();
	hr = LoadFromWICFile(L"asset\\texture\\suraimu_02_3.png", WIC_FLAGS_IGNORE_SRGB, &metadata, image);
	if (SUCCEEDED(hr))
	{
		hr = CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_effectTexture);
	}

	// 伸びた体のテクスチャ
	metadata = {};
	image.Release();
	hr = LoadFromWICFile(L"asset\\texture\\nobi_02.png", WIC_FLAGS_NONE, &metadata, image);
	if (SUCCEEDED(hr))
	{
		CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_stretchTexture);
	}
	
	// 縦に伸ばす体のテクスチャ
	metadata = {};
	image.Release();

	hr = LoadFromWICFile(L"asset\\texture\\03.png",WIC_FLAGS_NONE, &metadata, image);

	if (SUCCEEDED(hr))
	{
		CreateShaderResourceView(Direct3D_GetDevice(),image.GetImages(),image.GetImageCount(),metadata,&g_stretchVerticalTexture);
	}

	// 跡のテクスチャ（伸びのテクスチャと同じなので後ほど消す）
	metadata = {};
	image.Release();
	hr = LoadFromWICFile(L"asset\\texture\\nobi_02.png", WIC_FLAGS_NONE, &metadata, image);
	if (SUCCEEDED(hr))
	{
		CreateShaderResourceView(Direct3D_GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &g_effectTexture);
	}

	WaterGaugeInitialize(pDevice);

	detachedBody.clear();
}

//*****************************************************************************
// 終了処理
//*****************************************************************************
void PlayerFinalize()
{
	//Playerを破棄する
	g_player.reset();

	//テクスチャの開放
	SAFE_RELEASE(g_playerTexture);
    SAFE_RELEASE(g_playerJumpTexture);
	SAFE_RELEASE(g_formTexture);
	SAFE_RELEASE(g_effectTexture);
	SAFE_RELEASE(g_stretchTexture);
	SAFE_RELEASE(g_stretchVerticalTexture);
}

//*****************************************************************************
// プレイヤの変形処理
//*****************************************************************************
// TRANSFORM_TIMEをいじれば変形時間を短くできる
void PlayerTransform(int itemType)
{
	// ガード処理
	if (!g_player) return;
	
	switch (itemType)
	{
	case RINGO:
		g_player->SetForm(6);
		break;
	case KAGI:
		g_player->SetForm(7);
		break;
	case PAN:
		g_player->SetForm(8);
		break;
	default:
		// 対象外ならタイマーも更新しない
		return;
	}

	// タイマーリセット
	g_transformTimer = TRANSFORM_TIME;

}

//*****************************************************************************
// プレイヤの変形終了処理
//*****************************************************************************
void PlayerClearTransform()
{
	g_transformTimer = 0.0f;

	WaterGaugeFinalize();

	if (g_player)
	{
		g_player->SetForm(-1);
	}
}

//*****************************************************************************
// 更新
//*****************************************************************************
void PlayerUpdate()
{
	//playerが作られていなければ何もしない
	if (!g_player)
	{
		return;
	}

	//中身を取り出す
	Player& player = *g_player;
	PlayerPoisonUpdate();

	if (g_transformTimer > 0.0f)
	{
		// タイマー更新　更新上限はヘッダで指定
		g_transformTimer =(std::max)(0.0f, g_transformTimer - FRAME_TIME);

		if (g_transformTimer <= 0.0f)
		{
			PlayerClearTransform();
		}
	}

	TransformCollectedItem(player);

	// 変身解除用の仮入力。後から任意の入力へ変更しやすいようにする。
    if (GamepadIsPressed(BUTTON_X))
	{
		PlayerClearTransform();
	}
	else if (Keyboard_IsKeyDownTrigger(KK_Q))
	{
		PlayerClearTransform();
	}

	for (DetachedBody& body : detachedBody)
	{
		body.remainingTime -= FRAME_TIME;
	}

	// 一定時間経過後の身体の削除
	detachedBody.erase(std::remove_if(
		detachedBody.begin(),
		detachedBody.end(),
		[](const DetachedBody& body)
		{
			return body.remainingTime <= 0.0f;
		}
	),
		detachedBody.end()
	);

	//クールタイムを１フレーム分減らす
	player.SetDashCDTimer((std::max)(0.0f, player.GetDashCDTimer() - FRAME_TIME));

	//状態ごとに呼ぶ関数を切り替える
	switch (player.GetState())
	{
	case Player::IDLE:
		PlayerIdle(player);
		break;

	case Player::MOVE:
		PlayerMove(player);
		break;

	case Player::JUMP:
		PlayerJump(player);
		break;

	case Player::DASH:
		PlayerDash(player);
		break;

	case Player::WATERMOVE:
		PlayerWaterMove(player);
		break;

	case Player::DEAD:
		PlayerDead(player);
		return;//死亡した場合、重力の処理をしたくないのでreturn（breakに変更しても良い）
	}

	if (player.GetState() != Player::WATERMOVE)
	{
		ApplyGravity(player);
		MoveAndCollide(player);
	}
	////重力
	//ApplyGravity(player);
	////移動と当たり判定
	//MoveAndCollide(player);

	//
	PlayerPoisonUpdate();

	UpdateDamage(player);

	if (CheckPlayerDead(player))
	{
		player.SetState(Player::DEAD);
	}

	UpdateTrails();

}

static void TransformCollectedItem(const Player& player)
{
	Item* const* items = GetItem();

	for (int i = 0; i < ITEM_MAX; ++i)
	{
		if (items[i] == nullptr)
		{
			continue;
		}

		if (CheckBoxCollider(player.GetPos(), items[i]->GetPos(),
			player.GetSize(), items[i]->GetScale()))
		{
			PlayerTransform(static_cast<int>(items[i]->GetType()));
		}
	}
}

//*****************************************************************************
// 描画
//*****************************************************************************
void PlayerDraw()
{
	// ガード処理
	if (!g_player) return;

	const Player& player = *g_player;
	const int form = player.GetForm();
	// アイテム変形があるときはテクスチャをアイテム変形に、それ以外は通常テクスチャ
	ID3D11ShaderResourceView* playerTexture = (form >= 0 && g_formTexture) ? g_formTexture : g_playerTexture;
	//プレイヤーのα値設定（ダメージを受けた時）
	float alpha = (g_invincibleTimer > 0.0f) ? INVINCIBLE_ALPHA : 1.0f;
	XMFLOAT4 color = { 1.0f, 1.0f, 1.0f, alpha };

	//ジャンプ画像を使うかどうか（ジャンプ中or着地アニメ中）
	const bool useJumpTex = (player.GetState() == Player::JUMP) || (player.GetState() == Player::IDLE && g_isLanding);


	DrawTrails();

	//テクスチャ
    Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &playerTexture);
	SetBlendState(BLENDSTATE_ALFA);

	//仮の地面・壁
	//for (const TestBlock& block : TEST_BLOCKS)
	//{
	//	DrawSprite(block.pos, block.size, COLOR_BLOCK);
	//}

	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_stretchTexture);

	for (const DetachedBody& body : detachedBody)
	{
		DrawStretchBody(body.stretchStart, body.stretchTip, body.playerSize);
	}

	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &playerTexture);

	if (player.GetState() != Player::WATERMOVE && player.GetState() != Player::JUMP && player.GetState() != Player::DASH)
	{
		XMFLOAT2 drawSize{
			player.GetSize().x * player.GetDirection(),
			-player.GetSize().y
		};

		// 各テクスチャに合わせたフレームレート
		const int frame = form >= 0 ? form : player.GetTexFrame();

		DrawSpriteEx(player.GetPos(), drawSize, color,frame, 3, 3);

		// DrawSpriteEx(player.GetPos(), drawSize, color, player.GetTexFrame(), 3, 3);
	}



	if (player.GetState() == Player::WATERMOVE)
	{
		DrawStretchBody(
			player.GetStretchStart(),
			player.GetStretchTip(),
			player.GetSize()
		);
	}

	//ジャンプ
	if (useJumpTex)
	{
		XMFLOAT2 drawSize{
			player.GetSize().x * player.GetDirection(),
			-player.GetSize().y
		};

		Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &playerTexture);
		if (form >= 0)
		{
			DrawSpriteEx(player.GetPos(), drawSize, COLOR_PLAYER, form, 3, 3);
		}
		else
		{
			Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_playerJumpTexture);
			DrawSpriteEx(player.GetPos(), drawSize, COLOR_PLAYER, player.GetTexFrame(), 3, 3, 1024.0f, 1024.0f);
		}

	}

	if (player.GetState() == Player::DASH)
	{
		XMFLOAT2 drawSize{
			player.GetSize().x * player.GetDirection(),
			-player.GetSize().y
		};

      Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &playerTexture);
        if (form >= 0)
		{
			DrawSpriteEx(player.GetPos(), drawSize, COLOR_PLAYER, form, 3, 3);
		}
		else
		{
			Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_playerDashTexture);
			DrawSpriteEx(player.GetPos(), drawSize, COLOR_PLAYER, player.GetTexFrame(), 4, 4, 1024.0f, 1024.0f);
		}
	}

	// 水分ゲージの描画
    DrawCollisionDebug(player);

	WaterGaugeDraw(player.GetWater(), player.GetMaxWater());
	// ゲージの描画で変更したテクスチャを元に戻す
	auto* context = Direct3D_GetDeviceContext();
	ID3D11ShaderResourceView* previousTexture = nullptr;
	context->PSGetShaderResources(0, 1, &previousTexture);

}

static void DrawStretchBody(const XMFLOAT2& start, const XMFLOAT2& tip, const XMFLOAT2& size)
{
	// 向き
	float dx = tip.x - start.x;
	// 横
	float dy = tip.y - start.y;
	// 縦
	float length = std::sqrt(dx * dx + dy * dy);

	// ガード処理
	if (length <= 0.0f)return;

	XMFLOAT2 direction{ dx / length, dy / length };
	// 縦向きかどうかを判断
	bool ver = std::abs(dy) > std::abs(dx);

	if (ver)
	{
		Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_stretchVerticalTexture);

		const bool up = dy > 0.0f;
		const float sign = up ? 1.0f : -1.0f;
		const float capHeight = size.y * 0.5f;

		// 上段の画像を使用。上下方向はUVで合わせる
		auto drawPart = [&](XMFLOAT2 pos, float height,
			float uMin, float uMax)
			{
				DrawSpriteUV(
					pos,
					XMFLOAT2{ size.x, height },
					COLOR_PLAYER,
					XMFLOAT2{ uMin, up ? 0.0f : 1.0f / 3.0f },
					XMFLOAT2{ uMax, up ? 1.0f / 3.0f : 0.0f },
					0.0f
				);
			};

		// 根元：画像の右
		drawPart(
			XMFLOAT2{start.x,start.y - sign * capHeight * 0.5f},
			capHeight,
			2.0f / 3.0f, 1.0f
		);

		// 胴体：画像の中央。ここだけ伸ばす
		drawPart(
			XMFLOAT2{(start.x + tip.x) * 0.5f,(start.y + tip.y) * 0.5f},
			length,
			1.0f / 3.0f, 2.0f / 3.0f
		);

		// 先端・顔：画像の左
		drawPart(
			XMFLOAT2{tip.x,tip.y + sign * capHeight * 0.5f},
			capHeight,
			0.0f, 1.0f / 3.0f
		);

		return;
	}

	// 縦じゃないかつ伸びてる
	bool left = !ver && dx < 0.0f;

	float rotation = ver ? (dy > 0.0f ? XM_PIDIV2 : -XM_PIDIV2) : 0.0f;
	// 身体の太さを決める
	float thickness = ver ? size.x : size.y;
	// 根本と先端のそれぞれの長さを計算 0.5は仮の表示比率
	float capWidth = (ver ? size.y : size.x) * 0.5f;

	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_stretchTexture);

	// 同じ回転・反転設定で各パーツを描く
	// 描画関数の用意
	auto drawPart = [&](XMFLOAT2 pos, float width,float uMin, float uMax)
		{
			DrawSpriteUV(
				pos,
				XMFLOAT2{ width, thickness },
				COLOR_PLAYER,
				XMFLOAT2{ left ? uMax : uMin, 2.0f / 3.0f },
				XMFLOAT2{ left ? uMin : uMax, 1.0f },
				rotation
			);
		};

	drawPart(
		XMFLOAT2{start.x - direction.x * capWidth * 0.5f,start.y - direction.y * capWidth * 0.5f},
		capWidth, 0.0f, 1.0f / 3.0f
	);

	drawPart(
		XMFLOAT2{(start.x + tip.x) * 0.5f,(start.y + tip.y) * 0.5f},
		length, 1.0f / 3.0f, 2.0f / 3.0f
	);

	drawPart(
		XMFLOAT2{tip.x + direction.x * capWidth * 0.5f,tip.y + direction.y * capWidth * 0.5f},
		capWidth, 2.0f / 3.0f, 1.0f
	);
}

//*****************************************************************************
// 待機状態：減速して止まる。左スティックの入力があったらMOVEへ
//*****************************************************************************
static void PlayerIdle(Player& player)
{
	const float x = GamepadGetRightAxisX();
	const float y = GamepadGetRightAxisY();

	//今の速度をコピー
	XMFLOAT2 velocity = player.GetVelocity();

	//減速して止まる
	float decel = player.GetDecelerationX() * FRAME_TIME;
	if (velocity.x > 0.0f)
	{
		velocity.x = (std::max)(0.0f, velocity.x - decel);
	}
	if (velocity.x < 0.0f)
	{
		velocity.x = (std::min)(0.0f, velocity.x + decel);
	}

	player.SetVelocity(velocity);

	//今のコマ番号を取り出す
	int frame = player.GetTexFrame();

	//着地アニメを再生中
	if (g_isLanding)
	{
		//着地アニメ
		if (StepJumpAnim())
		{
			frame++;
			if (frame > JUMP_LAND_LAST)
			{
				//着地アニメ終了
				g_isLanding = false;
				frame = 0;
			}
		}
	}
	else
	{
		//移動終了時のアニメーション巻き戻し
		frame--;
		if (frame < 0)
		{
			frame = 0;
		}
	}

	player.SetTexFrame(frame);

	//player.SetTexFrame(0);

	XMFLOAT2 direction{ 0.0f, 0.0f };

	// 向きの決定
	if (y < -0.2f && -y >= std::abs(x))
	{
		direction.y = 1.0f;
	}
	else if (std::abs(x) > 0.2f)
	{
		direction.x = x > 0.0f ? 1.0f : -1.0f;
	}

	// 特殊移動
	if ((direction.x != 0.0f || direction.y != 0.0f) && player.GetWater() > MIN_WATER_GAGE)
	{
		player.SetStretchDirection(direction);
		StartStretch(player);
		player.SetState(Player::WATERMOVE);
		return;
	}

	//ジャンプ・ダッシュに切り替わったら、ここで終わる
	if (CheckJumpAndDash(player))
	{
		return;
	}

	//左右が押されたら移動状態へ
	if (GetInputX() != 0.0f)
	{
		player.SetState(Player::MOVE);
	}

}

//*****************************************************************************
// 移動状態：左スティックを倒している方向に進む。離したらIDLEへ
//*****************************************************************************
static void PlayerMove(Player& player)
{
	const float x = GamepadGetRightAxisX();
	const float y = GamepadGetRightAxisY();

	//ジャンプ・ダッシュに切り替わったら、ここで終わる
	if (CheckJumpAndDash(player))
	{
		return;
	}

	//着地アニメ再生中に歩き出したら、移動の0コマ目からやり直す
	if (g_isLanding)
	{
		g_isLanding = false;
		player.SetTexFrame(0);
	}

	XMFLOAT2 direction{ 0.0f, 0.0f };

	// 向きの決定
	if (y < -0.2f && -y >= std::abs(x))
	{
		direction.y = 1.0f;
	}
	else if (std::abs(x) > 0.2f)
	{
		direction.x = x > 0.0f ? 1.0f : -1.0f;
	}

	// 特殊移動
	if ((direction.x != 0.0f || direction.y != 0.0f) && player.GetWater() > MIN_WATER_GAGE)
	{
		player.SetStretchDirection(direction);
		StartStretch(player);
		player.SetState(Player::WATERMOVE);
		return;
	}

	//何もしていなければ待機状態へ
	if (GetInputX() == 0.0f)
	{
		player.SetState(Player::IDLE);
		return;
	}

	//スティックが倒れた方向に進む
	ApplyMoveInput(player);

	float time = player.GetTrailTimer() + FRAME_TIME;//経過時間を足す
	if (time >= TRAIL_INTERVAL)
	{
		XMFLOAT2 pos = player.GetPos();
		XMFLOAT2 size = player.GetSize();

		XMFLOAT2 trailSize = { size.x / 1.5f, size.y / 1.5f };

		float footY = pos.y - size.y / 2.0f;

		XMFLOAT2 trailPos;
		trailPos.x = pos.x - player.GetDirection() * size.x * TRAIL_BACK_RATE;
		trailPos.y = footY + trailSize.y / 2.0f - trailSize.y * TRAIL_BOTTOM_MARGIN;

		//今の位置に跡を出す
		SpaenTrail(trailPos, trailSize, player.GetDirection());
		time = 0.0f;
	}

	player.SetTrailTimer(time);

	int frame = player.GetTexFrame();
	frame++;

	if (frame > MOVE_FRAME_MAX)
	{
		frame = MOVE_FRAME_MAX;
	}

	player.SetTexFrame(frame);

}

//*****************************************************************************
// ジャンプ状態：左右に動けて、ジャンプもできる。重力で落ちる
//*****************************************************************************
static void PlayerJump(Player& player)
{
	//空中ダッシュ（クールタイムが終わっていたら）
	if (IsDashPressed() && player.GetDashCDTimer() <= 0.0f)
	{
		StartDash(player);
		return;
	}

	//空中でも左右に動ける
	ApplyMoveInput(player);

	//「+」：上　「-」：下
	const float vy = player.GetVelocity().y;

	int frame = player.GetTexFrame();
	if (vy < -JUMP_APEX_RANGE)
	{
		//落下中
		frame = JUMP_FALL_FRAME;
	}
	else if (vy < JUMP_APEX_RANGE)
	{
		//頂上付近
		frame = JUMP_APEX_FRAME;
	}
	else if (frame <= JUMP_TAKEOFF_LAST)
	{
		//踏み切り中
		if (StepJumpAnim())
		{
			frame++;
		}
	}
	else
	{
		//上昇中
		frame = JUMP_RISE_FRAME;
	}


	//if (frame > JUMP_FRAME_MAX)
	//{
	//	frame = JUMP_FRAME_MAX;
	//}
	player.SetTexFrame(frame);
}

//*****************************************************************************
// ダッシュ状態：向いている方向に短時間素早く進む
//*****************************************************************************
static void PlayerDash(Player& player)
{
	//向いている方向にダッシュする（ダッシュ中は落ちない）
	player.SetVelocity(XMFLOAT2{ PLAYER_DASH_SPEED * player.GetDirection(), 0.0f });

	int frame = player.GetTexFrame();
	frame++;

	if (frame > DASH_FRAME_MAX)
	{
		frame = DASH_FRAME_MAX;
	}

	player.SetTexFrame(frame);

	//経過時間を１フレーム分増やす
	player.SetDashTimer(player.GetDashTimer() + FRAME_TIME);

	if (player.GetDashTimer() >= PLAYER_DASH_TIME)
	{
		//ダッシュの勢いを止める
		player.SetVelocity(XMFLOAT2{ 0.0f, 0.0f });

		player.SetDashCDTimer(PLAYER_DASH_CD);

		//地面にいればIDLE、空中ならJUMP
		if (player.GetIsGround())
		{
			player.SetState(Player::IDLE);
		}
		else
		{
			player.SetState(Player::JUMP);
		}
	}
}

//*****************************************************************************
// ジャンプ状態に切り替える関数
//*****************************************************************************
static void StartJump(Player& player)
{
	XMFLOAT2 velocity = player.GetVelocity();

	//√(2xジャンプ高さx重力)を実装
	velocity.y = std::sqrtf(2.0f * PLAYER_JUMP_HEIGHT * GRAVITY);

	player.SetVelocity(velocity);
	player.SetIsGround(false);
	player.SetState(Player::JUMP);
	player.SetTexFrame(0);
	g_jumpAnimCount = 0;
	g_isLanding = false;//着地中にジャンプしたら着地アニメを中断
}

//*****************************************************************************
// 特定のフレーム数まで来たらtureを返す
//*****************************************************************************
static bool StepJumpAnim()
{
	g_jumpAnimCount++;

	//4フレーム経ったら
	if (g_jumpAnimCount <= JUMP_ANIM_WAIT)
	{
		g_jumpAnimCount = 0;
		return true;
	}

	return false;
}

//*****************************************************************************
// 特殊移動の関数
//*****************************************************************************
// 特定の距離伸びたら切れるようにして、それ以外は自動で状態を変更するかどうか
static void PlayerWaterMove(Player& player)
{
	// 切り離し
	if (GamepadIsPressed(BUTTON_A))
	{
		XMFLOAT2 start = player.GetStretchStart();
		XMFLOAT2 tip = player.GetStretchTip();
		XMFLOAT2 size = player.GetSize();

		XMFLOAT2 nextPos = tip;

		if (player.GetCurLength() > 0.0f)
		{
			// 切った体を保存する
			detachedBody.push_back({
				{
					(start.x + tip.x) * 0.5f,
					(start.y + tip.y) * 0.5f
				},
				{
					std::abs(tip.x - start.x) + size.x,
					std::abs(tip.y - start.y) + size.y
				},5.0f });

				DetachedBody& body = detachedBody.back();

				body.stretchStart = start;
				body.stretchTip = tip;
				body.playerSize = size;

				nextPos.y = body.pos.y + body.size.y * 0.5f + size.y * 0.5f;
		}

		player.SetPos(nextPos);
		player.SetVelocity(XMFLOAT2{ 0.0f, 0.0f });
		player.SetCurLength(0.0f);
		player.SetIsGround(false);
		player.SetState(Player::JUMP);
		return;
	}

	// ガード処理
	if (player.GetWater() < MIN_WATER_GAGE)
	{
		g_player->SetState(Player::IDLE);
		return;
	}

	float x = GamepadGetRightAxisX();
	float y = GamepadGetRightAxisY();

	// 離している間は伸ばさない
	if (x * x + y * y <= 0.2f * 0.2f)
	{
		return;
	}

	XMFLOAT2 direction = player.GetStretchDirection();
	float oldLength = player.GetCurLength();

	float nextLength = oldLength + player.GetLongerSpeed() * FRAME_TIME;

	// 壁・床・切り離した体までの距離で制限する
	nextLength = LimitStretchLength(player, nextLength);

	player.SetCurLength(nextLength);

	// 確定した長さを使って先端を更新
	UpdateStretchTip(player, direction);

	float stretchDistance = (std::max)(0.0f, player.GetCurLength() - oldLength);

	ConsumeWater(player, stretchDistance);

}

//*****************************************************************************
// 死亡状態：リザルトへ
//*****************************************************************************
static void PlayerDead(Player& player)
{
	//リザルトシーンへ遷移する
	//SetScene(SCENE_RESULT);

	// フェード処理中は何もしない
	if (GetFadeState() != FADE_NONE)
	{
		return;
	}

	// フェードアウト後にリザルト画面へ遷移する
	XMFLOAT4 color{ 0.0f, 0.0f, 0.0f, 1.0f };

	SetFade(40, color, FADE_OUT, SCENE_GAMEOVER);
}

//*****************************************************************************
// 水分消費用関数
//*****************************************************************************
static void ConsumeWater(Player& player, float stretchDistance)
{
	// ガード処理
	if (stretchDistance <= 0.0f) return;

	player.SetWater(player.GetWater() - stretchDistance * player.GetDecayWater());

	return;
}

//*****************************************************************************
// ダッシュ状態に切り替える関数
//*****************************************************************************
static void StartDash(Player& player)
{
	//経過時間を０に戻す
	player.SetDashTimer(0.0f);
	player.SetState(Player::DASH);
	player.SetTexFrame(4);
	g_isLanding = false;//着地アニメの中断
}

//*****************************************************************************
// 左スティックの左右入力
// ：ゲームパッド優先
// ：触っていなければキーボードを見る
//*****************************************************************************
static float GetInputX()
{
	float x = GamepadGetLeftAxisX();
	if (x < -STICK_DEDZONE)
	{
		return -1.0f;
	}
	if (x > STICK_DEDZONE)
	{
		return 1.0f;
	}

	if (Keyboard_IsKeyDown(KK_A))
	{
		return -1.0f;
	}
	if (Keyboard_IsKeyDown(KK_D))
	{
		return 1.0f;
	}

	return 0.0f;
}

//*****************************************************************************
// ジャンプの入力
// ：ゲームパッド優先
// ：触っていなければキーボードを見る
//*****************************************************************************
static bool IsJumpPressed()
{
	if (GamepadIsPressed(BUTTON_B))
	{
		return true;
	}

	if (Keyboard_IsKeyDownTrigger(KK_B))
	{
		return true;
	}

	return false;
}

//*****************************************************************************
// ダッシュの入力
// ：ゲームパッド優先
// ：触っていなければキーボードを見る
//*****************************************************************************
static bool IsDashPressed()
{
	if (GamepadIsPressed(BUTTON_Y))
	{
		return true;
	}

	if (Keyboard_IsKeyDownTrigger(KK_Y))
	{
		return true;
	}

	return false;
}

//*****************************************************************************
// スティックの方向に進む
//*****************************************************************************
static void ApplyMoveInput(Player& player)
{
	float inputX = GetInputX();

	XMFLOAT2 velocity = player.GetVelocity();
	velocity.x = PLAYER_SPEED_MAX * inputX;
	player.SetVelocity(velocity);

	if (inputX > 0.0f)
	{
		player.SetDirection(1.0f);
	}
	if (inputX < 0.0f)
	{
		player.SetDirection(-1.0f);
	}
}

//*****************************************************************************
// ジャンプ・ダッシュのぼたんをチェック
// ：状態が切り替わったらtureを返す
//*****************************************************************************
static bool CheckJumpAndDash(Player& player)
{
	//ジャンプ
	//地面にいる時だけ
	if (IsJumpPressed() && player.GetIsGround())
	{
		StartJump(player);
		return true;
	}

	//ダッシュ
	//クールタイムが終わっていたら
	if (IsDashPressed() && player.GetDashCDTimer() <= 0.0f)
	{
		StartDash(player);
		return true;
	}

	return false;
}

//*****************************************************************************
// 死亡判定
// ：プレイヤーが死亡していたらtrueを返す
//*****************************************************************************
static bool CheckPlayerDead(const Player& player)
{
	//すでに死亡していた場合
	if (player.GetState() == Player::DEAD)
	{
		//判定しない
		return false;
	}

	// 水分量がなくなった場合
	if (player.GetWater() <= 0.0f)
	{
		return true;
	}

	//フィールドから落下
	if (player.GetPos().y < PLAYER_DEAD_LINE)
	{
		return true;
	}

	if (player.GetPos().y < -5.0f)
	{
		//player.SetPos(XMFLOAT2{0.0f, 0.0f});
	}

	//どの条件にも当てはまらない
	return false;
}

//*****************************************************************************
// 重力加算
//*****************************************************************************
static void ApplyGravity(Player& player)
{
	//ダッシュ中は落ちない
	if (player.GetState() == Player::DASH)
	{
		return;
	}

	XMFLOAT2 velocity = player.GetVelocity();
	velocity.y -= GRAVITY * FRAME_TIME;
	player.SetVelocity(velocity);
}

//*****************************************************************************
// 移動と当たり判定
//*****************************************************************************
static void MoveAndCollide(Player& player)
{
	XMFLOAT2 pos = player.GetPos();
	XMFLOAT2 velocity = player.GetVelocity();
	XMFLOAT2 size = player.GetSize();
	XMFLOAT2 hitPos;
	XMFLOAT2 hitSize;
	int hitTileID = 0;

	pos.x += velocity.x * FRAME_TIME;
	XMFLOAT2 sizeForX{ size.x, size.y - COLLISION_MARGIN };

	//移動中のフィールドとの当たり判定
	if (MapCollision(pos, sizeForX, hitPos, hitSize, hitTileID))
	{
		//当たり判定のあるタイルのID(?)
		switch (hitTileID)
		{
		//テスト用
		case 3://ゴール
			XMFLOAT4 color(0.0f, 0.0f, 0.0f, 1.0f);
			SetFade(40.0f, color, FADE_OUT, SCENE_RESULT);
			break;
		}
			
		//右に移動している
		if (velocity.x > 0.0f)
		{
			pos.x = hitPos.x - hitSize.x / 2 - size.x / 2;
		}
		//左に移動している
		else if (velocity.x < 0.0f)
		{
			pos.x = hitPos.x + hitSize.x / 2 + size.x / 2;
		}

		velocity.x = 0.0f;
	}

	//伸びている体とフィールドの当たり判定
	if (HitTestBody(pos, sizeForX, hitPos, hitSize))
	{
		//右に伸びている
		if (velocity.x > 0.0f)
		{
			pos.x = hitPos.x - hitSize.x / 2 - size.x / 2;
		}
		//左に伸びている
		else if (velocity.x < 0.0f)
		{
			pos.x = hitPos.x + hitSize.x / 2 + size.x / 2;
		}

		velocity.x = 0.0f;
	}

	//スイッチの横の当たり判定（横から押し込めないようにする）
	if (SwitchHitTest(pos, sizeForX, hitPos, hitSize))
	{
		//右に移動している
		if (velocity.x > 0.0f)
		{
			pos.x = hitPos.x - hitSize.x / 2 - size.x / 2;
		}
		//左に移動している
		else if (velocity.x < 0.0f)
		{
			pos.x = hitPos.x + hitSize.x / 2 + size.x / 2;
		}

		velocity.x = 0.0f;
	}

	pos.y += velocity.y * FRAME_TIME;

	bool isLanded = false;//地面と接しているか
	//着地の当たり判定
	if (MapCollision(pos, size, hitPos, hitSize, hitTileID))
	{
		//着地した
		if (velocity.y < 0.0f)
		{
			pos.y = hitPos.y + hitSize.y / 2 + size.y / 2;
			isLanded = true;
		}
		//天井
		else if (velocity.y > 0.0f)
		{
			pos.y = hitPos.y - hitSize.y / 2 - size.y / 2;
		}

		velocity.y = 0.0f;
	}

	//伸びているからだの着地当たり判定
	if (HitTestBody(pos, size, hitPos, hitSize))
	{
		//着地した
		if (velocity.y < 0.0f)
		{
			pos.y = hitPos.y + hitSize.y / 2 + size.y / 2;
			isLanded = true;
		}
		//天井
		else if (velocity.y > 0.0f)
		{
			pos.y = hitPos.y - hitSize.y / 2 - size.y / 2;
		}

		velocity.y = 0.0f;
	}

	//スイッチの着地当たり判定
	if (SwitchHitTest(pos, size, hitPos, hitSize))
	{
		//着地した
		if (velocity.y < 0.0f)
		{
			pos.y = hitPos.y + hitSize.y / 2 + size.y / 2;
			isLanded = true;
		}
		//天井
		else if (velocity.y > 0.0f)
		{
			pos.y = hitPos.y - hitSize.y / 2 - size.y / 2;
		}

		velocity.y = 0.0f;
	}

	player.SetPos(pos);
	player.SetVelocity(velocity);

	if (player.GetState() == Player::DASH)
	{
		return;
	}

	player.SetIsGround(isLanded);

	if (isLanded && player.GetState() == Player::JUMP)
	{
		player.SetState(Player::IDLE);

		player.SetTexFrame(JUMP_LAND_FIRST);
		g_jumpAnimCount = 0;
		g_isLanding = true;
	}
	else if (!isLanded && (player.GetState() == Player::IDLE || player.GetState() == Player::MOVE))
	{
		player.SetState(Player::JUMP);
	}


}

//*****************************************************************************
// 地面と当たっているか調べる
//*****************************************************************************
//static bool HitTestField(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize)
//{
//	for (const TestBlock& block : TEST_BLOCKS)
//	{
//		if (CheckBoxCollider(pos, block.pos, size, block.size))
//		{
//			hitPos = block.pos;
//			hitSize = block.size;
//			return true;
//		}
//	}
//	return false;
//}

static bool MapCollision(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize, int& hitTileID)
{
	return MapCheckCollision(pos, size, hitPos, hitSize, hitTileID);
}

//*****************************************************************************
// 伸びた身体との当たり判定
//*****************************************************************************
bool HitTestBody(const XMFLOAT2& pos, const XMFLOAT2& size, XMFLOAT2& hitPos, XMFLOAT2& hitSize)
{
	for (const DetachedBody& body : detachedBody)
	{
		if (CheckBoxCollider(pos, body.pos, size, body.size))
		{
			hitPos = body.pos;
			hitSize = body.size;
			return true;
		}
	}

	return false;
}

//*****************************************************************************
// 伸びている最中の判定
//*****************************************************************************
static float LimitStretchLength(Player& player, float nextLength)
{
	XMFLOAT2 start = player.GetStretchStart();
	XMFLOAT2 direction = player.GetStretchDirection();
	XMFLOAT2 size = player.GetSize();

	bool horizontal = direction.x != 0.0f;

	// 進行方向を主軸、それと直角の方向を横断軸として扱う
	float startAxis = horizontal ? start.x : start.y;
	float startCross = horizontal ? start.y : start.x;
	float halfAxis = (horizontal ? size.x : size.y) * 0.5f;
	float halfCross = (horizontal ? size.y : size.x) * 0.5f;
	float sign = horizontal ? direction.x : direction.y;

	// 各障害物までの距離で、伸ばせる長さを制限する
	auto limitByBox = [&](const XMFLOAT2& boxPos, const XMFLOAT2& boxSize)
		{
			float boxAxis = horizontal ? boxPos.x : boxPos.y;
			float boxCross = horizontal ? boxPos.y : boxPos.x;
			float boxHalfAxis = (horizontal ? boxSize.x : boxSize.y) * 0.5f;
			float boxHalfCross = (horizontal ? boxSize.y : boxSize.x) * 0.5f;

			// 体の幅から外れた障害物は対象外
			if (std::abs(boxCross - startCross) >= halfCross + boxHalfCross)
			{
				return;
			}

			float forwardDistance = (boxAxis - startAxis) * sign;

			// 始点より後ろにある障害物は対象外
			if (forwardDistance + boxHalfAxis <= -halfAxis)
			{
				return;
			}

			float gap = forwardDistance - boxHalfAxis - halfAxis;

			nextLength = (std::min)(nextLength, (std::max)(0.0f, gap));
		};

	//for (const TestBlock& block : TEST_BLOCKS)
	//{
	//	limitByBox(block.pos, block.size);
	//}

	for (const DetachedBody& body : detachedBody)
	{
		limitByBox(body.pos, body.size);
	}

	return nextLength;
}

//*****************************************************************************
// 敵と当たっているか調べる
//*****************************************************************************
static bool HitEnemy(const XMFLOAT2& pos, const XMFLOAT2& size)
{
	//エネミー配列の先頭アドレスを受け取る
	Enemy* const* pEnemy = GetEnemy();

	//配列の全要素を順番に調べる
	for (int i = 0; i < ENEMY_MAX; i++)
	{
		//使われていない（nullptr）場所は飛ばす
		if (pEnemy[i] == nullptr)
		{
			continue;
		}

		//当たり判定チェック
		if (CheckBoxCollider(pos, pEnemy[i]->GetPos(), size, pEnemy[i]->GetScale()))
		{
			//当たった
			return true;
		}
	}

	//当たっていない
	return false;
}

//*****************************************************************************
// 無敵関数
//*****************************************************************************
static void UpdateDamage(Player& player)
{
	g_invincibleTimer =	(std::max)(0.0f, g_invincibleTimer - FRAME_TIME);

	//無敵の時
	//if (g_invincibleTimer > 0.0f)
	//{
	//	//残り時間を減らす
	//	g_invincibleTimer = (std::max)(0.0f, g_invincibleTimer - FRAME_TIME);

	//	return;
	//}

	////無敵ではない時
	//if (HitEnemy(player.GetPos(), player.GetSize()))
	//{
	//	//ダメージ処理

	//	g_invincibleTimer = INVINCIBLE_TIME;
	//}
}

//*****************************************************************************
// プレイヤーの座標を取得
//*****************************************************************************
const XMFLOAT2& PlayerGetPos()
{
	return g_player->GetPos();
}

//*****************************************************************************
// 特殊移動開始用の関数
//*****************************************************************************
static void StartStretch(Player& player)
{
	player.SetStretchStart(player.GetPos());
	player.SetStretchTip(player.GetStretchStart());
	player.SetCurLength(0.0f);
	player.SetVelocity(XMFLOAT2{ 0.0f, 0.0f });
}

//*****************************************************************************
// 先端の座標計算用関数
//*****************************************************************************
static void UpdateStretchTip(Player& player, const XMFLOAT2& direction)
{
	const XMFLOAT2 start = player.GetStretchStart();
	const float length = player.GetCurLength();

	player.SetStretchTip(XMFLOAT2{ start.x + direction.x * length,start.y + direction.y * length });
}

//*****************************************************************************
// 跡を出す関数
//*****************************************************************************
static void SpaenTrail(const XMFLOAT2& pos, const XMFLOAT2& size,  float direction)
{
	for (int i = 0; i < TRAIL_MAX; i++)
	{
		//空いている枠が見つかった
		if (!g_trails[i].used)
		{
			g_trails[i].used = true;
			g_trails[i].pos = pos;
			g_trails[i].size = size;
			g_trails[i].direction = direction;
			g_trails[i].life = TRAIL_LIFE;

			return;
		}
	}
}

//*****************************************************************************
// 跡の更新
//*****************************************************************************
static void UpdateTrails()
{
	for (int i = 0; i < TRAIL_MAX; i++)
	{
		//使っていない枠は飛ばす
		if (!g_trails[i].used)
		{
			continue;
		}

		//1フレーム分の体力を減らす
		g_trails[i].life -= FRAME_TIME;

		if (g_trails[i].life <= 0.0f)
		{
			g_trails[i].used = false;
		}
	}
}

//*****************************************************************************
// 跡の描画
//*****************************************************************************
static void DrawTrails()
{
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &g_effectTexture);

	for (int i = 0; i < TRAIL_MAX; i++)
	{
		if (!g_trails[i].used)
		{
			continue;
		}

		//残り時間の割合を透明度にする
		float alpha = g_trails[i].life / TRAIL_LIFE;

		XMFLOAT2 drawSize{ g_trails[i].size.x * g_trails[i].direction, -g_trails[i].size.y};

		DrawSpriteEx(g_trails[i].pos, drawSize, XMFLOAT4(1, 1, 1, alpha), TRAIL_FRAME, 3, 3);
	}
}

//*****************************************************************************
// プレイヤー情報の取得
//*****************************************************************************
Player* GetPlayer()
{
	//g_playerにPlayerが入っているか確認する
	if (g_player.has_value())
	{
		//*g_playerで中身のPlayerを取り出して、&でそのアドレス（Player*）にする
		return &(*g_player);
	}
	//まだemplaceされていない（空っぽ）ならnullptrを返す
	return nullptr;
}

//*****************************************************************************
// プレイヤーのダメージ処理
//*****************************************************************************
// ダメージ後に処理がある用にbool型
bool PlayerTakeDamage(float damage)
{
	// ガード処理
	if (!g_player || damage <= 0.0f) return false;

	Player& player = *g_player;

	// 死亡中または無敵中
	if (player.GetState() == Player::DEAD || g_invincibleTimer > 0.0f) return false; 

	player.SetWater(player.GetWater() - damage);
	g_invincibleTimer = INVINCIBLE_TIME;

	return true;
}

//*****************************************************************************
// プレイヤ回復(アイテムでの) 
//*****************************************************************************
void PlayerCollectItem(int itemType)
{
    if (!g_player)
	{
		return;
	}

	if (itemType == MUSHROOM)
	{
		g_player->SetPoisonCount(POISON_COUNT);
		g_player->SetPoisonDamage(POISON_DAMAGE);
		g_player->SetPoisonTimer(0.0f);
   }

	// 水分回復。上限はSetWaterで制限される
	g_player->SetWater(g_player->GetWater() + 20.0f);

	// アイテムに応じた変形
	PlayerTransform(itemType);
}


//*****************************************************************************
// プレイヤ判定の描画　
//*****************************************************************************
// これはマジ気にしないで大丈夫です。
static void DrawCollisionDebug(const Player& player)
{
	auto* context = Direct3D_GetDeviceContext();

	// 単色描画用の白いテクスチャ
	const unsigned int pixel = 0xffffffffu;

	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = 1;
	desc.Height = 1;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA data{};
	data.pSysMem = &pixel;
	data.SysMemPitch = sizeof(pixel);

	ID3D11Texture2D* texture = nullptr;
	auto* device = Direct3D_GetDevice();

	if (FAILED(device->CreateTexture2D(&desc, &data, &texture)))
	{
		return;
	}

	ID3D11ShaderResourceView* whiteTexture = nullptr;
	HRESULT hr = device->CreateShaderResourceView(
		texture, nullptr, &whiteTexture
	);
	texture->Release();

	if (FAILED(hr)) return;

	// 元のテクスチャを保存
	ID3D11ShaderResourceView* previousTexture = nullptr;
	context->PSGetShaderResources(0, 1, &previousTexture);
	context->PSSetShaderResources(0, 1, &whiteTexture);
	SetBlendState(BLENDSTATE_ALFA);

	auto drawBox = [](const XMFLOAT2& pos,
		const XMFLOAT2& size,
		const XMFLOAT4& color)
		{
			constexpr float line = 0.025f;

			DrawSprite(
				XMFLOAT2{ pos.x, pos.y + size.y * 0.5f },
				XMFLOAT2{ size.x, line }, color
			);
			DrawSprite(
				XMFLOAT2{ pos.x, pos.y - size.y * 0.5f },
				XMFLOAT2{ size.x, line }, color
			);
			DrawSprite(
				XMFLOAT2{ pos.x - size.x * 0.5f, pos.y },
				XMFLOAT2{ line, size.y }, color
			);
			DrawSprite(
				XMFLOAT2{ pos.x + size.x * 0.5f, pos.y },
				XMFLOAT2{ line, size.y }, color
			);
		};

	const XMFLOAT2 pos = player.GetPos();
	const XMFLOAT2 size = player.GetSize();

	// 地形：緑、プレイヤーと重なっていたら赤
	for (const TILE& tile : GetTiles())
	{
		if (!tile.use || !TileIsSolid(tile.txt + 1))
		{
			continue;
		}

		bool overlap = CheckBoxCollider(
			pos, tile.pos, size, tile.size
		);

		drawBox(
			tile.pos, tile.size,
			overlap
			? XMFLOAT4{ 1, 0, 0, 1 }
			: XMFLOAT4{ 0, 1, 0, 1 }
		);
	}

	// 切り離した体：紫
	for (const DetachedBody& body : detachedBody)
	{
		drawBox(body.pos, body.size, XMFLOAT4{ 1, 0, 1, 1 });
	}

	// プレイヤー：水色
	drawBox(pos, size, XMFLOAT4{ 0, 1, 1, 1 });

	// 元のテクスチャに戻す
	context->PSSetShaderResources(0, 1, &previousTexture);

	if (previousTexture) previousTexture->Release();
	whiteTexture->Release();
}

//*****************************************************************************
// プレイヤの毒状態　
//*****************************************************************************
void PlayerPoisonUpdate()
{
	Player& player = *g_player;// プレイヤー取得

	float timer;// 変更後タイマー

	
	if ((player.GetPoisonCount() != 0) && (player.GetPoisonTimar() <= 0.0f))
	{	// 条件に当てはまる際毒ダメージ処理

		// カウントを１減らす
		player.SetPoisonCount(player.GetPoisonCount() - 1);

		// ダメージ処理
		if ((player.GetHp() - player.GetPoisonDamage()) > 0.0f)
		{
			PlayerTakeDamage(player.GetPoisonDamage());
		}
		
		// プレイヤーがやられたら
		if (player.GetHp() <= 0.0f)
		{
			PlayerTakeDamage(player.GetPoisonDamage());
			player.SetPoisonCount(0);
			player.SetPoisonDamage(0.0f);
			player.SetPoisonTimer(0.0f);

			return;
		}

		// 毒の回数が0になった場合
		if (player.GetPoisonCount() == 0)
		{
			player.SetPoisonDamage(0.0f);
			player.SetPoisonTimer(0.0f);
			return;
		}

		// クールタイムを元に
		player.SetPoisonTimer(POISON_COOLTIME);
	}
	else if ((player.GetPoisonCount() == 0) && (player.GetPoisonTimar() <= 0.0f))
	{	// 毒が終わったら

		player.SetPoisonDamage(0.0f);
		player.SetPoisonTimer(0.0f);
	}

	// タイマー減らし
	if (player.GetPoisonDamage() != 0.0f)
	{
		timer = (std::max)(0.0f, player.GetPoisonTimar() - FRAME_TIME);

		if (timer > 0.0f)
		{
			player.SetPoisonTimer(timer);
		}
		else
		{
			player.SetPoisonTimer(0.0f);
		}
	}
}