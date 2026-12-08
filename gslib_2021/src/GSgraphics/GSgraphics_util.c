/******************************************************************************
* File Name : GSgraphics_util.cpp                Ver : 1.00  Date : 2025-08-14
*
* Description :
*
*		グラフィック系ユーティリティ　ヘッダファイル．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include "GSgraphics_util.h"

/****** データ宣言 ***********************************************************/

/* スプライト用頂点データ構造体 */
typedef struct {
	GSvector2	position;	/* 頂点座標			*/
	GSvector2	texcoord;	/* テクスチャ座標	*/
} GSspriteVertex;

/****** 変数宣言 *************************************************************/

/* ２Ｄスプライト(インスタンシング描画）の頂点バッファ */
static GLuint s_Sprite2DInstancedVertexBuffer = 0;
/* ２Ｄスプライト(インスタンシング描画）の頂点配列オブジェクト */
static GLuint s_Sprite2DInstancedVertexArray = 0;

/* ３Ｄスプライト(インスタンシング描画）の頂点バッファ */
static GLuint s_Sprite3DInstancedVertexBuffer = 0;
/* ３Ｄスプライト(インスタンシング描画）の頂点配列オブジェクト */
static GLuint s_Sprite3DInstancedVertexArray = 0;

/*=============================================================================
*
* Purpose : ２Ｄスプライトの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSprite2D
(
	GSuint				textureID,			// テクスチャID
	const GSvector2*	translation,		// 平行移動量
	const GSrect*		sourceRect,			// テクスチャ内の位置
	const GSvector2*	pivot,				// スプライトの中心位置
	const GScolor*		color,				// カラー
	const GSvector2*	scaling,			// スケール値
	GSfloat				rotation			// 回転角度
)
{
	GScolor currentColor;
	GLsizei	texWidth;
	GLsizei	texHeight;
	GLfloat	width;
	GLfloat	height;
	GSrect texCoord = { 0.0f, 0.0f, 1.0f, 1.0f };

	// 各種レンダリングステートの退避
	glPushAttrib( GL_ENABLE_BIT );
	// ライティングを無効にする
	glDisable( GL_LIGHTING );
	// ｚバッファを無効にする
	glDisable( GL_DEPTH_TEST );
	// 面カリングを無効にする
	glDisable( GL_CULL_FACE );

	// カレントカラーを取得する
	glGetFloatv( GL_CURRENT_COLOR, (float*)&currentColor);

	// 透視変換行列の退避
	glMatrixMode( GL_PROJECTION );
	glPushMatrix();
	// ビューポートの取得
	int viewport[4];
	glGetIntegerv( GL_VIEWPORT, viewport );
	// 正射影の変換行列を設定
	glLoadIdentity();
	gluOrtho2D( 0.0f, (float)viewport[2], (float)viewport[3], 0.0f );

	// モデルビュー変換行列の退避
	glMatrixMode( GL_MODELVIEW );
	glPushMatrix();
	// 変換行列の初期化
	glLoadIdentity();

	// 平行移動量の設定を行う
	if ( translation != NULL )
	{
		glTranslatef( translation->x, translation->y, 0.0f );
	}
	// 回転角度の設定を行う
	glRotatef(rotation, 0.0f, 0.0f, 1.0f);
	// 拡大縮小を行う
	if ( scaling != NULL)
	{
		glScalef( scaling->x, scaling->y, 0.0f );
	}
	// 中心位置の補正を行う
	if ( pivot != NULL)
	{
		glTranslatef( -pivot->x, -pivot->y, 0 );
	}
	// 頂点カラーの設定
	if ( color != NULL)
	{
		glColor4f( color->r, color->g, color->b, color->a );
	}
	// テクスチャをバインドする
	glActiveTexture(GL_TEXTURE0);
	gsBindTexture( textureID );

	// バインド中のテクスチャの幅と高さを取得
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH,  &texWidth);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &texHeight);
	width  = (GLfloat)texWidth;
	height = (GLfloat)texHeight;
	if ( sourceRect != NULL )
	{
		// テクスチャ座標の計算を行う
		texCoord.left   = sourceRect->left   / width;
		texCoord.top    = sourceRect->top    / height;
		texCoord.right  = sourceRect->right  / width;
		texCoord.bottom = sourceRect->bottom / height;
		// 四角形の幅と高さを求める
		width  = ABS(sourceRect->right  - sourceRect->left);
		height = ABS(sourceRect->bottom - sourceRect->top);
	}
	// 四角形の描画
	glBegin( GL_QUADS );
		glTexCoord2f(texCoord.left, texCoord.top);
		glVertex2f(0.0f, 0.0f);
		glTexCoord2f(texCoord.left, texCoord.bottom);
		glVertex2f(0.0f, height);
		glTexCoord2f(texCoord.right, texCoord.bottom);
		glVertex2f(width, height);
		glTexCoord2f(texCoord.right, texCoord.top);
		glVertex2f(width, 0.0f);
	glEnd();
	// テクスチャのバインド解除
	gsUnbindTexture(textureID);
	// モデルビュー変換行列を復帰
	glPopMatrix();
	// 透視変換行列を復帰
	glMatrixMode( GL_PROJECTION );
	glPopMatrix();
	// モデルビュー変換行列に設定
	glMatrixMode( GL_MODELVIEW );
	// カレントカラーを復帰する
	glColor4fv( (float*)&currentColor );
	// レンダリングステートの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : ３Ｄスプライト（ビルボード）の描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSprite3D
(
	GSuint				textureID,			// テクスチャＩＤ
	const GSvector3*	translation,		// 平行移動量
	const GSrect*		spriteRect,			// スプライトの矩形
	const GSrect*		sourceRect,			// テクスチャ内の位置
	const GScolor*		color,				// カラー
	const GSvector2*	scaling,			// スケール値
	GSfloat				rotation			// 回転角度
)
{
	GScolor currentColor;
	GSmatrix4 matView;
	GLsizei	texWidth;
	GLsizei texHeight;
	GSrect texCoord = { 0.0f, 0.0f, 1.0f, 1.0f };

	// 各種レンダリングモードの退避
	glPushAttrib(GL_ENABLE_BIT);
	// 面カリングを無効にする
	glDisable(GL_CULL_FACE);
	// カレントカラーを取得する
	glGetFloatv(GL_CURRENT_COLOR, (GLfloat*)&currentColor);

	// モデルビュー変換行列の退避
	glMatrixMode( GL_MODELVIEW );
	glPushMatrix();
	// 平行移動量の設定を行う
	if ( translation != NULL )
	{
		glTranslatef(translation->x, translation->y, translation->z);
	}
	// 視野変換行列を取得する
	glGetFloatv(GL_MODELVIEW_MATRIX, (float*)&matView);
	// ビルボード処理用の変換行列を作成
	matView.m[3][0] = 0;
	matView.m[3][1] = 0;
	matView.m[3][2] = 0;
	gsMatrix4Transpose(&matView, &matView);
	// ビルボード処理用の変換行列を設定する
	glMultMatrixf((float*)&matView);
	// 回転角度の設定を行う */
	glRotatef(rotation, 0.0f, 0.0f, 1.0f);
	// 拡大縮小を行う
	if ( scaling != NULL )
	{
		glScalef(scaling->x, scaling->y, 1.0f);
	}
	// 頂点カラーの設定
	if ( color != NULL )
	{
		glColor4f(color->r, color->g, color->b, color->a);
	}
	// テクスチャをバインドする
	glActiveTexture(GL_TEXTURE0);
	gsBindTexture(textureID);
	// バインド中のテクスチャの幅と高さを取得
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH,  &texWidth );
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &texHeight);
	if ( sourceRect != NULL )
	{
		// テクスチャ座標の計算を行う
		texCoord.left   = sourceRect->left   / texWidth;
		texCoord.top    = sourceRect->top    / texHeight;
		texCoord.right  = sourceRect->right  / texWidth;
		texCoord.bottom = sourceRect->bottom / texHeight;
	}
	// 四角形の描画 
	glBegin( GL_QUADS );
		glNormal3f(0.0f, 0.0f, 1.0f);
		glTexCoord2f(texCoord.left, texCoord.top);
		glVertex2f(spriteRect->left, spriteRect->top);
		glTexCoord2f(texCoord.left, texCoord.bottom);
		glVertex2f(spriteRect->left, spriteRect->bottom);
		glTexCoord2f(texCoord.right, texCoord.bottom);
		glVertex2f(spriteRect->right, spriteRect->bottom);
		glTexCoord2f(texCoord.right, texCoord.top);
		glVertex2f(spriteRect->right, spriteRect->top);
	glEnd();
	// テクスチャのバインド解除
	gsUnbindTexture(textureID);
	// モデルビュー変換行列を復帰
	glPopMatrix();
	// カレントカラーを復帰する
	glColor4fv((GLfloat*)&currentColor);
	// レンダリングモードの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : ３Ｄスプライトの描画．(シェーダー用）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSprite3DEx
