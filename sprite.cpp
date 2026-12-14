
//sprite.cpp

#include "sprite.h"
#include <algorithm>

//グローバル変数
static constexpr int NUM_VERTEX = 6; // 使用できる最大頂点数
static ID3D11Buffer* g_pVertexBuffer = nullptr; // 頂点バッファ
// 注意！初期化で外部から設定されるもの。Release不要。
static ID3D11Device* g_pDevice = nullptr;
static ID3D11DeviceContext* g_pContext = nullptr;


//----------------------------
//スプライト初期化
//----------------------------
void		InitializeSprite()
{
	g_pDevice = Direct3D_GetDevice();

	// 頂点バッファ生成
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(Vertex3D) * NUM_VERTEX;//<<<<<<<格納する最大頂点数
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	g_pDevice->CreateBuffer(&bd, NULL, &g_pVertexBuffer);
}

//----------------------------
//スプライト終了
//----------------------------
void		FinalizeSprite()
{
	g_pVertexBuffer->Release();	//頂点バッファの解放
}


//=====================================
//スプライト描画
//=====================================
void DrawSprite(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col)
{
	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
	Vertex3D* v = (Vertex3D*)msr.pData;

	// 半分のサイズを先に計算しておく(見やすくするため)
	float hw = size.x * 0.5f;  // 横の半分
	float hh = size.y * 0.5f;  // 縦の半分

	// Y上向きの世界なので、v[0],v[1]を「上」、v[2],v[3]を「下」にする
	// 並び順:左上 → 右上 → 左下 → 右下(これで時計回りの表向きになる)
	v[0].position = { pos.x - hw, pos.y + hh, 0.0f };  // 左上
	v[0].color = col;
	v[0].texCoord = { 0.0f, 0.0f };                    // テクスチャの左上

	v[1].position = { pos.x + hw, pos.y + hh, 0.0f };  // 右上
	v[1].color = col;
	v[1].texCoord = { 1.0f, 0.0f };                    // テクスチャの右上

	v[2].position = { pos.x - hw, pos.y - hh, 0.0f };  // 左下
	v[2].color = col;
	v[2].texCoord = { 0.0f, 1.0f };                    // テクスチャの左下

	v[3].position = { pos.x + hw, pos.y - hh, 0.0f };  // 右下
	v[3].color = col;
	v[3].texCoord = { 1.0f, 1.0f };                    // テクスチャの右下

	g_pContext->Unmap(g_pVertexBuffer, 0);

	UINT stride = sizeof(Vertex3D);
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	g_pContext->Draw(4, 0);
}

void DrawSpriteCrop(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col, float texRight)
{
	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	texRight = (std::clamp)(texRight, 0.0f, 1.0f);

	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
	Vertex3D* v = (Vertex3D*)msr.pData;

	const float hw = size.x * 0.5f;
	const float hh = size.y * 0.5f;

	v[0].position = { pos.x - hw, pos.y + hh, 0.0f };
	v[0].color = col;
	v[0].texCoord = { 0.0f, 0.0f };

	v[1].position = { pos.x + hw, pos.y + hh, 0.0f };
	v[1].color = col;
	v[1].texCoord = { texRight, 0.0f };

	v[2].position = { pos.x - hw, pos.y - hh, 0.0f };
	v[2].color = col;
	v[2].texCoord = { 0.0f, 1.0f };

	v[3].position = { pos.x + hw, pos.y - hh, 0.0f };
	v[3].color = col;
	v[3].texCoord = { texRight, 1.0f };

	g_pContext->Unmap(g_pVertexBuffer, 0);

	UINT stride = sizeof(Vertex3D);
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	g_pContext->Draw(4, 0);
}

void DrawSpriteCropUV(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col,
  float texLeft, float texRight, float texTop, float texBottom)
{
	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

  texLeft = (std::clamp)(texLeft, 0.0f, 1.0f);
	texRight = (std::clamp)(texRight, texLeft, 1.0f);
	texTop = (std::clamp)(texTop, 0.0f, 1.0f);
	texBottom = (std::clamp)(texBottom, texTop, 1.0f);

	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
	Vertex3D* v = (Vertex3D*)msr.pData;

	const float hw = size.x * 0.5f;
	const float hh = size.y * 0.5f;

	v[0].position = { pos.x - hw, pos.y + hh, 0.0f };
	v[0].color = col;
   v[0].texCoord = { texLeft, texTop };
	v[1].position = { pos.x + hw, pos.y + hh, 0.0f };
	v[1].color = col;
	v[1].texCoord = { texRight, texTop };
	v[2].position = { pos.x - hw, pos.y - hh, 0.0f };
	v[2].color = col;
    v[2].texCoord = { texLeft, texBottom };
	v[3].position = { pos.x + hw, pos.y - hh, 0.0f };
	v[3].color = col;
	v[3].texCoord = { texRight, texBottom };

	g_pContext->Unmap(g_pVertexBuffer, 0);

	UINT stride = sizeof(Vertex3D);
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	g_pContext->Draw(4, 0);
}

