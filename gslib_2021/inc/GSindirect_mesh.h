/******************************************************************************
* File Name : GSindirect_mesh.h                  Ver : 1.00  Date : 2025-05-22
*
* Description :
*
*		インダイレクトメッシュ　ヘッダファイル．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#ifndef		_GSINDIRECTMESH_H_
#define		_GSINDIRECTMESH_H_

#include	"GStype.h"
#include	"GSmesh.h"
#include	"GSshader.h"

/****** データ型宣言 *********************************************************/

/*----- インダイレクトコマンド情報構造体 ------------------------------------*/

typedef	struct
{
	GSuint				MaterialIndex;				/* マテリアルデータへのインデックス		*/
	GSuint				IndirectCommandIndex;		/* インダイレクトコマンドインデックス	*/
	GSuint				numIndirectCommandIndex;	/* インダイレクトコマンド数				*/
} GSindirectCommandInfo;

/*----- インダイレクトメッシュ構造体 ----------------------------------------*/

typedef	struct
{
	GSboolean				bHasLodMesh;			/* LOD用のメッシュを持っているか？  */
	GSmesh*					pMesh;					/* メッシュデータ					*/
	GSuint					numIndirectCommandInfo;	/* インスタンスドメッシュ情報数		*/
	GSindirectCommandInfo*	pIndirectCommandInfo;	/* インスタンスドメッシュ情報		*/
	GSuint					numIndirectParams;		/* インダイレクトデータ数			*/
	GSuint					IndirectBuffer;			/* インダイレクトバッファ			*/
	GSuint					InstanceBuffer;			/* インスタンスバッファ		　　	*/
	GSuint					BoundingSphereBuffer;	/* バウンディングスフィアバッファ	*/
	GSuint					LodParamsBuffer;		/* LODパラメータバッファ			*/
} GSindirectMesh;

/****** 関数プロトタイプ宣言 *************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/*=============================================================================
*
* Purpose : インダイレクトメッシュの生成．
*
* Return  : インダイレクトメッシュを返す．
*
*============================================================================*/
extern GSindirectMesh*
gsIndirectMeshNew
(
	void
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュの消滅．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsIndirectMeshDelete
(
	GSindirectMesh* pIndirectMesh		/* インダイレクトメッシュ		*/
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュのクリーンアップ．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsIndirectMeshCleanUp
(
	GSindirectMesh* pIndirectMesh		/* インダイレクトメッシュ		*/
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュの読み込み．
*
* Return  : なし．
*
*============================================================================*/
extern GSboolean
gsIndirectMeshLoadFileEx
(
	GSindirectMesh* pIndirectMesh,		/* インダイレクトメッシュ		*/
	const char*		pszFileName			/* ファイル名					*/
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsIndirectMeshDrawEx
(
	GSindirectMesh* pIndirectMesh,		/* インダイレクトメッシュ		*/
	GSuint			bufferLocation		/* ストレージバッファの位置		*/
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュのカリング．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsIndirectMeshCulling
(
	GSindirectMesh*	 pIndirectMesh,		/* インダイレクトメッシュ		*/
	const GSmatrix4* pModelMatrix,		/* モデリング変換行列			*/
	const GSmatrix4* pViewMatrix,		/* ビュー変換行列				*/
	const GSmatrix4* pProjectionMatrix,	/* プロジェクション変換行列		*/
	GSshaderProgram* pComputeShader		/* カリング用シェーダー			*/
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュ用のLODカリング情報を更新する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsIndirectMeshUpdateLod
(
	GSindirectMesh* pIndirectMesh		/* インダイレクトメッシュ		*/
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュ用の視野錐台カリングを行う．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsIndirectMeshFrustumCulling
(
	GSindirectMesh* pIndirectMesh		/* インダイレクトメッシュ		*/
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュの初期化．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInitIndirectMesh
(
	void
);

/*=============================================================================
*
* Purpose : インダイレクトメッシュの終了処理．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsFinishIndirectMesh
(
	void
);

#ifdef __cplusplus
}
#endif

#endif

/********** End of File ******************************************************/
