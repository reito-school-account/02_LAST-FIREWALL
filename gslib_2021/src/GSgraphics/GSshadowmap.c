/******************************************************************************
* File Name : GSshadowmap.c                      Ver : 1.00  Date : 2022-08-06
*
* Description :
*
*		シャドウマップ ソースファイル．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include "GSshadowmap.h"
#include <GSgraphics.h>
#include "GSrender_target.h"
#include "GSshader.h"

/****** 定数宣言 *************************************************************/

/* シャドウマップの最大数 */
#define SHADOW_MAP_MAX	4

/****** 関数プロトタイプ宣言 *************************************************/

static void ComputeSplitPositions(GSint, GSfloat, GSfloat, GSfloat, GSfloat[]);
static void CreateShadowMapProjectionMatrix(GSmatrix4*, const GSmatrix4*, const GSmatrix4*, const GSmatrix4*);

/****** 変数宣言 *************************************************************/

/* シャドウマップ */
static GSrendertarget* s_pShadowMaps[SHADOW_MAP_MAX];

/* シャドウマップのサイズ */
static GSuint s_ShadowMapSize[SHADOW_MAP_MAX];

/* シャドウマップ数 */
static GSuint s_ShadowMapCount = 0;

/* PCFシャドウマップを利用するか？ */
static GSboolean s_PCFshadow = GS_TRUE;

/* シャドウマップ用の透視変換行列 */
static GSmatrix4 s_ShadowMapProjectionMatrices[SHADOW_MAP_MAX];

/* シャドウマップ用の視野変換行列 */
static GSmatrix4 s_ShadowMapViewMatrix;

/* シャドウマップ用の行列 */
static GSmatrix4 s_ShadowMapMatrices[SHADOW_MAP_MAX];

/* シャドウマップバイアス */
static GSfloat s_ShadowMapBias = 0.0f;

/* シャドウマップ用の光源の位置 */
static GSvector3 s_ShadowMapLightPosition = { 0.0f, 100.0f, 0.0f };

/* シャドウマップ用の光源のターゲットの位置 */
static GSvector3 s_ShadowMapLightTarget = { 0.0f, 0.0f, 0.0f };

/* シャドウマップの最大範囲 */
static GSfloat s_ShadowMapDistance = 100.0f;

/* シャドウマップの近クリップ面のオフセット */
static GSfloat s_ShadowMapNearPlaneOffset = 0.0f;
/* シャドウマップの遠クリップ面のオフセット */
static GSfloat s_ShadowMapFarPlaneOffset  = 0.0f;

/* シャドウによる光の減衰率 */
static GSfloat s_ShadowMapAttenuation = 0.0f;

/* カスケードシャドウマップの視錐台の分割位置の補間値 */
static GSfloat s_ShdowMapCascadeLamda = 0.5f;

/* カスケードシャドウマップの視錐台の分割位置 */
static GSfloat s_FrustumSplitPositions[SHADOW_MAP_MAX + 1];

/* カスケードシャドウマップを分割するデプスバッファの位置 */
static GSfloat s_CascadeShadowMapSplitDepth[SHADOW_MAP_MAX];

/* シャドウマップ用のポリゴンオフセットを有効にするか？ */
static GSboolean s_ShadowMapPolygonOffset = GS_FALSE;

/* シャドウマップ用のポリゴンオフセットのパラメータ */
static GSfloat s_ShadowMapPolygonOffsetFactor = 2.5f;
static GSfloat s_ShadowMapPolygonOffsetUnit   = 1.0f;

/* 現在設定中のシャドウマップ用のシェーダー番号 */
static GSuint s_ShadowMapMeshShader = 0;
static GSuint s_ShadowMapSkinMeshShader = 0;
static GSuint s_ShadowMapOctreeShader = 0;
static GSuint s_ShadowMapIndirectMeshShader = 0;