(
	GSuint				textureID,			// テクスチャＩＤ
	const GSrect*		spriteRect,			// スプライトの矩形
	const GSrect*		sourceRect			// テクスチャ内の位置
)
{
	GLsizei	  texWidth;
	GLsizei   texHeight;
	GSrect    texCoord = { 0.0f, 0.0f, 1.0f, 1.0f };
	struct {
		GSvector2 position;
		GSvector2 texcoord;
	} vertices[4];
	// 各種レンダリングモードの退避
	glPushAttrib(GL_ENABLE_BIT);
	// 面カリングを無効にする
	glDisable(GL_CULL_FACE);
	// テクスチャをバインドする
	glActiveTexture(GL_TEXTURE0);
	gsBindTexture(textureID);
	// バインド中のテクスチャの幅と高さを取得
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH,  &texWidth);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &texHeight);
	if (sourceRect != NULL)
	{
		// テクスチャ座標の計算を行う
		texCoord.left   = sourceRect->left   / texWidth;
		texCoord.top    = sourceRect->top    / texHeight;
		texCoord.right  = sourceRect->right  / texWidth;
		texCoord.bottom = sourceRect->bottom / texHeight;
	}
	// 頂点バッファの設定
	vertices[0].position.x = spriteRect->left;
	vertices[0].position.y = spriteRect->top;
	vertices[0].texcoord.x = texCoord.left;
	vertices[0].texcoord.y = texCoord.top;
	vertices[1].position.x = spriteRect->left;
	vertices[1].position.y = spriteRect->bottom;
	vertices[1].texcoord.x = texCoord.left;
	vertices[1].texcoord.y = texCoord.bottom;
	vertices[2].position.x = spriteRect->right;
	vertices[2].position.y = spriteRect->top;
	vertices[2].texcoord.x = texCoord.right;
	vertices[2].texcoord.y = texCoord.top;
	vertices[3].position.x = spriteRect->right;
	vertices[3].position.y = spriteRect->bottom;
	vertices[3].texcoord.x = texCoord.right;
	vertices[3].texcoord.y = texCoord.bottom;
	// 四角形の描画 
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(8);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(vertices[0]), &vertices[0].position);
	glVertexAttribPointer(8, 2, GL_FLOAT, GL_FALSE, sizeof(vertices[0]), &vertices[0].texcoord);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glDisableVertexAttribArray(8);
	glDisableVertexAttribArray(0);
	// テクスチャのバインド解除
	gsUnbindTexture(textureID);
	// レンダリングモードの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : スカイボックスの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSkybox
(
	GSuint meshID							// メッシュID
)
{
	GSmatrix4 matView;
	// 各種レンダリングモードの退避
	glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT);
	// ライティングを無効にする
	glDisable(GL_LIGHTING);
	// デプスバッファの書き込みを無効にする
	glDepthMask(GL_FALSE);
	// 面カリングを無効にする
	glDisable(GL_CULL_FACE);
	// 視野変換行列を退避する
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	// スカイボックス用の変換行列を設定する */
	glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat*)&matView);
	matView.m[3][0] = 0;
	matView.m[3][1] = 0;
	matView.m[3][2] = 0;
	glLoadMatrixf((GLfloat*)&matView);
	// スカイボックスを描画する
	gsDrawMeshFixed( meshID );
	// 視野変換行列を復帰する
	glPopMatrix();
	// 各種レンダリングモードの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : スカイボックスの描画． (シェーダー用）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSkyboxEx
(
	GSuint cubemap							// テクスチャID（キューブマップ）
)
{
	// インデックスバッファ
	static const GLushort indices[] = {
		0, 3, 1, 1, 3, 2,	// 前
		4, 5, 7, 5, 6, 7,	// 後
		0, 1, 4, 1, 5, 4,	// 左
		7, 6, 3, 6, 2, 3,	// 右
		0, 4, 3, 4,	7, 3,	// 上
		5, 1, 6, 1, 2, 6	// 下
	};
	// 頂点データ
	static const float vertices[] = {
		-1.0f,  1.0f,  1.0f,
		-1.0f, -1.0f,  1.0f,
		 1.0f, -1.0f,  1.0f,
		 1.0f,  1.0f,  1.0f,
		-1.0f,  1.0f, -1.0f,
		-1.0f, -1.0f, -1.0f,
		 1.0f, -1.0f, -1.0f,
		 1.0f,  1.0f, -1.0f
	};
	glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT);
	glDisable(GL_CULL_FACE);
	glDepthMask(GL_FALSE);
	glActiveTexture(GL_TEXTURE0);
	gsBindTexture(cubemap);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, vertices);
	glDrawElements(GL_TRIANGLES, 6 * 6, GL_UNSIGNED_SHORT, indices);
	glDisableVertexAttribArray(0);
	gsUnbindTexture(cubemap);
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : スカイボックスの描画． (キューブマップテクスチャ用）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSkyboxCubemap
(
	GSuint cubemap							// テクスチャID（キューブマップ）
)
{
	// インデックスバッファ
	static const GLushort indices[] = {
		0, 3, 1, 1, 3, 2,	// 前
		4, 5, 7, 5, 6, 7,	// 後
		0, 1, 4, 1, 5, 4,	// 左
		7, 6, 3, 6, 2, 3,	// 右
		0, 4, 3, 4,	7, 3,	// 上
		5, 1, 6, 1, 2, 6	// 下
	};
	// 頂点データ
	static const float vertices[] = {
		-1.0f,  1.0f,  1.0f,
		-1.0f, -1.0f,  1.0f,
		 1.0f, -1.0f,  1.0f,
		 1.0f,  1.0f,  1.0f,
		-1.0f,  1.0f, -1.0f,
		-1.0f, -1.0f, -1.0f,
		 1.0f, -1.0f, -1.0f,
		 1.0f,  1.0f, -1.0f
	};
	GSmatrix4 matView;
	glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT);
	// ライティングを無効にする
	glDisable(GL_LIGHTING);
	// ｚバッファの書き込みを無効にする
	glDepthMask(GL_FALSE);
	// 面カリングを無効にする
	glDisable(GL_CULL_FACE);
	// 視野変換行列を退避する
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	// スカイボックス用の変換行列を設定する */
	glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat*)&matView);
	matView.m[3][0] = 0;
	matView.m[3][1] = 0;
	matView.m[3][2] = 0;
	glLoadMatrixf((GLfloat*)&matView);
	// キューブマップをバインド
	glActiveTexture(GL_TEXTURE0);
	gsBindTexture(cubemap);
	glEnableClientState(GL_VERTEX_ARRAY);
	glVertexPointer(3, GL_FLOAT, 0, vertices);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glTexCoordPointer(3, GL_FLOAT, 0, vertices);
	glDrawElements(GL_TRIANGLES, 6 * 6, GL_UNSIGNED_SHORT, indices);
	glDisableClientState(GL_VERTEX_ARRAY);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	// キューブマップをアンバインド
	gsUnbindTexture(cubemap);
	// 視野変換行列を復帰する
	glPopMatrix();
	// 各種レンダリングモードの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : キューブマップに描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawCubemap
(
	GSuint cubemap,						// レンダーターゲットのID（キューブマップ）
	const GSvector3* pViewPosition,		// 視点の座標
	void(*draw_scene)(void*),			// コールバック関数
	void* user							// ユーザーポインタ
)
{ 
	static const struct {
		GSenum		face;
		GSvector3	at;
		GSvector3	up;
	} cubemap_faces[] = {
		{ GS_CUBE_MAP_POSITIVE_X,{  1.0f,  0.0f,  0.0f },{ 0.0f, 1.0f,  0.0f } },
		{ GS_CUBE_MAP_NEGATIVE_X,{ -1.0f,  0.0f,  0.0f },{ 0.0f, 1.0f,  0.0f } },
		{ GS_CUBE_MAP_POSITIVE_Y,{  0.0f,  1.0f,  0.0f },{ 0.0f, 0.0f, -1.0f } },
		{ GS_CUBE_MAP_NEGATIVE_Y,{  0.0f, -1.0f,  0.0f },{ 0.0f, 0.0f,  1.0f } },
		{ GS_CUBE_MAP_POSITIVE_Z,{  0.0f,  0.0f,  1.0f },{ 0.0f, 1.0f,  0.0f } },
		{ GS_CUBE_MAP_NEGATIVE_Z,{  0.0f,  0.0f, -1.0f },{ 0.0f, 1.0f,  0.0f } }
	};
	int i;
	/* 透視射影の変換行列を設定する */
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glScalef(-1.0f, -1.0f, 1.0f);
	gluPerspective(90.0f, 1.0f, 0.1f, 10000.0f);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	/* キューブマップにレンダリング */
	for (i = 0; i < 6; ++i)
	{
		GSvector3 view_position = { 0.0f, 0.0f, 0.0f };
		GSvector3 at;
		if (pViewPosition != NULL) view_position = *pViewPosition;
		gsVector3Add(&at, &view_position, &cubemap_faces[i].at);
		gsBeginRenderTargetCube(cubemap, cubemap_faces[i].face);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		gluLookAt(
			view_position.x, view_position.y, view_position.z,
			at.x, at.y, at.z,
			cubemap_faces[i].up.x, cubemap_faces[i].up.y, cubemap_faces[i].up.z
		);
		draw_scene(user);
		gsEndRenderTarget();
	}
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
}