void	DrawSpriteEx(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col, int bno, int wc, int hc, float texW, float texH)
{

	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	// 頂点バッファをロックする
	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);

	// 頂点バッファへの仮想ポインタを取得
	Vertex3D* v = (Vertex3D*)msr.pData;

	//ブロックの縦横サイズを計算
	float w = 1.0f / wc;
	float h = 1.0f / hc;
	//bnoの左上のテクスチャ座標を計算
	float x = (bno % wc) * w;
	float y = (bno / wc) * h;

	//画像の大きさが渡されたときだけ、隣のコマのにじみ対策をする
	//（ 0 のまま＝渡されていないときは何もしない）
	if (texW > 0.0f && texH > 0.0f)
	{
		const float INSET_PIXEL_X = 0.0f;
		const float INSET_PIXEL_Y = 2.0f;   // 線が残るなら 3.0f に

		float insetU = INSET_PIXEL_X / texW;   // ピクセル → UV に変換
		float insetV = INSET_PIXEL_Y / texH;
		x += insetU;            // 左端を右へ（今は 0 なので動かない）
		y += insetV;            // 上端を下へ
		w -= insetU * 2.0f;     // 幅（今は変わらない）
		h -= insetV * 2.0f;     // 高さを上下の分だけ狭める
	}

	// 指定の位置に指定のサイズ、色の四角形を描画する /////////テクスチャ追加
	v[0].position = { pos.x - (size.x / 2), pos.y - (size.y / 2), 0.0f };
	v[0].color = col;
	v[0].texCoord = { x, y };

	v[1].position = { pos.x + (size.x / 2), pos.y - (size.y / 2), 0.0f };
	v[1].color = col;
	v[1].texCoord = { x + w, y };

	v[2].position = { pos.x - (size.x / 2), pos.y + (size.y / 2), 0.0f };
	v[2].color = col;
	v[2].texCoord = { x, y + h };

	v[3].position = { pos.x + (size.x / 2), pos.y + (size.y / 2), 0.0f };
	v[3].color = col;
	v[3].texCoord = { x + w, y + h };


	// 頂点バッファのロックを解除
	g_pContext->Unmap(g_pVertexBuffer, 0);

	// 頂点バッファを描画パイプラインに設定
	UINT stride = sizeof(Vertex3D);//頂点１つあたりのサイズを指定
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	// プリミティブトポロジ設定　ポリゴンの描画ルール的なもの
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// ポリゴン描画命令発行
	g_pContext->Draw(4, 0);//表示に使用する頂点数を指定


}

void	DrawSpriteScroll(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col,
	XMFLOAT2 texcoord)
{

	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	// 頂点バッファをロックする
	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);

	// 頂点バッファへの仮想ポインタを取得
	Vertex3D* v = (Vertex3D*)msr.pData;

	// 指定の位置に指定のサイズ、色の四角形を描画する /////////テクスチャ追加
	//v[0].position = { pos.x - (size.x / 2), pos.y - (size.y / 2), 0.0f };
	v[0].position = { pos.x - size.x / 2, pos.y + size.y / 2, 0.0f };
	v[0].color = col;
	v[0].texCoord = { texcoord.x, texcoord.y };

	//v[1].position = { pos.x + (size.x / 2), pos.y - (size.y / 2), 0.0f };
	v[1].position = { pos.x + size.x / 2, pos.y + size.y / 2, 0.0f };
	v[1].color = col;
	v[1].texCoord = { 1.0f + texcoord.x, texcoord.y };

	//v[2].position = { pos.x - (size.x / 2), pos.y + (size.y / 2), 0.0f };
	v[2].position = { pos.x - size.x / 2, pos.y - size.y / 2, 0.0f };
	v[2].color = col;
	v[2].texCoord = { texcoord.x, 1.0f + texcoord.y };

	// v[3].position = { pos.x + (size.x / 2), pos.y + (size.y / 2), 0.0f };
	v[3].position = { pos.x + size.x / 2, pos.y - size.y / 2, 0.0f };
	v[3].color = col;
	v[3].texCoord = { 1.0f + texcoord.x, 1.0f + texcoord.y };


	// 頂点バッファのロックを解除
	g_pContext->Unmap(g_pVertexBuffer, 0);

	// 頂点バッファを描画パイプラインに設定
	UINT stride = sizeof(Vertex3D);//頂点１つあたりのサイズを指定
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	// プリミティブトポロジ設定　ポリゴンの描画ルール的なもの
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// ポリゴン描画命令発行
	g_pContext->Draw(4, 0);//表示に使用する頂点数を指定}
}