/*=============================================================================
*
* Purpose : シャドウマップの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateShadowMap
(
	GSuint			numCascadedShadowMap,	/* カスケードシャドウマップの数		*/
	const GSuint	ShadowMapSize[],		/* シャドウマップのサイズ			*/
	GSboolean		bPCFShadow				/* PCFシャドウマップを使うか		*/
)
{
	GSuint shadowMapNo;

	/* 古いシャドウマップを削除する */
	gsDeleteShadowMap();
	/* シャドウマップ数の設定 */
	s_ShadowMapCount = numCascadedShadowMap;
	/* シャドウマップのサイズを初期化する*/
	for (shadowMapNo = 0; shadowMapNo < SHADOW_MAP_MAX; ++shadowMapNo)
	{
		s_ShadowMapSize[shadowMapNo] = 1;
	}
	/* シャドウマップのサイズを設定 */
	if (ShadowMapSize != NULL) {
		for (shadowMapNo = 0; shadowMapNo < s_ShadowMapCount; ++shadowMapNo)
		{
			s_ShadowMapSize[shadowMapNo] = ShadowMapSize[shadowMapNo];
		}
	}
	/* シャドウマップ用のテクスチャを作成する */
	for (shadowMapNo = 0; shadowMapNo < SHADOW_MAP_MAX; ++shadowMapNo)
	{
		s_pShadowMaps[shadowMapNo] = gsRenderTargetNew(
			s_ShadowMapSize[shadowMapNo], s_ShadowMapSize[shadowMapNo], 0, NULL, &GS_PIXEL_FORMAT_D32_FLOAT, GL_LINEAR);
		/* シャドウマップ用のテクスチャパラメータの設定 */
		gsRenderTargetBindDepthBufferTexture(s_pShadowMaps[shadowMapNo]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		/* PCFシャドウマップの設定をする */
		if (bPCFShadow == GS_TRUE)
		{
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
		}
		gsRenderTargetUnbindDepthBufferTexture(s_pShadowMaps[shadowMapNo]);
		/* バインドレステクスチャのハンドルを常駐 */
		// gsRenderTargetTextureMakeHandleResident(s_pShadowMaps[shadowMapNo]);
	}
}

/*=============================================================================
*
* Purpose : シャドウマップの削除
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteShadowMap
(
	void
)
{
	GSuint shadowMapNo;
	// 古いシャドウマップを削除する
	for (shadowMapNo = 0; shadowMapNo < SHADOW_MAP_MAX; ++shadowMapNo)
	{
		if (s_pShadowMaps[shadowMapNo] != NULL)
		{
			gsRenderTargetDelete(s_pShadowMaps[shadowMapNo]);
			s_pShadowMaps[shadowMapNo] = NULL;
		}
	}
	// シャドウマップ数をゼロにする
	s_ShadowMapCount = 0;
}

/*=============================================================================
*
* Purpose : シャドウマップのライトの位置を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapLightPosition
(
	const GSvector3* pLightPosition	/* シャドウマップの光源の位置 */
)
{
	s_ShadowMapLightPosition = *pLightPosition;
}

/*=============================================================================
*
* Purpose : シャドウマップのライトのターゲットの位置を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapLightTarget
(
	const GSvector3* pLightTarget	/* シャドウマップのターゲットの位置 */
)
{
	s_ShadowMapLightTarget = *pLightTarget;
}

/*=============================================================================
*
* Purpose : シャドウマップによる光の減衰率を指定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapAttenuation
(
	GSfloat attenuation				/* シャドウによる光の減衰率 */
)
{
	s_ShadowMapAttenuation = attenuation;
}

/*=============================================================================
*
* Purpose : シャドウマップの最大距離を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapDistance
(
	GSfloat distance				/* シャドウマップの最大距離 */
)
{
	s_ShadowMapDistance = distance;
}

/*=============================================================================
*
* Purpose : シャドウマップの近クリップ面の補正値を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapNearPlaneOfsset
(
	GSfloat offset					/* 補正値 */
)
{
	s_ShadowMapNearPlaneOffset = offset;
}

/*=============================================================================
*
* Purpose : シャドウマップの遠クリップ面の補正値を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapFarPlaneOfsset
(
	GSfloat offset					/* 補正値 */
)
{
	s_ShadowMapFarPlaneOffset = offset;
}

/*=============================================================================
*
* Purpose : シャドウマップの微調整用のバイアスを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapBias
(
	GSfloat bias					/* シャドウマップの最大距離 */
)
{
	s_ShadowMapBias = bias;
}

/*=============================================================================
*
* Purpose : カスケードシャドウマップの視錐台の分割位置の補間値を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapCascadeLamda
(
	GSfloat cascadeLamda			/* カスケードシャドウマップの視錐台の分割位置の補間値 */
)
{
	s_ShdowMapCascadeLamda = cascadeLamda;
}