/*=============================================================================
*
* Purpose : キューブマップに描画． (行列指定付き）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawCubemapEx
(
	GSuint cubemap,						// レンダーターゲットのID（キューブマップ）
	const GSvector3* pViewPosition,		// 視点の座標
										// コールバック関数
	void(*draw_scene)(const GSmatrix4* projection, const GSmatrix4* view, void* user),
	void* user							// ユーザーポインタ
)
{
	static const struct
	{
		GSenum		face;
		GSvector3	at;
		GSvector3	up;
	} cube_map_faces[] =
	{
		{ GS_CUBE_MAP_POSITIVE_X,{ 1.0f,  0.0f,  0.0f },{ 0.0f, 1.0f,  0.0f } },
		{ GS_CUBE_MAP_NEGATIVE_X,{ -1.0f, 0.0f,  0.0f },{ 0.0f, 1.0f,  0.0f } },
		{ GS_CUBE_MAP_POSITIVE_Y,{ 0.0f,  1.0f,  0.0f },{ 0.0f, 0.0f, -1.0f } },
		{ GS_CUBE_MAP_NEGATIVE_Y,{ 0.0f, -1.0f,  0.0f },{ 0.0f, 0.0f,  1.0f } },
		{ GS_CUBE_MAP_POSITIVE_Z,{ 0.0f,  0.0f,  1.0f },{ 0.0f, 1.0f,  0.0f } },
		{ GS_CUBE_MAP_NEGATIVE_Z,{ 0.0f,  0.0f, -1.0f },{ 0.0f, 1.0f,  0.0f } }
	};
	int i;
	/* 透視射影の変換行列を作成する */
	GSmatrix4 projection;
	GSmatrix4 view;
	GSmatrix4 scale;
	gsMatrix4Scale(&scale, -1.0f, -1.0f, 1.0f);
	gsMatrix4PerspectiveRH(&projection, 90.0f, 1.0f, 0.1f, 10000.0f);
	gsMatrix4Multiply(&projection, &projection, &scale);
	/* キューブマップにレンダリング */
	for (i = 0; i < 6; ++i)
	{
		GSvector3 view_position = { 0.0f, 0.0f, 0.0f };
		GSvector3 at;
		if (pViewPosition != NULL) view_position = *pViewPosition;
		gsVector3Add(&at, &view_position, &cube_map_faces[i].at);
		gsBeginRenderTargetCube(cubemap, cube_map_faces[i].face);
		gsMatrix4LookAtRH(&view, &view_position, &at, &cube_map_faces[i].up);
		draw_scene(&projection, &view, user);
		gsEndRenderTarget();
	}
}

/*=============================================================================
*
* Purpose : 矩形の描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawRectangle2D
(
	const GSrect* pRectangle,			// 描画する矩形
	const GScolor* pColor				// 矩形のカラー
)
{
	GScolor currentColor;

	// 各種レンダリングステートの退避
	glPushAttrib(GL_ENABLE_BIT);
	// ライティングを無効にする
	glDisable(GL_LIGHTING);
	// ｚバッファを無効にする
	glDisable(GL_DEPTH_TEST);
	// 面カリングを無効にする
	glDisable(GL_CULL_FACE);
	// カレントカラーを取得する
	glGetFloatv(GL_CURRENT_COLOR, (float*)&currentColor);
	// テクスチャのバインドを解除
	glBindTexture(GL_TEXTURE_2D, 0);

	// 透視変換行列の退避
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	// ビューポートの取得
	int viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	// 正射影の変換行列を設定
	glLoadIdentity();
	gluOrtho2D(0.0f, (float)viewport[2], (float)viewport[3], 0.0f);

	// モデルビュー変換行列の退避
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	// 変換行列の初期化
	glLoadIdentity();

	// 頂点カラーの設定
	if (pColor != NULL)
	{
		glColor4f(pColor->r, pColor->g, pColor->b, pColor->a);
	}

	GSrect rectangle;
	if (pRectangle != NULL)
	{
		rectangle = *pRectangle;
	}
	else
	{
		// 矩形の指定がなければビューポート全体に描画
		rectangle.left   = 0.0f;
		rectangle.top    = 0.0f;
		rectangle.right  = (float)viewport[2];
		rectangle.bottom = (float)viewport[3];
	}
	// 四角形の描画
	glBegin(GL_QUADS);
		glVertex2f(rectangle.left, rectangle.top);
		glVertex2f(rectangle.left, rectangle.bottom);
		glVertex2f(rectangle.right, rectangle.bottom);
		glVertex2f(rectangle.right, rectangle.top);
	glEnd();
	// モデルビュー変換行列を復帰
	glPopMatrix();
	// 透視変換行列を復帰
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	// モデルビュー変換行列に設定
	glMatrixMode(GL_MODELVIEW);
	// カレントカラーを復帰する
	glColor4fv((float*)&currentColor);
	// レンダリングステートの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : 矩形の描画．（ビルボード）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawRectangle3D
(
	const GSrect*    pRectangle,		// 矩形
	const GSvector3* pTranslation,		// 平行移動量
	const GScolor*   pColor,			// カラー
	const GSvector2* pScaling,			// スケール値
	GSfloat          rotation			// 回転角度
)
{
	GScolor currentColor;
	GSmatrix4 matView;

	// 各種レンダリングモードの退避
	glPushAttrib(GL_ENABLE_BIT);
	// 面カリングを無効にする
	glDisable(GL_CULL_FACE);
	// カレントカラーを取得する
	glGetFloatv(GL_CURRENT_COLOR, (GLfloat*)&currentColor);
	// テクスチャのバインドを解除
	glBindTexture(GL_TEXTURE_2D, 0);

	// モデルビュー変換行列の退避
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	// 平行移動量の設定を行う
	if (pTranslation != NULL)
	{
		glTranslatef(pTranslation->x, pTranslation->y, pTranslation->z);
	}
	// 視野変換行列を取得する
	glGetFloatv(GL_MODELVIEW_MATRIX, (float*)&matView);

	// ビルボード処理用の変換行列を作成
	matView.m[3][0] = 0.0f;
	matView.m[3][1] = 0.0f;
	matView.m[3][2] = 0.0f;
	gsMatrix4Transpose(&matView, &matView);
	// ビルボード処理用の変換行列を設定する
	glMultMatrixf((float*)&matView);
	// 回転角度の設定を行う */
	glRotatef(rotation, 0.0f, 0.0f, 1.0f);
	// 拡大縮小を行う
	if (pScaling != NULL)
	{
		glScalef(pScaling->x, pScaling->y, 1.0f);
	}
	// 頂点カラーの設定
	if (pColor != 0)
	{
		glColor4f(pColor->r, pColor->g, pColor->b, pColor->a);
	}
	// 四角形の描画 
	glBegin(GL_QUADS);
		glNormal3f(0.0f, 0.0f, 1.0f);
		glVertex2f(pRectangle->left,  pRectangle->top);
		glVertex2f(pRectangle->left,  pRectangle->bottom);
		glVertex2f(pRectangle->right, pRectangle->bottom);
		glVertex2f(pRectangle->right, pRectangle->top);
	glEnd();
	// モデルビュー変換行列を復帰
	glPopMatrix();
	// カレントカラーを復帰する
	glColor4fv((GLfloat*)&currentColor);
	// レンダリングモードの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : 円の描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawCircle
(
	const GSvector2* pPosition,     /* 円の中心の座標   */
	float startAngle,               /* 開始角度         */
	float sweepAngle,               /* 終了角度         */
	float outerRadius,              /* 円の外側の半径   */
	float innerRadius,              /* 円の内側の半径   */
	float slices                    /* 円のスライス数   */
)
{
	GSvector2 v;
	GSvector2 p1;
	GSvector2 p2;
	float     angle;
	// スライス角度を求める
	float slicesed_angle = 360.0f / slices;
	glBegin(GL_TRIANGLE_STRIP);
	// 開始角度の頂点を設定
	gsVector2FromDirection(&v, startAngle);
	p1.x = v.x * innerRadius + pPosition->x;
	p1.y = v.y * innerRadius + pPosition->y;
	p2.x = v.x * outerRadius + pPosition->x;
	p2.y = v.y * outerRadius + pPosition->y;
	glVertex2f(p1.x, p1.y);
	glVertex2f(p2.x, p2.y);
	// 開始角度の調整
	if (startAngle >= 0.0f)
	{
		startAngle += slicesed_angle - fmod(startAngle, slicesed_angle);
	}
	else
	{
		startAngle += fmod(-startAngle, slicesed_angle);
	}
	for (angle = startAngle; angle < sweepAngle; angle += slicesed_angle)
	{
		gsVector2FromDirection(&v, angle);
		p1.x = v.x * innerRadius + pPosition->x;
		p1.y = v.y * innerRadius + pPosition->y;
		p2.x = v.x * outerRadius + pPosition->x;
		p2.y = v.y * outerRadius + pPosition->y;
		glVertex2f(p1.x, p1.y);
		glVertex2f(p2.x, p2.y);
	}
	// 終了角度の頂点を設定
	gsVector2FromDirection(&v, sweepAngle);
	p1.x = v.x * innerRadius + pPosition->x;
	p1.y = v.y * innerRadius + pPosition->y;
	p2.x = v.x * outerRadius + pPosition->x;
	p2.y = v.y * outerRadius + pPosition->y;
	glVertex2f(p1.x, p1.y);
	glVertex2f(p2.x, p2.y);
	glEnd();
}

