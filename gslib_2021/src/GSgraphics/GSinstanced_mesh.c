/******************************************************************************
* File Name : GSincetance_mesh.c                 Ver : 1.00  Date : 2025-03-29
*
* Description :
*
*		インスタンスドメッシュ．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include	"GSinstanced_mesh.h"
#include	"GSvector3.h"
#include	"GSmatrix4.h"
#include	"GSfile_path.h"
#include	"heap.h"
#include	"gfile.h"
#include	<string.h>
#include    <GL/glext.h>

/****** 定数宣言 *************************************************************/

#define GS_INDIRECT_MESH_SCALE		(1 << 0)
#define GS_INDIRECT_MESH_ROTATION	(1 << 1)
#define GS_INDIRECT_MESH_POSITION	(1 << 2)
#define GS_INDIRECT_MESH_LIGHTMAP	(1 << 3)

/****** データ型宣言 *********************************************************/

/*----- インスタンスパラメータ構造体 -----------------------------------------*/

typedef	struct  {
	GSmatrix4	worldMatrix;		/* ワールド変換行列(頂点座標用）		*/
	GSmatrix4	normalMatrix;		/* ワールド変換行列(法線ベクトル用）	*/
	GSvector2	lightmapScale;		/* ライトマップ用のuv座標のスケール値	*/
	GSvector2	lightmapOffset;		/* ライトマップ用のuv座標のオフセット	*/
} GSinstancedMeshParam;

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
)
{
	GSinstancedMesh*	pInstancedMesh;

	pInstancedMesh = new_object( sizeof(GSinstancedMesh) );

	memset(pInstancedMesh, 0, sizeof(GSinstancedMesh) );

	return	pInstancedMesh;
}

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
)
{
	/*  インスタンスドメッシュをクリーンアップ */
	gsInstacendMeshCleanUp(pInstancedMesh);

	/*  インスタンスドメッシュの削除 */
	del_object(pInstancedMesh);
}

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
)
{
	GSuint			i;

	/* インスタンスドメッシュ情報の削除 */
	for (i = 0; i < pInstancedMesh->numInstancedMeshInfo; i++)
	{
		gsStorageBufferDelete(pInstancedMesh->pInstancedMeshInfo[i].pStrageBuffer);
	}
	del_object(pInstancedMesh->pInstancedMeshInfo);
	pInstancedMesh->pInstancedMeshInfo = NULL;
	pInstancedMesh->numInstancedMeshInfo = 0;

	/* メッシュを削除 */
	if (pInstancedMesh->pMesh != NULL)
	{
		gsMeshDelete(pInstancedMesh->pMesh);
		pInstancedMesh->pMesh = NULL;
	}
}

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
	const char*		 pszFileName		/* ファイル名					*/
)
{
	GFILE					file;
	GSinstancedMeshInfo*	pInstancedMeshInfo;
	GSmesh*					pMesh;
	char					MeshFileName[_MAX_PATH];
	char					FileName[_MAX_FNAME];
	char					Drive[_MAX_DRIVE];
	char					Dir[_MAX_DIR];
	GSuint					i, j;
	GSuint					InstancedMeshParamFlag;
	GSinstancedMeshParam	InstancedMeshParam;
	GSvector3				Position;
	GSvector3				Rotation;
	GSvector3				Scale;
	GSmatrix4				ScaleMatrix;
	GSmatrix4				RotateMatrix;
	GSmatrix4				TranslateMatrix;

	/* インスタンスドメッシュファイルをオープンする */
	if ( ( file = GFileOpen( pszFileName, "r" ) ) == NULL )
	{
		/* ファイルがオープンできなかった */
		return	GS_FALSE;
	}

	/* メッシュファイル名の読み込み */
	GFileReadString(file, FileName);
	/* フルパスのメッシュファイル名を作成する */
	gsSplitPath( GFileGetFileName( file ), Drive, Dir, NULL, NULL );
	strcpy( MeshFileName, Drive );
	strcat( MeshFileName, Dir );
	strcat( MeshFileName, FileName );

	/* メッシュデータの生成 */
	pMesh = gsMeshNew();
	/* メッシュデータの読み込み */
	if (gsMeshLoadFileEx(pMesh, MeshFileName) == GS_FALSE)
	{
		/* インスタンスドメッシュファイルのクローズ */
		GFileClose(file);
		/* メッシュを消滅させる */
		gsMeshDelete(pMesh);
		return	GS_FALSE;
	}
	/* インスタンスドメッシュをクリーンアップ */
	gsInstacendMeshCleanUp(pInstancedMesh);

	/* 新しいメッシュを設定する */
	pInstancedMesh->pMesh = pMesh;

	/* インスタンスドメッシュ情報の読み込み */
	GFileReadDword( file, &pInstancedMesh->numInstancedMeshInfo );

	/* インスタンスドメッシュ情報のを生成する */
	pInstancedMesh->pInstancedMeshInfo = new_object(sizeof(GSinstancedMeshInfo) * pInstancedMesh->numInstancedMeshInfo);

	/* インスタンスドメッシュ情報を読み込み */
	for (i = 0; i < pInstancedMesh->numInstancedMeshInfo; i++)
	{
		pInstancedMeshInfo = &pInstancedMesh->pInstancedMeshInfo[i];
		/* 面グループのインデックスを読み込む */
		GFileReadDword(file, &pInstancedMeshInfo->FaceGroupIndex);
		/* 面グループ数を読み込む */
		GFileReadDword(file, &pInstancedMeshInfo->numFaceGroups);
		/* インスタンスドメッシュパラメータ数を読み込む */
		GFileReadDword(file, &pInstancedMeshInfo->numInstance);
		/* ストレージバッファを作成する */
		pInstancedMeshInfo->pStrageBuffer = gsStorageBufferNew(pInstancedMeshInfo->numInstance * sizeof(GSinstancedMeshParam), NULL, GL_STATIC_DRAW);
		/* インスタンスドメッシュパラメータの読み込み */
		for (j = 0; j < pInstancedMeshInfo->numInstance; j++)
		{
			/* インスタンスドメッシュパラメータフラグを読み込む */
			GFileReadDwordHex(file, &InstancedMeshParamFlag);

			gsVector3Init(&Scale, 1.0f, 1.0f, 1.0f);
			if ((InstancedMeshParamFlag & GS_INDIRECT_MESH_SCALE) != 0)
			{
				GFileReadVector3(file, &Scale);
			}
			gsVector3Init(&Rotation, 0.0f, 0.0f, 0.0f);
			if ((InstancedMeshParamFlag & GS_INDIRECT_MESH_ROTATION) != 0)
			{
				GFileReadVector3(file, &Rotation);
			}
			gsVector3Init(&Position, 0.0f, 0.0f, 0.0f);
			if ((InstancedMeshParamFlag & GS_INDIRECT_MESH_POSITION) != 0)
			{
				GFileReadVector3(file, &Position);
			}
			gsVector2Init(&InstancedMeshParam.lightmapScale,  1.0f, 1.0f);
			gsVector2Init(&InstancedMeshParam.lightmapOffset, 0.0f, 0.0f);
			if ((InstancedMeshParamFlag & GS_INDIRECT_MESH_LIGHTMAP) != 0)
			{
				GFileReadTexCoord(file, &InstancedMeshParam.lightmapScale);
				GFileReadTexCoord(file, &InstancedMeshParam.lightmapOffset);
			}
			/* ワールド変換行列の作成 */
			gsMatrix4Scale(&ScaleMatrix, Scale.x, Scale.y, Scale.z);
			gsMatrix4YawPitchRoll(&RotateMatrix, Rotation.y, Rotation.x, Rotation.z);
			gsMatrix4Translate(&TranslateMatrix, Position.x, Position.y, Position.z);
			gsMatrix4Multiply(&InstancedMeshParam.worldMatrix, &ScaleMatrix, &RotateMatrix);
			gsMatrix4Multiply(&InstancedMeshParam.worldMatrix, &InstancedMeshParam.worldMatrix, &TranslateMatrix);
			/* 法線ベクトル用の変換行列の作成 */
			InstancedMeshParam.normalMatrix = InstancedMeshParam.worldMatrix;
			InstancedMeshParam.normalMatrix.m[3][0] = 0.0f;
			InstancedMeshParam.normalMatrix.m[3][1] = 0.0f;
			InstancedMeshParam.normalMatrix.m[3][2] = 0.0f;
			gsMatrix4Inverse(&InstancedMeshParam.normalMatrix, &InstancedMeshParam.normalMatrix);
			gsMatrix4Transpose(&InstancedMeshParam.normalMatrix, &InstancedMeshParam.normalMatrix);
			/* ストレージバッファの更新 */
			gsStorageBufferUpdate(pInstancedMeshInfo->pStrageBuffer, sizeof(GSinstancedMeshParam), sizeof(GSinstancedMeshParam) * j, &InstancedMeshParam);
		}
	}
	/* インスタンスドメッシュファイルのクローズ */
	GFileClose( file );

	return	GS_TRUE;
}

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
)
{
	GSuint					i, j;

	/* インスタンスドメッシュの描画*/
	for (i = 0; i < pInstancedMesh->numInstancedMeshInfo; i++)
	{
		/* ストレージバッファをバインド */
		gsStorageBufferBind(pInstancedMesh->pInstancedMeshInfo[i].pStrageBuffer, bufferLocation);
		/* 面グループごとに描画する */
		for (j = 0; j < pInstancedMesh->pInstancedMeshInfo[i].numFaceGroups; j++)
		{
			gsMeshDrawFaceGroupInstancedEx(
				pInstancedMesh->pMesh,
				pInstancedMesh->pInstancedMeshInfo[i].FaceGroupIndex + j,
				pInstancedMesh->pInstancedMeshInfo[i].numInstance
			);
		}
	}
}

/********** End of File ******************************************************/