/*=============================================================================
*
* Purpose : シャドウマップ用のポリゴンオフセットを有効にする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsEnableShadowMapPolygonOffset
(
	void
)
{
	s_ShadowMapPolygonOffset = GS_TRUE;
}

/*=============================================================================
*
* Purpose : シャドウマップ用のポリゴンオフセットを無効にする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDisableShadowMapPolygonOffset
(
	void
)
{
	s_ShadowMapPolygonOffset = GS_FALSE;
}

/*=============================================================================
*
* Purpose : シャドウマップ用のポリゴンオフセットを設定する
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShadowMapPolygonOffset
(
	GSfloat factor,		/* 深度値オフセットのスケール係数 */
	GSfloat unit		/* 深度値のオフセット             */
)
{
	s_ShadowMapPolygonOffsetFactor = factor;
	s_ShadowMapPolygonOffsetUnit   = unit;
}

/*=============================================================================
*
* Purpose : シャドウマップをバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindShadowMap
(
	void
)
{
	/* シャドウマップ用のテクスチャ座標を調整する行列 */
	static const GSmatrix4 biasMatrix = {
		0.5f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.5f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.5f, 0.0f,
		0.5f, 0.5f, 0.5f, 1.0f
	};
	GSuint shadowMapNo;

	/* カスケードシャドウマップ数をシェーダーに渡す  */
	gsSetShaderParam1i("gs_ShadowMapCount", s_ShadowMapCount);

	/* シャドウマップがなければ何もしない */
	if (s_ShadowMapCount == 0) return;

	/* シャドウマップのテクスチャのバインドと変換行列を作成 */
	for (shadowMapNo = 0; shadowMapNo < SHADOW_MAP_MAX; ++shadowMapNo)
	{
		/* アクティブテクスチャ番号を指定 */
		glActiveTexture(GL_TEXTURE15 + shadowMapNo);
		/* シャドウマップの用のテクスチャをバインド */
		gsRenderTargetBindDepthBufferTexture(s_pShadowMaps[shadowMapNo]);
		/* シャドウマップ用の行列を作成する */
		gsMatrix4Multiply(
			&s_ShadowMapMatrices[shadowMapNo],
			&s_ShadowMapViewMatrix,
			&s_ShadowMapProjectionMatrices[shadowMapNo]);
		gsMatrix4Multiply(
			&s_ShadowMapMatrices[shadowMapNo],
			&s_ShadowMapMatrices[shadowMapNo],
			&biasMatrix);
	}
	/* テクスチャのユニットの番号を戻す */
	glActiveTexture(GL_TEXTURE0);

	/* シャドウマップ用のテクスチャスロットの番号を指定 */
	gsSetShaderParamTexture("gs_ShadowMaps[0]", 15);
	gsSetShaderParamTexture("gs_ShadowMaps[1]", 16);
	gsSetShaderParamTexture("gs_ShadowMaps[2]", 17);
	gsSetShaderParamTexture("gs_ShadowMaps[3]", 18);

	/* シャドウによる減衰率をシェーダーに渡す  */
	gsSetShaderParam1f("gs_ShadowMapAttenuation", s_ShadowMapAttenuation);
	/* シャドウマップマップ用の行列をシェーダーに渡す */
	gsSetShaderParamArrayMatrix4("gs_ShadowMapMatrices", s_ShadowMapCount, s_ShadowMapMatrices);
	/* シャドウマップバイアスをシェーダーに渡す */
	gsSetShaderParam1f("gs_ShadowMapBias", s_ShadowMapBias);
	/* カスケードシャドウマップの分割位置をシェーダーに渡す */
	gsSetShaderParamArray1f("gs_ShadowMapSplitDepth", s_ShadowMapCount, s_CascadeShadowMapSplitDepth);
}

