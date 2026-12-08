/******************************************************************************
* File Name : GSinstanced_mesh.h                 Ver : 1.00  Date : 2025-03-29
*
* Description :
*
*		インスタンスドメッシュ　ヘッダファイル．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#ifndef		_GSINSTANCEDMESH_H_
#define		_GSINSTANCEDMESH_H_

#include	"GStype.h"
#include	"GSmesh.h"
#include	"GSstorage_buffer.h"

/****** データ型宣言 *********************************************************/

/*----- インスタンスドメッシュ情報構造体 ------------------------------------*/

typedef	struct
{
	GSuint					FaceGroupIndex;			/* 面グループのインデックス		*/
	GSuint					numFaceGroups;			/* 面グループ数					*/
	GSuint					numInstance;			/* インスタンス数				*/
	GSstorageBuffer*		pStrageBuffer;			/* ストレージバッファ			*/
} GSinstancedMeshInfo;

/*----- インスタンスドメッシュ構造体 ----------------------------------------*/

typedef	struct
{
	GSmesh* pMesh;					/* メッシュデータ				*/
	GSuint					numInstancedMeshInfo;	/* インスタンスドメッシュ情報数 */
	GSinstancedMeshInfo* pInstancedMeshInfo;		/* インスタンスドメッシュ情報	*/
} GSinstancedMesh;

/****** 関数プロトタイプ宣言 *************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/*=============================================================================
*
* Purpose : インスタンスドメッシュの生成．
*
* Return  : インスタンスドメッシュを返す．
*
*============================================================================*/
extern GSinstancedMesh*
gsInstacendMeshNew
(
	void
);

/*=============================================================================
*
* Purpose : インスタンスドメッシュの消滅．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInstacendMeshDelete
(
	GSinstancedMesh* pInstancedMesh		/* インスタンスドメッシュ		*/
);

/*=============================================================================
*
* Purpose : インスタンスドメッシュのクリーンアップ．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInstacendMeshCleanUp
(
	GSinstancedMesh* pInstancedMesh		/* インスタンスドメッシュ		*/
);

/*=============================================================================
*
* Purpose : インスタンスドメッシュの読み込み．
*
* Return  : なし．
*
*============================================================================*/
extern GSboolean
gsInstacendMeshLoadFileEx
(
	GSinstancedMesh* pInstancedMesh,	/* インスタンスドメッシュ		*/
	const char* pszFileName		/* ファイル名					*/
);

/*=============================================================================
*
* Purpose : インスタンスドメッシュの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInstacendMeshDrawEx
(
	GSinstancedMesh* pInstancedMesh,		/* インスタンスドメッシュ		*/
	GSuint			 bufferLocation			/* ストレージバッファの位置		*/
);

#ifdef __cplusplus
}
#endif

#endif

/********** End of File ******************************************************/