/*=============================================================================
*
* Purpose : 円の描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawCircle2D
(
	const GSvector2* pPosition,     /* 円の中心の座標   */
	float startAngle,               /* 開始角度         */
	float sweepAngle,               /* 終了角度         */
	float outerRadius,              /* 円の外側の半径   */
	float innerRadius,              /* 円の内側の半径   */
	float slices,                   /* 円のスライス数   */
	const GScolor* pColor           /* 円のカラー       */
)
{
	GScolor currentColor;

	// 各種レンダリングステートの退避
	glPushAttrib(GL_ENABLE_BIT);
	// ライティングを無効にする
	glDisable(GL_LIGHTING);
	// ｚバッファを無効にする
	glDisable(GL_DEPTH_TEST);
	// 面カリングを無効にする
	glDisable(GL_CULL_FACE);
	// カレントカラーを取得する
	glGetFloatv(GL_CURRENT_COLOR, (float*)&currentColor);
	// テクスチャのバインドを解除
	glBindTexture(GL_TEXTURE_2D, 0);

	if (pColor != NULL)
	{
		glColor4f(pColor->r, pColor->g, pColor->b, pColor->a);
	}
	// 透視変換行列の退避
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	// ビューポートの取得
	int viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	// 正射影の変換行列を設定
	glLoadIdentity();
	gluOrtho2D(0.0f, (float)viewport[2], (float)viewport[3], 0.0f);
	// モデルビュー変換行列を設定
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	// 円の描画
	gsDrawCircle(pPosition, startAngle, sweepAngle, outerRadius, innerRadius, slices);

	// モデルビュー変換行列を復帰
	glPopMatrix();
	// 透視変換行列を復帰
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	// カレントカラーを復帰する
	glColor4fv((float*)&currentColor);
	// レンダリングステートの復帰
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : ２Ⅾスプライトの初期化処理．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInitSprite2D
(
	void
)
{
	// 頂点データ
	static const GSspriteVertex vertices[4] = {
		{ { 0.0f, 0.0f }, { 0.0f, 0.0f } },
		{ { 0.0f, 1.0f }, { 0.0f, 1.0f } },
		{ { 1.0f, 1.0f }, { 1.0f, 1.0f } },
		{ { 1.0f, 0.0f }, { 1.0f, 0.0f } }
	};
	if (s_Sprite2DInstancedVertexBuffer == 0)
	{
		// 頂点バッファの作成
		glGenBuffers(1, &s_Sprite2DInstancedVertexBuffer);
		glBindBuffer(GL_ARRAY_BUFFER, s_Sprite2DInstancedVertexBuffer);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	}
	if (s_Sprite2DInstancedVertexArray == 0)
	{
		// 頂点配列オブジェクトの設定
		glGenVertexArrays(1, &s_Sprite2DInstancedVertexArray);
		// 頂点配列オブジェクトのバインド
		glBindVertexArray(s_Sprite2DInstancedVertexArray);
		// 頂点バッファのバインド
		glBindBuffer(GL_ARRAY_BUFFER, s_Sprite2DInstancedVertexBuffer);
		// 頂点座標の設定
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GSspriteVertex), (void*)offsetof(GSspriteVertex, position));
		// テクスチャ座標の設定
		glEnableVertexAttribArray(8);
		glVertexAttribPointer(8, 2, GL_FLOAT, GL_FALSE, sizeof(GSspriteVertex), (void*)offsetof(GSspriteVertex, texcoord));
		// 頂点配列オブジェクトのバインド解除
		glBindVertexArray(0);
		// 頂点バッファのバインド解除
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(8);
	}
}