/*=============================================================================
*
* Purpose : シャドウマップのアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindShadowMap
(
	void
)
{
	glActiveTexture(GL_TEXTURE15);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE16);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE17);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE18);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE0);
}

/*=============================================================================
*
* Purpose : シャドウマップに描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawShadowMapEx
(
	void(*drawScene)(void* param, const GSmatrix4* view, const GSmatrix4* projection),	/* 描画する関数 */
	void* userParam,								/* ユーザー用の引数 */
	const GSmatrix4* pCamareViewMatrix,				/* 視野変換行列		*/
	const GSmatrix4* pCamareProjectionMatrix		/* 透視変換行列		*/
)
{
	GLint viewport[4];
	GSmatrix4 projectionMatrix;
	GSmatrix4 viewMatrix;
	GSvector3 up;
	GSvector3 to;
	GSvector3 cross;
	GSfloat Fov, Aspect, Near, Far;
	GSuint shadowMapNo;
	GSvector3 clipPosition;
	GLuint frameBufferBinding;
	GSuint defalutMeshShader;
	GSuint defalutSkinMeshShader;
	GSuint defalutOctreeMeshShader;
	GSuint defalutIdirectMeshShader;

	/* シャドウマップがなければ何もしない */
	if (s_ShadowMapCount == 0) return;

	/* 現在のデフォルトシェーダーを退避 */
	defalutMeshShader = gsGetBindDefaultMeshShader();
	defalutSkinMeshShader = gsGetBindDefaultSkinMeshShader();
	defalutOctreeMeshShader = gsGetBindDefaultOctreeShader();
	defalutIdirectMeshShader = gsGetBindDefaultIndirectMeshShader();

	/* シャドウマップ用シェーダーを設定 */
	gsBindDefaultMeshShader(gsGetBindShadowMapMeshShader());
	gsBindDefaultSkinMeshShader(gsGetBindShadowMapSkinMeshShader());
	gsBindDefaultOctreeShader(gsGetBindShadowMapOctreeShader());
	gsBindDefaultIndirectMeshShader(gsGetBindShadowMapIndirectMeshShader());

	/* ライトから見た視野変換行列を計算する */
	up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;
	gsVector3Subtract(&to, &s_ShadowMapLightTarget, &s_ShadowMapLightPosition);
	gsVector3Cross(&cross, &to, &up);
	if (gsVector3LengthSq(&cross) < 0.0005f) {
		/* y軸上にライトがあった場合の上方向ベクトルの補正 */
		up.x = 0.0f; up.y = 0.0f; up.z = -1.0f;
	}
	gsMatrix4LookAtRH(&s_ShadowMapViewMatrix, &s_ShadowMapLightPosition, &s_ShadowMapLightTarget, &up);

	/* 透視変換行列のパラメータを取得 */
	gsMatrix4GetPerspectiveParams(pCamareProjectionMatrix, &Fov, &Aspect, &Near, &Far);
	/* 遠クリップ面を調整する */
	Far = MIN(Far, s_ShadowMapDistance);

	/* 視錐台の分割ポイントを求める */
	ComputeSplitPositions(s_ShadowMapCount, s_ShdowMapCascadeLamda, Near, Far, s_FrustumSplitPositions);
	for (shadowMapNo = 0; shadowMapNo < s_ShadowMapCount; ++shadowMapNo)
	{
		/* 分割した視錐台の透視変換行列を作成 */
		GSmatrix4 splitProjectionMatrix;
		gsMatrix4PerspectiveRH(
			&splitProjectionMatrix,
			Fov, Aspect,
			s_FrustumSplitPositions[shadowMapNo], s_FrustumSplitPositions[shadowMapNo + 1]);
		/* シャドウマップ用の透視変換行列を作成する */
		CreateShadowMapProjectionMatrix(
			&s_ShadowMapProjectionMatrices[shadowMapNo],
			&s_ShadowMapViewMatrix, pCamareViewMatrix, &splitProjectionMatrix);
		/* 正規化デバイス座標系に変換 */
		clipPosition.x = 0.0f;
		clipPosition.y = 0.0f;
		clipPosition.z = -s_FrustumSplitPositions[shadowMapNo + 1];
		gsVector3TransformCoord(&clipPosition, &clipPosition, pCamareProjectionMatrix);
		/* デプスバッファの値に変換 */
		s_CascadeShadowMapSplitDepth[shadowMapNo] = clipPosition.z * 0.5f + 0.5f;
	}

	/* ビューポートの退避 */
	glGetIntegerv(GL_VIEWPORT, viewport);
	/* 透視変換行列の退避 */
	glGetFloatv(GL_PROJECTION_MATRIX, (GLfloat*)&projectionMatrix.m[0][0]);
	/* 視野変換行列の退避 */
	glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat*)&viewMatrix.m[0][0]);
	/* バインド中のフレームバッファオブジェクトを退避 */
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, (GLint*)&frameBufferBinding);

	if (s_ShadowMapPolygonOffset == GS_TRUE) {
		/* ポリゴンオフセットを有効にする */
		glEnable(GL_POLYGON_OFFSET_FILL);
		/* ポリゴンオフセットのパラメータを設定する */
		glPolygonOffset(s_ShadowMapPolygonOffsetFactor, s_ShadowMapPolygonOffsetUnit);
	}

	/* シャドウマップの枚数分描画する */
	for (shadowMapNo = 0; shadowMapNo < s_ShadowMapCount; ++shadowMapNo)
	{
		/* レンダーターゲットを有効にする */
		gsRenderTargetBegin(s_pShadowMaps[shadowMapNo]);
		/* レンダーターゲットのサイズにビューポートを設定 */
		glViewport(0, 0, s_ShadowMapSize[shadowMapNo], s_ShadowMapSize[shadowMapNo]);
		/* デプスバッファをクリアする */
		glClear(GL_DEPTH_BUFFER_BIT);
		/* シャドウマップ用の透視変換行列を設定 */
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf((GLfloat*)&s_ShadowMapProjectionMatrices[shadowMapNo].m[0][0]);
		/* シャドウマップ用の視野変換行列を設定 */
		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf((GLfloat*)&s_ShadowMapViewMatrix.m[0][0]);
		/* 視錐台を更新する */
		gsUpdateFrustumEx(&s_ShadowMapViewMatrix, &s_ShadowMapProjectionMatrices[shadowMapNo]);
		/* 描画関数を呼び出す */
		if (drawScene != NULL) {
			drawScene(userParam, &s_ShadowMapViewMatrix, &s_ShadowMapProjectionMatrices[shadowMapNo]);
		}
		/* レンダーターゲットの使用終了 */
		gsRenderTargetEnd(s_pShadowMaps[shadowMapNo]);
	}

	if (s_ShadowMapPolygonOffset == GS_TRUE) {
		/* ポリゴンオフセットを無効にする */
		glDisable(GL_POLYGON_OFFSET_FILL);
	}

	/* シェーダーを元に戻す */
	gsBindDefaultMeshShader(defalutMeshShader);
	gsBindDefaultSkinMeshShader(defalutSkinMeshShader);
	gsBindDefaultOctreeShader(defalutOctreeMeshShader);
	gsBindDefaultIndirectMeshShader(defalutIdirectMeshShader);
	/* フレームバッファオブジェクトを元に戻す */
	glBindFramebuffer(GL_FRAMEBUFFER, frameBufferBinding);
	/* ビューポートの復帰 */
	glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
	/* 透視変換行列の復帰 */
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf((GLfloat*)&projectionMatrix);
	/* 視野変換行列の復帰 */
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf((GLfloat*)&viewMatrix);
	/* 視錐台を更新する */
	gsUpdateFrustumEx(pCamareViewMatrix, pCamareProjectionMatrix);
}

