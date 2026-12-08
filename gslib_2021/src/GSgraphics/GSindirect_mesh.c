/******************************************************************************
* File Name : GSindirect_mesh.c                 Ver : 1.00  Date : 2025-05-22
*
* Description :
*
*		インダイレクトメッシュ．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include	"GSindirect_mesh.h"
#include    "GSindirect_mesh_shader.h"
#include	"GSvector3.h"
#include	"GSmatrix4.h"
#include	"GSfile_path.h"
#include	"heap.h"
#include	"gfile.h"
#include	"GSfrustum.h"
#include	<opengl_ext.h>
#include	<string.h>

/****** 定数宣言 *************************************************************/

#define GS_INDIRECT_MESH_HEADER_HAS_LOD		(1 << 0)
#define GS_INDIRECT_MESH_SCALE				(1 << 0)
#define GS_INDIRECT_MESH_ROTATION			(1 << 1)
#define GS_INDIRECT_MESH_POSITION			(1 << 2)
#define GS_INDIRECT_MESH_LIGHTMAP			(1 << 3)
#define GS_INDIRECT_MESH_BOUNDING_SPHERE	(1 << 4)
#define GS_INDIRECT_MESH_INDICES_RANGE		(1 << 5)
#define GS_INDIRECT_MESH_LOD				(1 << 6)

/****** データ型宣言 *********************************************************/

/*----- インダイレクト描画構造体 --------------------------------------------*/

typedef struct {
	GLuint  count;					/* プリミティブ数			*/
	GLuint  instanceCount;			/* インスタンシング数		*/
	GLuint  firstIndex;				/* 開始インデックス		    */
	GLint   baseVertex;				/* 頂点データの開始位置  	*/
	GLuint  baseInstance;			/* インスタンシング開始位置 */
} DrawElementsIndirectCommand;

/*----- インスタンスデータ構造体 ---------------------------------------------*/

typedef	struct {
	GSmatrix4	worldMatrix;		/* ワールド変換行列(頂点座標用）		*/
	GSmatrix4	normalMatrix;		/* ワールド変換行列(法線ベクトル用）	*/
	GSvector2	lightmapScale;		/* ライトマップ用のuv座標のスケール値	*/
	GSvector2	lightmapOffset;		/* ライトマップ用のuv座標のオフセット	*/
} GSinstanceData;

/*----- バウンディングスフィアデータ構造体 -----------------------------------*/

typedef struct {
	GSvector4	boundingShpeher;	/* バウンディングスフィア				*/
} GSboundingShpeher;

/*----- LODパラメータ構造体 -------------------------------------------------*/

typedef struct {
	GSvector4	lodParams;			/* LODパラメータ						*/
} GSlodParam;

/****** 変数宣言 *************************************************************/