/*=============================================================================
*
* Purpose : ２Ⅾスプライトの終了処理．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsFinishSprite2D
(
	void
)
{
	if (s_Sprite2DInstancedVertexBuffer != 0)
	{
		glDeleteBuffers(1, &s_Sprite2DInstancedVertexBuffer);
		s_Sprite2DInstancedVertexBuffer = 0;
	}
	if (s_Sprite2DInstancedVertexArray != 0)
	{
		glDeleteVertexArrays(1, &s_Sprite2DInstancedVertexArray);
		s_Sprite2DInstancedVertexArray = 0;
	}
}

/*=============================================================================
*
* Purpose : ２Ⅾスプライトの描画．（インスタンシング）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSprite2DInstanced
(
	GSuint			textureID,			/* テクスチャＩＤ */
	GSuint			instanceCount		/* インスタンス数 */
)
{
	GSvector2 screenSize;
	GSmatrix4 modelMatrix;

	/* ビューポートの取得 */
	int viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	/* ビューポートの値をスクリーンサイズとしてシェーダーに渡す */
	screenSize.x = (GSfloat)viewport[2];
	screenSize.y = (GSfloat)viewport[3];
	gsSetShaderParam2f("gs_ScreenSize", &screenSize);
	/* 座標変換行列を設定 */
	gsMatrix4GetModelViewProjectionFromOpenGL(&modelMatrix, NULL, NULL, NULL);
	gsSetShaderParamMatrix4("gs_ModelMatrix", &modelMatrix);

	/* 各種レンダリングモードの退避 */
	glPushAttrib(GL_ENABLE_BIT);
	/* 面カリングを無効にする */
	glDisable(GL_CULL_FACE);
	/* デプステストを無効にする */
	glDisable(GL_DEPTH_TEST);
	/* テクスチャをバインドする */
	glActiveTexture(GL_TEXTURE0);
	gsBindTexture(textureID);
	/* 頂点バッファのバインド */
	glBindVertexArray(s_Sprite2DInstancedVertexArray);
	/* 四角形の描画 */
	glDrawArraysInstanced(GL_QUADS, 0, 4, instanceCount);
	/* 頂点バッファのバインド解除 */
	glBindVertexArray(0);
	/* テクスチャのバインド解除 */
	gsUnbindTexture(textureID);
	/* レンダリングモードの復帰 */
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : ３Ⅾスプライトの初期化処理．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInitSprite3D
(
	void
)
{
	// 頂点データ
	static const GSspriteVertex vertices[4] = {
		{ { -0.5f, 0.5f }, { 0.0f, 0.0f } },
		{ { -0.5f,-0.5f }, { 0.0f, 1.0f } },
		{ {  0.5f,-0.5f }, { 1.0f, 1.0f } },
		{ {  0.5f, 0.5f }, { 1.0f, 0.0f } }
	};
	if (s_Sprite3DInstancedVertexBuffer == 0)
	{
		// 頂点バッファの作成
		glGenBuffers(1, &s_Sprite3DInstancedVertexBuffer);
		glBindBuffer(GL_ARRAY_BUFFER, s_Sprite3DInstancedVertexBuffer);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	}
	if (s_Sprite3DInstancedVertexArray == 0)
	{
		// 頂点配列オブジェクトの設定
		glGenVertexArrays(1, &s_Sprite3DInstancedVertexArray);
		// 頂点配列オブジェクトのバインド
		glBindVertexArray(s_Sprite3DInstancedVertexArray);
		// 頂点バッファのバインド
		glBindBuffer(GL_ARRAY_BUFFER, s_Sprite3DInstancedVertexBuffer);
		// 頂点座標の設定
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GSspriteVertex), (void*)offsetof(GSspriteVertex, position));
		// テクスチャ座標の設定
		glEnableVertexAttribArray(8);
		glVertexAttribPointer(8, 2, GL_FLOAT, GL_FALSE, sizeof(GSspriteVertex), (void*)offsetof(GSspriteVertex, texcoord));
		// 頂点配列オブジェクトのバインド解除
		glBindVertexArray(0);
		// 頂点バッファのバインド解除
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(8);
	}
}

/*=============================================================================
*
* Purpose : ３Ⅾスプライトの終了処理．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsFinishSprite3D
(
	void
)
{
	if (s_Sprite3DInstancedVertexBuffer != 0)
	{
		glDeleteBuffers(1, &s_Sprite3DInstancedVertexBuffer);
		s_Sprite3DInstancedVertexBuffer = 0;
	}
	if (s_Sprite3DInstancedVertexArray != 0)
	{
		glDeleteVertexArrays(1, &s_Sprite3DInstancedVertexArray);
		s_Sprite3DInstancedVertexArray = 0;
	}
}

/*=============================================================================
*
* Purpose : ３Ⅾスプライトの描画．（インスタンシング）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSprite3DInstanced
(
	GSuint			textureID,			/* テクスチャＩＤ */
	GSuint			instanceCount		/* インスタンス数 */
)
{
	/* 座標変換行列を設定 */
	GSmatrix4 modleMatrix;
	GSmatrix4 viewMatrix;
	GSmatrix4 projectionMatrix;
	gsMatrix4GetModelViewProjectionFromOpenGL(
		&modleMatrix, &viewMatrix, &projectionMatrix, NULL
	);
	gsSetShaderParamMatrix4("gs_ModelMatrix", &modleMatrix);
	gsSetShaderParamMatrix4("gs_ViewMatrix", &viewMatrix);
	gsSetShaderParamMatrix4("gs_ProjectionMatrix", &projectionMatrix);

	/* 各種レンダリングモードの退避 */
	glPushAttrib(GL_ENABLE_BIT);
	/* 面カリングを無効にする */
	glDisable(GL_CULL_FACE);
	/* テクスチャをバインドする */
	glActiveTexture(GL_TEXTURE0);
	gsBindTexture(textureID);
	/* 頂点バッファのバインド */
	glBindVertexArray(s_Sprite3DInstancedVertexArray);
	/* 四角形の描画 */
	glDrawArraysInstanced(GL_QUADS, 0, 4, instanceCount);
	/* 頂点バッファのバインド解除 */
	glBindVertexArray(0);
	/* テクスチャのバインド解除 */
	gsUnbindTexture(textureID);
	/* レンダリングモードの復帰 */
	glPopAttrib();
}

/********** End of File ******************************************************/