/*=============================================================================
*
* Purpose : シャドウマップに描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawShadowMap
(
	void(*drawScene)(void* userParam, const GSmatrix4* view, const GSmatrix4* projection),	/* 描画する関数 */
	void* userParam					/* ユーザー用の引数 */
)
{
	GSmatrix4 projectionMatrix;
	GSmatrix4 viewMatrix;
	/* 透視変換行列の取得 */
	glGetFloatv(GL_PROJECTION_MATRIX, (GLfloat*)&projectionMatrix.m[0][0]);
	/* 視野変換行列の取得 */
	glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat*)&viewMatrix.m[0][0]);
	/* シャドウマップに描画する */
	gsDrawShadowMapEx(drawScene, userParam, &viewMatrix, &projectionMatrix);
}

/*=============================================================================
*
* Purpose : シャドウマップ用のメッシュシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindShadowMapMeshShader
(
	GSuint ShaderID                         /* シェーダーID */
)
{
	s_ShadowMapMeshShader = ShaderID;
}

/*=============================================================================
*
* Purpose : シャドウマップ用のスキンメッシュシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindShadowMapSkinMeshShader
(
	GSuint ShaderID                         /* シェーダーID */
)
{
	s_ShadowMapSkinMeshShader = ShaderID;
}

/*=============================================================================
*
* Purpose : シャドウマップ用のシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindShadowMapOctreeShader
(
	GSuint ShaderID                         /* シェーダーID */
)
{
	s_ShadowMapOctreeShader = ShaderID;
}

/*=============================================================================
*
* Purpose : シャドウマップ用のインスタンスドメッシュシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindShadowMapInstacedMeshShader
(
	GSuint ShaderID                         /* シェーダーID */
)
{
	s_ShadowMapIndirectMeshShader = ShaderID;
}