void	DrawSpriteExRotation(XMFLOAT2 pos, XMFLOAT2 size, XMFLOAT4 col, int bno, int wc, int hc, float radian)
{

	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	// 頂点バッファをロックする
	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);

	// 頂点バッファへの仮想ポインタを取得
	Vertex3D* v = (Vertex3D*)msr.pData;

	//ブロックの縦横サイズを計算
	float w = 1.0f / wc;
	float h = 1.0f / hc;
	//bnoの左上のテクスチャ座標を計算
	float x = (bno % wc) * w;
	float y = (bno / wc) * h;

	// 指定の位置に指定のサイズ、色の四角形を描画する /////////テクスチャ追加
	v[0].position = { -(size.x / 2), -(size.y / 2), 0.0f };
	v[0].color = col;
	v[0].texCoord = { x, y };

	v[1].position = { (size.x / 2), -(size.y / 2), 0.0f };
	v[1].color = col;
	v[1].texCoord = { x + w, y };

	v[2].position = { -(size.x / 2), (size.y / 2), 0.0f };
	v[2].color = col;
	v[2].texCoord = { x, y + h };

	v[3].position = { (size.x / 2), (size.y / 2), 0.0f };
	v[3].color = col;
	v[3].texCoord = { x + w, y + h };

	//回転処理
	float co = cosf(radian);
	float si = sinf(radian);
	for (int i = 0; i < 4; i++)
	{
		float x = v[i].position.x;
		float y = v[i].position.y;
		v[i].position.x = (x * co - y * si) + pos.x;//回転させてから表示位置まで平行移動
		v[i].position.y = (x * si + y * co) + pos.y;//
	}


	// 頂点バッファのロックを解除
	g_pContext->Unmap(g_pVertexBuffer, 0);

	// 頂点バッファを描画パイプラインに設定
	UINT stride = sizeof(Vertex3D);//頂点１つあたりのサイズを指定
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	// プリミティブトポロジ設定　ポリゴンの描画ルール的なもの
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// ポリゴン描画命令発行
	g_pContext->Draw(4, 0);//表示に使用する頂点数を指定


}




void DrawSpriteAq(XMFLOAT2 pos, XMFLOAT2 size,
	XMFLOAT4 col, int bno, int wc, int hc)
{

	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	// 頂点バッファをロックする
	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);

	// 頂点バッファへの仮想ポインタを取得
	Vertex3D* v = (Vertex3D*)msr.pData;

	//ブロックの縦横サイズを計算
	float w = 1.0f / wc;
	float h = 1.0f / hc;
	//bnoの左上のテクスチャ座標を計算
	float x = (bno % wc) * w;
	float y = (bno / wc) * h;

	// 指定の位置に指定のサイズ、色の四角形を描画する /////////テクスチャ追加
	v[0].position = { pos.x - size.x / 2,pos.y + size.y / 2, 0.0f};	
	v[0].color = col;
	v[0].texCoord = { x, y };

	v[1].position = { pos.x + size.x / 2,pos.y + size.y / 2, 0.0f };
	v[1].color = col;
	v[1].texCoord = { x + w, y };

	v[2].position = { pos.x - size.x / 2,pos.y - size.y / 2, 0.0f };
	v[2].color = col;
	v[2].texCoord = { x, y + h };

	v[3].position = { pos.x + size.x / 2,pos.y - size.y / 2, 0.0f };
	v[3].color = col;
	v[3].texCoord = { x + w, y + h };


	// 頂点バッファのロックを解除
	g_pContext->Unmap(g_pVertexBuffer, 0);

	// 頂点バッファを描画パイプラインに設定
	UINT stride = sizeof(Vertex3D);//頂点１つあたりのサイズを指定
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	// プリミティブトポロジ設定　ポリゴンの描画ルール的なもの
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// ポリゴン描画命令発行
	g_pContext->Draw(4, 0);//表示に使用する頂点数を指定


}


void DrawSprite(XMFLOAT2 size, XMFLOAT4 col, int bno, int wc, int hc)
{

	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	// 頂点バッファをロックする
	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);

	// 頂点バッファへの仮想ポインタを取得
	Vertex3D* v = (Vertex3D*)msr.pData;

	//ブロックの縦横サイズを計算
	float w = 1.0f / wc;
	float h = 1.0f / hc;
	//bnoの左上のテクスチャ座標を計算
	float x = (bno % wc) * w;
	float y = (bno / wc) * h;

	// 指定の位置に指定のサイズ、色の四角形を描画する /////////テクスチャ追加
	v[0].position = { -(size.x / 2), (size.y / 2), 0.0f };
	v[0].color = col;
	v[0].texCoord = { x, y };

	v[1].position = { (size.x / 2), (size.y / 2), 0.0f };
	v[1].color = col;
	v[1].texCoord = { x + w, y };

	v[2].position = { -(size.x / 2), -(size.y / 2), 0.0f };
	v[2].color = col;
	v[2].texCoord = { x, y + h };

	v[3].position = { (size.x / 2), -(size.y / 2), 0.0f };
	v[3].color = col;
	v[3].texCoord = { x + w, y + h };


	// 頂点バッファのロックを解除
	g_pContext->Unmap(g_pVertexBuffer, 0);

	// 頂点バッファを描画パイプラインに設定
	UINT stride = sizeof(Vertex3D);//頂点１つあたりのサイズを指定
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	// プリミティブトポロジ設定　ポリゴンの描画ルール的なもの
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// ポリゴン描画命令発行
	g_pContext->Draw(4, 0);//表示に使用する頂点数を指定


}