/* LODカリング用のシェーダー */
static GSshaderProgram* s_pLodCullingShader = NULL;
/* 視野錐台カリング用のシェーダー */
static GSshaderProgram* s_pFrustumCullingShader = NULL;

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
)
{
	GSindirectMesh*	pIndirectMesh;
	pIndirectMesh = new_object( sizeof(GSindirectMesh) );
	memset(pIndirectMesh, 0, sizeof(GSindirectMesh) );
	return	pIndirectMesh;
}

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
)
{
	/*  インダイレクトメッシュをクリーンアップ */
	gsIndirectMeshCleanUp(pIndirectMesh);

	/*  インダイレクトメッシュの削除 */
	del_object(pIndirectMesh);
}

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
)
{
	pIndirectMesh->bHasLodMesh = GL_FALSE;
	/* インダイレクトメッシュ情報の削除 */
	del_object(pIndirectMesh->pIndirectCommandInfo);
	pIndirectMesh->pIndirectCommandInfo = NULL;
	/* インダイレクトバッファの削除 */
	glDeleteBuffers(1, &pIndirectMesh->IndirectBuffer);
	pIndirectMesh->IndirectBuffer = 0;
	/* インスタンスバッファの削除 */
	glDeleteBuffers(1, &pIndirectMesh->InstanceBuffer);
	pIndirectMesh->InstanceBuffer = 0;
	/* カリングバッファの削除 */
	glDeleteBuffers(1, &pIndirectMesh->BoundingSphereBuffer);
	pIndirectMesh->BoundingSphereBuffer = 0;
	/* カリングバッファの削除 */
	glDeleteBuffers(1, &pIndirectMesh->LodParamsBuffer);
	pIndirectMesh->LodParamsBuffer = 0;
	/* メッシュを削除 */
	if (pIndirectMesh->pMesh != NULL)
	{
		gsMeshDelete(pIndirectMesh->pMesh);
		pIndirectMesh->pMesh = NULL;
	}
}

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
	GSindirectMesh*	pIndirectMesh,		/* インダイレクトメッシュ		*/
	const char*		pszFileName			/* ファイル名					*/
)
{
	GFILE							file;
	GSindirectCommandInfo*			pIndirectCommandInfo;
	GSmesh*							pMesh;
	char							MeshFileName[_MAX_PATH];
	char							FileName[_MAX_FNAME];
	char							Drive[_MAX_DRIVE];
	char							Dir[_MAX_DIR];
	GSuint							i;
	GSuint							IndirectMeshHeader;
	GSuint							IndirectMeshParamFlag;
	GSvector3						Position;
	GSvector3						Rotation;
	GSvector3						Scale;
	GSmatrix4						ScaleMatrix;
	GSmatrix4						RotateMatrix;
	GSmatrix4						TranslateMatrix;
	GSuint							numIndirectParams;
	DrawElementsIndirectCommand*	pIndirectCommands;
	GSinstanceData*					pInstanceDatas;
	GSboundingShpeher*				pBoundingShperes;
	GSlodParam*						pLodParams;

	/* インダイレクトメッシュファイルをオープンする */
	if ( ( file = GFileOpen( pszFileName, "r" ) ) == NULL )
	{
		/* ファイルがオープンできなかった */
		return	GS_FALSE;
	}
	/* インダイレクトメッシュヘッダを読み込む */
	GFileReadDwordHex(file, &IndirectMeshHeader);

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
		/* インダイレクトメッシュファイルのクローズ */
		GFileClose(file);
		/* メッシュを消滅させる */
		gsMeshDelete(pMesh);
		return	GS_FALSE;
	}
	/* インダイレクトメッシュをクリーンアップ */
	gsIndirectMeshCleanUp(pIndirectMesh);

	/* LOD用のメッシュを持っているか？ */
	pIndirectMesh->bHasLodMesh = (IndirectMeshHeader & GS_INDIRECT_MESH_HEADER_HAS_LOD) ? GS_TRUE : GS_FALSE;

	/* 新しいメッシュを設定する */
	pIndirectMesh->pMesh = pMesh;

	/* インダイレクトメッシュ情報の読み込み */
	GFileReadDword( file, &pIndirectMesh->numIndirectCommandInfo );

	/* インダイレクトメッシュ情報のを生成する */
	pIndirectMesh->pIndirectCommandInfo = new_object(sizeof(GSindirectCommandInfo) * pIndirectMesh->numIndirectCommandInfo);

	/* インダイレクトコマンド情報を読み込み */
	for (i = 0; i < pIndirectMesh->numIndirectCommandInfo; i++)
	{
		pIndirectCommandInfo = &pIndirectMesh->pIndirectCommandInfo[i];
		/* マテリアルインデックスを読み込む */
		GFileReadDword(file, &pIndirectCommandInfo->MaterialIndex);
		/* 面グループのインデックスを読み込む */
		GFileReadDword(file, &pIndirectCommandInfo->IndirectCommandIndex);
		/* 面グループ数を読み込む */
		GFileReadDword(file, &pIndirectCommandInfo->numIndirectCommandIndex);
	}

	/* インダイレクトメッシュパラメータ数を読み込む */
	GFileReadDword(file, &numIndirectParams);
	pIndirectMesh->numIndirectParams = numIndirectParams;
	/* インダイレクトコマンド配列を確保 */
	pIndirectCommands = new_object(sizeof(DrawElementsIndirectCommand) * numIndirectParams);
	/* インスタンスパラメータ配列を確保 */
	pInstanceDatas = new_object(sizeof(GSinstanceData) * numIndirectParams);
	/* バウンディングスフィア配列を確保 */
	pBoundingShperes = new_object(sizeof(GSboundingShpeher) * numIndirectParams);
	/* LODパラメータ配列を確保 */
	pLodParams = new_object(sizeof(GSlodParam) * numIndirectParams);
	/* インダイレクトメッシュパラメータの読み込み */
	for (i = 0; i < numIndirectParams; i++)
	{
		DrawElementsIndirectCommand* pCommand = &pIndirectCommands[i];
		GSinstanceData* pInstance = &pInstanceDatas[i];
		GSboundingShpeher* pBoundingShpere = &pBoundingShperes[i];
		GSlodParam* pLodParam = &pLodParams[i];

		/* インダイレクトメッシュパラメータフラグを読み込む */
		GFileReadDwordHex(file, &IndirectMeshParamFlag);

		gsVector3Init(&Scale, 1.0f, 1.0f, 1.0f);
		if ((IndirectMeshParamFlag & GS_INDIRECT_MESH_SCALE) != 0)
		{
			GFileReadVector3(file, &Scale);
		}
		gsVector3Init(&Rotation, 0.0f, 0.0f, 0.0f);
		if ((IndirectMeshParamFlag & GS_INDIRECT_MESH_ROTATION) != 0)
		{
			GFileReadVector3(file, &Rotation);
		}
		gsVector3Init(&Position, 0.0f, 0.0f, 0.0f);
		if ((IndirectMeshParamFlag & GS_INDIRECT_MESH_POSITION) != 0)
		{
			GFileReadVector3(file, &Position);
		}
		gsVector2Init(&pInstance->lightmapScale,  1.0f, 1.0f);
		gsVector2Init(&pInstance->lightmapOffset, 0.0f, 0.0f);
		if ((IndirectMeshParamFlag & GS_INDIRECT_MESH_LIGHTMAP) != 0)
		{
			GFileReadTexCoord(file, &pInstance->lightmapScale);
			GFileReadTexCoord(file, &pInstance->lightmapOffset);
		}
		gsVector4Init(&pBoundingShpere->boundingShpeher, 0.0f, 0.0f, 0.0f, 0.0f);
		if ((IndirectMeshParamFlag & GS_INDIRECT_MESH_BOUNDING_SPHERE) != 0)
		{
			GFileReadColor(file, &pBoundingShpere->boundingShpeher);
		}
		gsVector4Init(&pLodParam->lodParams, 0.0f, FLT_MAX, pBoundingShpere->boundingShpeher.w, 0.0f);
		if ((IndirectMeshParamFlag & GS_INDIRECT_MESH_LOD) != 0) {
			GFileReadColor(file, &pLodParam->lodParams);
		}
		memset(pCommand, 0, sizeof(DrawElementsIndirectCommand));
		if ((IndirectMeshParamFlag & GS_INDIRECT_MESH_INDICES_RANGE) != 0)
		{
			GFileReadDword(file, &pCommand->firstIndex);
			GFileReadDword(file, &pCommand->count);
			pCommand->baseInstance  = i;
			pCommand->baseVertex    = 0;
			pCommand->instanceCount = 1;
		}
		/* ワールド変換行列の作成 */
		gsMatrix4Scale(&ScaleMatrix, Scale.x, Scale.y, Scale.z);
		gsMatrix4YawPitchRoll(&RotateMatrix, Rotation.y, Rotation.x, Rotation.z);
		gsMatrix4Translate(&TranslateMatrix, Position.x, Position.y, Position.z);
		gsMatrix4Multiply(&pInstance->worldMatrix, &ScaleMatrix, &RotateMatrix);
		gsMatrix4Multiply(&pInstance->worldMatrix, &pInstance->worldMatrix, &TranslateMatrix);
		/* 法線ベクトル用の変換行列の作成 */
		pInstance->normalMatrix = pInstance->worldMatrix;
		pInstance->normalMatrix.m[3][0] = 0.0f;
		pInstance->normalMatrix.m[3][1] = 0.0f;
		pInstance->normalMatrix.m[3][2] = 0.0f;
		gsMatrix4Inverse(&pInstance->normalMatrix, &pInstance->normalMatrix);
		gsMatrix4Transpose(&pInstance->normalMatrix, &pInstance->normalMatrix);
	}
	/* インダイレクトメッシュファイルのクローズ */
	GFileClose( file );

	/* インダイレクトコマンドバッファを作成する */
	glGenBuffers(1, &pIndirectMesh->IndirectBuffer);
	glBindBuffer(GL_DRAW_INDIRECT_BUFFER, pIndirectMesh->IndirectBuffer);
	glBufferData(GL_DRAW_INDIRECT_BUFFER, sizeof(DrawElementsIndirectCommand) * numIndirectParams, pIndirectCommands, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
	/* インスタンスバッファを作成する */
	glGenBuffers(1, &pIndirectMesh->InstanceBuffer);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, pIndirectMesh->InstanceBuffer);
	glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(GSinstanceData)* numIndirectParams, pInstanceDatas, GL_STATIC_COPY);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	/* バウンディングスフィアを作成する */
	glGenBuffers(1, &pIndirectMesh->BoundingSphereBuffer);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, pIndirectMesh->BoundingSphereBuffer);
	glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(GSboundingShpeher) * numIndirectParams, pBoundingShperes, GL_STATIC_COPY);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	/* LODパラメータを作成する */
	glGenBuffers(1, &pIndirectMesh->LodParamsBuffer);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, pIndirectMesh->LodParamsBuffer);
	glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(GSlodParam)* numIndirectParams, pLodParams, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

	/* インダイレクトコマンド配列を削除する */
	del_object(pIndirectCommands);
	/* インスタンスデータ配列を削除する */
	del_object(pInstanceDatas);
	/* バウンディングスフィア配列を削除する */
	del_object(pBoundingShperes);
	/* LODパラメータ配列を削除する */
	del_object(pLodParams);

	return	GS_TRUE;
}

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
)
{
	GSuint					i;
	GSfloat					AlphaTestRef;

	/* レンダリングモードの退避 */
	glPushAttrib(GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);
	/* アルファテストの値を取得 */
	glGetFloatv(GL_ALPHA_TEST_REF, &AlphaTestRef);

	/*　頂点バッファ、インデックスバッファをバインドする */
	gsMeshBindVertexArray(pIndirectMesh->pMesh);
	/* インスタンスバッファを設定する */
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bufferLocation, pIndirectMesh->InstanceBuffer);
	/* インダイレクトバッファを設定する */
	glBindBuffer(GL_DRAW_INDIRECT_BUFFER, pIndirectMesh->IndirectBuffer);

	/* インダイレクトメッシュの描画*/
	for (i = 0; i < pIndirectMesh->numIndirectCommandInfo; i++)
	{
		GSindirectCommandInfo* pIndirectCommandInfo = &pIndirectMesh->pIndirectCommandInfo[i];
		DrawElementsIndirectCommand* base = NULL;
		/* マテリアルを設定する */
		gsMeshSetMaterialEx(pIndirectMesh->pMesh, pIndirectCommandInfo->MaterialIndex);
		/* 描画する */
		glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT,
			&base[pIndirectCommandInfo->IndirectCommandIndex],
			pIndirectCommandInfo->numIndirectCommandIndex, sizeof(DrawElementsIndirectCommand));
	}
	/* インダイレクトバッファの解除 */
	glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
	/* インスタンスバッファの解除 */
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	/* 頂点配列オブジェクトの解除 */
	glBindVertexArray(0);

	/* アルファテストの値を戻す */
	glAlphaFunc(GL_GREATER, AlphaTestRef);
	/* レンダリングモードの復帰 */
	glPopAttrib();
}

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
	GSindirectMesh*		pIndirectMesh,		/* インダイレクトメッシュ		*/
	const GSmatrix4*	pModelMatrix,		/* モデリング変換行列			*/
	const GSmatrix4*	pViewMatrix,		/* ビュー変換行列				*/
	const GSmatrix4*	pProjectionMatrix,	/* プロジェクション変換行列		*/
	GSshaderProgram*	pComputeShader		/* カリング用シェーダー			*/
)
{
	GSfrustum Frustum;
	static const GLuint LocalSizeX = 64;
	GLuint Location;
	GLint CurrentProgram;
	GLuint numGroupsX;

	/* 現在アクティブなシェーダープログラムのIDを取得 */
	glGetIntegerv(GL_CURRENT_PROGRAM, &CurrentProgram);

	/* 視錐台パラメータを作成 */
	gsFrustumFromMatrices(&Frustum, pViewMatrix, pProjectionMatrix);
	/* コンピュートシェーダーを有効にする */
	gsShaderProgramBegin(pComputeShader);
	/* 座標変換行列をシェーダーに設定 */
	Location = gsShaderProgramUniform(pComputeShader, "gs_ModelMatrix");
	glUniformMatrix4fv(Location, 1, GL_FALSE, (GLfloat*)pModelMatrix);
	Location = gsShaderProgramUniform(pComputeShader, "gs_ViewMatrix");
	glUniformMatrix4fv(Location, 1, GL_FALSE, (GLfloat*)pViewMatrix);
	Location = gsShaderProgramUniform(pComputeShader, "gs_ProjectionMatrix");
	glUniformMatrix4fv(Location, 1, GL_FALSE, (GLfloat*)pProjectionMatrix);
	/* 視錐台をシェーダーに設定 */
	Location = gsShaderProgramUniform(pComputeShader, "gs_FrustumPlanes");
	glUniform4fv(Location, 6, (GLfloat*)Frustum.Planes);
	/* インダイレクトコマンド用のバッファをバインドする */
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, pIndirectMesh->IndirectBuffer);
	/* バウンディングスフィア用のバッファをバインドする */
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, pIndirectMesh->BoundingSphereBuffer);
	/* LODパラメータのバッファをバインドする */
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, pIndirectMesh->LodParamsBuffer);
	/* コンピュートシェーダーを実行する */
	numGroupsX = (pIndirectMesh->numIndirectParams	+ (LocalSizeX - 1)) / LocalSizeX;
	glDispatchCompute(numGroupsX, 1, 1);
	/* コンピュートシェーダーを無効にする */
	gsShaderProgramEnd(pComputeShader);
	/* メモリバリアを設定する */
	glMemoryBarrier(GL_COMMAND_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT);

	/* 実行前のシェーダープログラムを復帰させる */
	glUseProgram(CurrentProgram);
}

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
)
{
	GSmatrix4		ModelMatrix;
	GSmatrix4		ViewMatrix;
	GSmatrix4		ProjectionMatrix;
	/* LOD用のメッシュを持っているか？ */
	if (pIndirectMesh->bHasLodMesh == GS_FALSE)
	{
		return;
	}
	/* 座標変換行列を取得 */
	gsMatrix4GetModelViewProjectionFromOpenGL(
		&ModelMatrix, &ViewMatrix, &ProjectionMatrix, NULL
	);
	/* LODカリングを実行 */
	gsIndirectMeshCulling(pIndirectMesh,
		&ModelMatrix, &ViewMatrix, &ProjectionMatrix, s_pLodCullingShader);
}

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
)
{
	GSmatrix4		ModelMatrix;
	GSmatrix4		ViewMatrix;
	GSmatrix4		ProjectionMatrix;
	/* 座標変換行列を取得 */
	gsMatrix4GetModelViewProjectionFromOpenGL(
		&ModelMatrix, &ViewMatrix, &ProjectionMatrix, NULL
	);
	/* 視錐台カリングを実行 */
	gsIndirectMeshCulling(pIndirectMesh,
		&ModelMatrix, &ViewMatrix, &ProjectionMatrix, s_pFrustumCullingShader);
}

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
)
{
	if (s_pLodCullingShader == NULL)
	{
		/* LODカリングシェーダーの作成 */
		s_pLodCullingShader = gsShaderProgramNew();
		gsShaderProgramCompleShaderFromString(s_pLodCullingShader, GL_COMPUTE_SHADER, pIndirectMeshLodCullingShaderSource);
		gsShaderProgramLinkShader(s_pLodCullingShader);
	}
	if (s_pFrustumCullingShader == NULL)
	{
		/* 視錐台カリングシェーダーの作成 */
		s_pFrustumCullingShader = gsShaderProgramNew();
		gsShaderProgramCompleShaderFromString(s_pFrustumCullingShader, GL_COMPUTE_SHADER, pIndirectMeshFrustumCullingShaderSource);
		gsShaderProgramLinkShader(s_pFrustumCullingShader);
	}
}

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
)
{
	if (s_pLodCullingShader != NULL)
	{
		gsShaderProgramDelete(s_pLodCullingShader);
		s_pLodCullingShader = NULL;
	}
	if (s_pFrustumCullingShader != NULL)
	{
		gsShaderProgramDelete(s_pFrustumCullingShader);
		s_pFrustumCullingShader = NULL;
	}
}

/********** End of File ******************************************************/