/*=============================================================================
*
* Purpose : バインド中のシャドウマップ用のメッシュシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindShadowMapMeshShader
(
	void
)
{
	return s_ShadowMapMeshShader;
}

/*=============================================================================
*
* Purpose : バインド中のシャドウマップ用のスキニングメッシュシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindShadowMapSkinMeshShader
(
	void
)
{
	return s_ShadowMapSkinMeshShader;
}

/*=============================================================================
*
* Purpose : バインド中のシャドウマップ用のオクツリーシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindShadowMapOctreeShader
(
	void
)
{
	return s_ShadowMapOctreeShader;
}

/*=============================================================================
*
* Purpose : バインド中のシャドウマップ用のインダイレクトメッシュシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindShadowMapIndirectMeshShader
(
	void
)
{
	return s_ShadowMapIndirectMeshShader;
}

/*-----------------------------------------------------------------------------
*
* Purpose : シャドウマップ用の透視変換行列を作成する．
*
* Return  : なし．
*
*-----------------------------------------------------------------------------*/
static void
CreateShadowMapProjectionMatrix
(
	GSmatrix4* pLightProjectionMatrix,			/*-> シャドウマップの透視変換行列 */
	const GSmatrix4* pLightViewMatrix,			/* シャドウマップの視野変換行列   */
	const GSmatrix4* pCameraViewMatrix,			/* カメラの視野変換行列           */
	const GSmatrix4* pCameraProjectionMatrix	/* カメラの透視変換行列           */
)
{
	GSvector3 FrustumCorners[8];
	GSvector3 minAABB;
	GSvector3 maxAABB;

	/* 視錐台のコーナーの座標を調べる */
	gsMatrix4GetFrustumCorners(FrustumCorners, pCameraViewMatrix, pCameraProjectionMatrix);

	/* 視錐台のコーナーをライトからの視野変換行列で座標変換 */
	for (int i = 0; i < 8; ++i)
	{
		gsVector3Transform(&FrustumCorners[i], &FrustumCorners[i], pLightViewMatrix);
	}
	/* 視錐台のコーナーからAABBを作成する */
	minAABB = FrustumCorners[0];
	maxAABB = FrustumCorners[0];
	for (int i = 1; i < 8; ++i)
	{
		gsVector3Minimize(&minAABB, &minAABB, &FrustumCorners[i]);
		gsVector3Maximize(&maxAABB, &maxAABB, &FrustumCorners[i]);
	}
	/* AABBから正射影行列を作成する */
	gsMatrix4OrthoRH(pLightProjectionMatrix, minAABB.x, maxAABB.x, minAABB.y, maxAABB.y, s_ShadowMapNearPlaneOffset, -minAABB.z + s_ShadowMapFarPlaneOffset);
}

/*-----------------------------------------------------------------------------
*
* Purpose : カスケードシャドウマップの分割位置を計算する．
*
* Return  : なし．
*
*-----------------------------------------------------------------------------*/
static void
ComputeSplitPositions
(
	GSint	splitCount,
	GSfloat lamda,
	GSfloat nearClip,
	GSfloat farClip,
	GSfloat positions[]
)
{
	// 分割数が１以下の場合は，普通のシャドウマップと同じ.
	if (splitCount <= 1)
	{
		positions[0] = nearClip;
		positions[1] = farClip;
		return;
	}
	GSfloat inv_m = 1.0f / (GSfloat)splitCount;
	// (f/n)を計算.
	GSfloat f_div_n = farClip / nearClip;
	// (f-n)を計算.
	GSfloat f_sub_n = farClip - nearClip;
	// 実用分割スキームを適用.
	// ※ GPU Gems 3, Chapter 10. Parallel-Split Shadow Maps on Programmable GPUs.
	for (GSint i = 1; i < (splitCount + 1); ++i)
	{
		// 対数分割スキームで計算.
		GSfloat Ci_log = nearClip * powf(f_div_n, inv_m * i);
		// 一様分割スキームで計算.
		GSfloat Ci_uni = nearClip + f_sub_n * i * inv_m;
		// 上記の２つの演算結果を線形補間する.
		positions[i] = lamda * Ci_log + Ci_uni * (1.0f - lamda);
	}
	// 最初は, ニア平面までの距離を設定.
	positions[0] = nearClip;
	// 最後は, ファー平面までの距離を設定.
	positions[splitCount] = farClip;
}

/* カスケードシャドウマップの描画（デバッグ用）*/
void gsDrawCascadedShadowMap(GSuint no)
{
	glActiveTexture(GL_TEXTURE0);
	gsRenderTargetBindDepthBufferTexture(s_pShadowMaps[no]);
	gsRenderTargetDraw(s_pShadowMaps[no]);
	gsRenderTargetUnbindDepthBufferTexture(s_pShadowMaps[no]);
}

/********** End of File ******************************************************/