void DrawSpriteTxt(XMFLOAT2 pos, XMFLOAT2 size, float tx, float ty, float ts)
{

	g_pDevice = Direct3D_GetDevice();
	g_pContext = Direct3D_GetDeviceContext();

	// 頂点バッファをロックする
	D3D11_MAPPED_SUBRESOURCE msr;
	g_pContext->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);

	// 頂点バッファへの仮想ポインタを取得
	Vertex3D* v = (Vertex3D*)msr.pData;

	// 指定の位置に指定のサイズ、色の四角形を描画する /////////テクスチャ追加
	v[0].position = { pos.x - (size.x / 2), pos.y - (size.y / 2), 0.0f };
	v[0].color = { 1.0f,1.0f, 1.0f,1.0f };;
	v[0].texCoord = { tx,	ty };

	v[1].position = { pos.x + (size.x / 2), pos.y - (size.y / 2), 0.0f };
	v[1].color = { 1.0f,1.0f, 1.0f,1.0f };;
	v[1].texCoord = { tx + ts,	ty };

	v[2].position = { pos.x - (size.x / 2), pos.y + (size.y / 2), 0.0f };
	v[2].color = { 1.0f,1.0f, 1.0f,1.0f };;
	v[2].texCoord = { tx,		ty + ts };

	v[3].position = { pos.x + (size.x / 2), pos.y + (size.y / 2), 0.0f };
	v[3].color = { 1.0f,1.0f, 1.0f,1.0f };;
	v[3].texCoord = { tx + ts,	ty + ts };




	// 頂点バッファのロックを解除
	g_pContext->Unmap(g_pVertexBuffer, 0);

	// 頂点バッファを描画パイプラインに設定
	UINT stride = sizeof(Vertex3D);//頂点１つあたりのサイズを指定
	UINT offset = 0;
	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	// プリミティブトポロジ設定　ポリゴンの描画ルール的なもの
	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	// ポリゴン描画命令発行
	g_pContext->Draw(4, 0);//表示に使用する頂点数を指定

}

void DrawSpriteUV(XMFLOAT2 pos,XMFLOAT2 size,XMFLOAT4 color,XMFLOAT2 uvMin,XMFLOAT2 uvMax,float radian)
{
	g_pContext = Direct3D_GetDeviceContext();

	D3D11_MAPPED_SUBRESOURCE msr{};

	HRESULT hr = g_pContext->Map(g_pVertexBuffer,0,D3D11_MAP_WRITE_DISCARD,0,&msr);

	if (FAILED(hr))	return;
	
	Vertex3D* v = static_cast<Vertex3D*>(msr.pData);

	float halfWidth = size.x * 0.5f;
	float halfHeight = size.y * 0.5f;

	// 左上
	v[0].position = {pos.x - halfWidth, pos.y + halfHeight, 0.0f};
	v[0].color = color;
	v[0].texCoord = { uvMin.x, uvMin.y };

	// 右上
	v[1].position = {pos.x + halfWidth, pos.y + halfHeight, 0.0f};
	v[1].color = color;
	v[1].texCoord = { uvMax.x, uvMin.y };

	// 左下
	v[2].position = {pos.x - halfWidth, pos.y - halfHeight, 0.0f};
	v[2].color = color;
	v[2].texCoord = { uvMin.x, uvMax.y };

	// 右下
	v[3].position = {pos.x + halfWidth, pos.y - halfHeight, 0.0f};
	v[3].color = color;
	v[3].texCoord = { uvMax.x, uvMax.y };

	float cos = std::cos(radian);
	float sin = std::sin(radian);

	for (int i = 0; i < 4; ++i)
	{
		float x = v[i].position.x - pos.x;
		float y = v[i].position.y - pos.y;

		v[i].position.x = pos.x + x * cos - y * sin;
		v[i].position.y = pos.y + x * sin + y * cos;
	}

	g_pContext->Unmap(g_pVertexBuffer, 0);

	UINT stride = sizeof(Vertex3D);
	UINT offset = 0;

	g_pContext->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset);

	g_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	g_pContext->Draw(4, 0);


}