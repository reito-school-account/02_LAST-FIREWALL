/******************************************************************************
* File Name : GSgraphics_util.h                  Ver : 1.00  Date : 2025-08-14
*
* Description :
*
*		グラフィック系ユーティリティ　ヘッダファイル．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#ifndef _GS_GRAPHICS_UTIL_H_
#define _GS_GRAPHICS_UTIL_H_

#include <gslib.h>

/****** データ型宣言 *********************************************************/

/*----- ２Ｄスプライト構造体 ------------------------------------------------*/

typedef struct
{
	GSvector2	size;               /* スプライトの画像サイズ		*/
	GSvector2	pivot;              /* スプライトの中心座標			*/
	GSvector2	position;           /* 平行移動量					*/
	GSfloat		rotation;			/* 回転角度						*/
	GSfloat		pad1[1];			/* パディング					*/
	GSvector2	scale;              /* 拡大縮小						*/
	GSfloat		pad2[2];			/* パディング					*/
	GScolor4	color;              /* 乗算カラー					*/
	GScolor4	additiveColor;      /* 加算カラー					*/
	GSvector2	textureSize;        /* テクスチャの切り出しサイズ	*/
	GSvector2	texturePosition;    /* テクスチャの切り出し位置		*/
	GSuint64	textureHandle;		/* テクスチャハンドル			*/
	GSuint64    pad3[1];			/* パディング					*/
} GSsprite2D;

/*----- ３Ｄスプライト構造体 ------------------------------------------------*/

typedef struct
{
	GSvector2	size;               /* スプライトの画像サイズ		*/
	GSvector2	pivot;              /* スプライトの中心座標			*/
	GSvector3	position;           /* 平行移動量					*/
	GSfloat		rotation;           /* 回転角度						*/
	GSvector2	scale;              /* 拡大縮小						*/
	GSfloat		pad1[2];			/* パディング					*/
	GScolor4	color;              /* 乗算カラー					*/
	GScolor4	additiveColor;      /* 加算カラー					*/
	GSvector2	textureSize;        /* テクスチャの切り出しサイズ	*/
	GSvector2	texturePosition;    /* テクスチャの切り出し位置		*/
	GSuint64	textureHandle;		/* テクスチャハンドル			*/
	GSuint64    pad2[1];			/* パディング					*/
} GSsprite3D;

/****** 関数プロトタイプ宣言 *************************************************/

#ifdef __cplusplus
extern "C" {
#endif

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
);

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
	GSuint				textureID,			// テクスチャID
	const GSvector3*	translation,		// 平行移動量
	const GSrect*		spriteRect,			// スプライトの矩形
	const GSrect*		sourceRect,			// テクスチャ内の位置
	const GScolor*		color,				// カラー
	const GSvector2*	scaling,			// スケール値
	GSfloat				rotation			// 回転角度
);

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
	GSuint				textureID,			// テクスチャID
	const GSrect*		spriteRect,			// スプライトの矩形
	const GSrect*		sourceRect			// テクスチャ内の位置
);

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
);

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
);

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
);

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
	GSuint cubemap,							// レンダーターゲットのID（キューブマップ）
	const GSvector3* pViewPosition,			// 視点の座標
	void(*draw_scene)(void*),				// コールバック関数
	void* user								// ユーザーポインタ
);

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
	GSuint cubemap,							// レンダーターゲットのID（キューブマップ）
	const GSvector3* pViewPosition,			// 視点の座標
											// コールバック関数
	void(*draw_scene)(const GSmatrix4* projection, const GSmatrix4* view, void* user),
	void* user								// ユーザーポインタ
);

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
	const GSrect*		pRectangle,			// 描画する矩形
	const GScolor*		pColor				// 矩形のカラー
);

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
	const GSrect*		pRectangle,			// 矩形
	const GSvector3*	pTranslation,		// 平行移動量
	const GScolor*		pColor,				// カラー
	const GSvector2*	pScaling,			// スケール値
	GSfloat				rotation			// 回転角度
);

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
	const GSvector2* pPosition,				/* 円の中心の座標   */
	float startAngle,						/* 開始角度         */
	float sweepAngle,						/* 終了角度         */
	float outerRadius,						/* 円の外側の半径   */
	float innerRadius,						/* 円の内側の半径   */
	float slices,							/* 円のスライス数   */
	const GScolor* pColor					/* 円のカラー       */
);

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
);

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
);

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
);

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
);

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
);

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
);

#ifdef __cplusplus
}
#endif

#endif
