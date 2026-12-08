/******************************************************************************
* File Name : GSgraphics.c                       Ver : 1.00  Date : 2002-07-31
*
* Description :
*
*       ゲームシステム用 グラフィックス処理．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include	"GSgraphics.h"
#include	"GSvector3.h"
#include	"GSmatrix4.h"
#include	"GSquaternion.h"
#include	"GScolor.h"
#include    "GSload_texture_file.h"
#include	"GSshader.h"
#include	"GSrender_target.h"
#include    "GSuniform_block.h"
#include	"GSreflection_probe.h"
#include	"GSfile_path.h"
#include    "GSspritefont.h"
#include	"GSstorage_buffer.h"
#include	"GSindirect_mesh_shader.h"
#include	"GSgraphics_util.h"

#include	<stddef.h>
#include	<GL/glu.h>

/****** 定数宣言 *************************************************************/

#define	GS_MESH_MAX			 1024	/* メッシュデータの最大数		*/
#define	GS_SKELETON_MAX		 1024	/* スケルトンデータの最大数		*/
#define	GS_ANIMATION_MAX	 1024	/* アニメーションデータの最大数	*/
#define	GS_TEXTURE_MAX		 1024	/* テクスチャデータの最大数		*/
#define	GS_OCTREE_MAX		 1024	/* オクツリーデータの最大数		*/
#define	GS_SHADER_MAX		 1024	/* シェーダーデータの最大数		*/
#define	GS_RENDER_TARGET_MAX 1024	/* レンダーターゲットの最大数   */
#define	GS_UNIFORM_BLOCK_MAX 1024	/* UniformBlockの最大数         */
#define	GS_STRAGE_BUFFER_MAX 1024	/* StorageBufferの最大数        */
#define	GS_INDIRECT_MESH_MAX 1024	/* インダイレクトメッシュの最大数 */

#define	GS_MATRIX_MAX		256		/* 変換行列の最大数				*/

/****** 関数プロトタイプ宣言 *************************************************/

void initialize_opengl_ext(void);	/* OpenGL拡張の初期化			*/
void gsInitLightmap(void);			/* ライトマップの初期化			*/
void gsCleanupLightmap(void);		/* ライトマップのクリーンアップ */

/****** 変数宣言 *************************************************************/

/* メッシュ，スケルトン，アニメーション,テクスチャデータ */
static GSmesh*		    s_pMeshs[ GS_MESH_MAX ];
static GSskeleton*	    s_pSkeletons[ GS_SKELETON_MAX ];
static GSanimation*	    s_pAnimations[ GS_ANIMATION_MAX ];
static GStexture*	    s_pTextures[ GS_TEXTURE_MAX ];
static GSoctree*	    s_pOctrees[ GS_OCTREE_MAX ];
static GSshaderProgram*	s_pShaders[ GS_SHADER_MAX ];
static GSrendertarget*  s_pRenderTargets[ GS_RENDER_TARGET_MAX ];
static GSunifomBlock*   s_pUniformBlocks[ GS_UNIFORM_BLOCK_MAX ];
static GSstorageBuffer* s_pStorageBuffers[ GS_STRAGE_BUFFER_MAX ];
static GSindirectMesh*  s_pIndirectMeshs[ GS_INDIRECT_MESH_MAX ];

/* セルシェーディング用パラメータ */
static GSvector3	s_CelShadeLightPosition = { 1.0f, 1.0f, 1.0f };
static GSfloat		s_CelShadeLineWidth     = 1.5f;
static GSuint		s_CelShadeTexture       = 0;
static GScolor		s_CelShadeLineColor		= { 0.0f, 0.0f, 0.0f, 1.0f };

/* テクスチャのカラーキーのモード */
static GSenum		s_TexColorKeyMode = GS_TEXCOLOR_KEY_DISABLE;
static GSbyte		s_TexColorKeyR = 0;
static GSbyte		s_TexColorKeyG = 0;
static GSbyte		s_TexColorKeyB = 0;

/* バインド中のスケルトンナンバ */
static GSuint		s_BindSkeleton = 0;

/* アニメーション変換行列 */
static GSmatrix4	s_AnimationMatrices[ GS_MATRIX_MAX ];

/* 姿勢変換行列 */
static GSmatrix4	s_SkeletonMatrices[ GS_MATRIX_MAX ];

/* 座標変換行列 */
static GSmatrix4	s_TransformMatrices[ GS_MATRIX_MAX ];

/* 各種状態フラグ */
static GSboolean	s_bSkinMesh                = GS_TRUE;
static GSboolean	s_bCalculateSkeleton       = GS_TRUE;
static GSboolean	s_bCelShade                = GS_FALSE;
static GSboolean	s_bDefaultSkinMeshShader   = GS_FALSE;
static GSboolean	s_bDefaultMeshShader       = GS_FALSE;
static GSboolean	s_bDefaultOctreeShader     = GS_FALSE;
static GSboolean	s_bDefaultIndirectMeshShader = GS_FALSE;
static GSboolean	s_bDefaultShaderMode       = GS_FALSE;
static GSboolean	s_bFrustumCulling          = GS_FALSE;
static GSboolean	s_bReflectionProbe         = GS_TRUE;
static GSboolean	s_bIndirectMeshReflectionProbeViewPosition = GS_TRUE;

/* 文字フォント情報 */
static GSbitfield	s_FontCode     = GS_FONT_NORMAL;
static GSuint		s_FontPoint    = 10;
static GSuint		s_FontCharSet  = SHIFTJIS_CHARSET;
static char			s_FontName[32] = "ＭＳ ゴシック";

/* テキストの表示位置 */
static GSvector2	s_TextPosition = { 0.0f, 0.0f };

/* 実行中のシェーダー番号 */
static GSuint		s_ExecuteShader                = 0;
static GSuint		s_ExecuteDefaultSkinMeshShader = 0;
static GSuint		s_ExecuteDefaultMeshShader     = 0;
static GSuint		s_ExecuteDefaultOctreeShader   = 0;
static GSuint		s_ExecuteDefaultIndirectMeshShader = 0;

/* レンダーターゲットスタックのサイズ */
#define	GS_RENDER_TARGET_STACK_MAX 32
/* 退避中のビューポートサイズ */
static GLint s_Viewport[GS_RENDER_TARGET_STACK_MAX][4];
/* 退避中のフレームバッファオブジェクト */
static GLuint s_FrameBufferBinding[GS_RENDER_TARGET_STACK_MAX];
/* レンダーターゲットの退避数 */
static GSuint s_NumRenderTargetStack = 0;
// 現在使用中のレンダーターゲットID
static GSuint s_RenderTargetID = 0;

/* 視錐台 */
static GSfrustum s_Frustum;

/* 視錐台用カリング用のオブジェクトスケール値 */
static float s_FrustumCullingObjectScale = 1.0f;

/* リムライトのカラー */
static GScolor s_RimLightColor = { 0.0f, 0.0f, 0.0f, 1.0f };
/* リムライトに指定するべき乗パラメータ */
static GSfloat s_RimLightExponent = 5.0f;

/* ディザ半透明のα値 */
static GSfloat s_DitheredTransparency = 1.0f;

/*=============================================================================
*
* Purpose : グラフィックシステムの初期化．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInitGraphics
(
	void
)
{
	GSuint		i;

	/* OpenGL拡張の初期化*/
	initialize_opengl_ext();

	/* 各種リソースの初期化 */
	for ( i = 0; i < GS_MESH_MAX; i++ )
	{
		gsDeleteMesh( i );
	}
	for ( i = 0; i < GS_SKELETON_MAX; i++ )
	{
		gsDeleteSkeleton( i );
	}
	for ( i = 0; i < GS_ANIMATION_MAX; i++ )
	{
		gsDeleteAnimation( i );
	}
	for ( i = 0; i < GS_TEXTURE_MAX; i++ )
	{
		gsDeleteTexture( i );
	}
	for ( i = 0; i < GS_OCTREE_MAX; i++ )
	{
		gsDeleteOctree( i );
	}
	for (i = 0; i < GS_SHADER_MAX; i++)
	{
		gsDeleteShader( i );
	}
	for (i = 0; i < GS_RENDER_TARGET_MAX; i++)
	{
		gsDeleteRenderTarget( i );
	}
	for (i = 0; i < GS_UNIFORM_BLOCK_MAX; i++)
	{
		gsDeleteUniformBlock(i);
	}
	for (i = 0; i < GS_STRAGE_BUFFER_MAX; i++)
	{
		gsDeleteStorageBuffer(i);
	}
	for (i = 0; i < GS_INDIRECT_MESH_MAX; i++)
	{
		gsDeleteIndirectMesh(i);
	}

	/* セルシェードパラメータの初期化 */
	gsVector3Init( &s_CelShadeLightPosition, 1.0f, 1.0f, 1.0f );
	s_CelShadeLineWidth = 1.5f;
	s_CelShadeTexture   = 0;
	gsColorInit( &s_CelShadeLineColor, 0.0f, 0.0f, 0.0f, 1.0f );

	/* テクスチャのカラーキーの初期化 */
	s_TexColorKeyMode = GS_TEXCOLOR_KEY_DISABLE;
	s_TexColorKeyR    = 0;
	s_TexColorKeyG    = 0;
	s_TexColorKeyB    = 0;

	/* バインド中のスケルトンの初期化 */
	s_BindSkeleton = 0;

	/* アニメーション変換行列の初期化 */
	for ( i = 0; i < GS_MATRIX_MAX; i++ )
	{
		gsMatrix4Identity( &s_AnimationMatrices[i] );
	}

	/* 姿勢変換行列の初期化 */
	for ( i = 0; i < GS_MATRIX_MAX; i++ )
	{
		gsMatrix4Identity( &s_SkeletonMatrices[i] );
	}

	/* 座標変換行列の初期化 */
	for ( i = 0; i < GS_MATRIX_MAX; i++ )
	{
		gsMatrix4Identity( &s_TransformMatrices[i] );
	}

	/* 文字フォント情報の初期化 */
	s_FontCode  = GS_FONT_NORMAL;
	s_FontPoint = 10;
	s_FontCharSet = SHIFTJIS_CHARSET;
	strcpy( s_FontName, "ＭＳ ゴシック" );

	/* テキストの表示位置を初期化 */
	s_TextPosition.x = 0.0f;
	s_TextPosition.y = 0.0f;

	/* 各種状態フラグの初期化 */
	s_bSkinMesh              = GS_TRUE;
	s_bCalculateSkeleton     = GS_TRUE;
	s_bCelShade              = GS_FALSE;
    s_bDefaultSkinMeshShader = GS_FALSE;
    s_bDefaultMeshShader     = GS_FALSE;
	s_bDefaultOctreeShader   = GS_FALSE;
	s_bDefaultShaderMode     = GS_FALSE;
	s_bFrustumCulling        = GS_FALSE;
	s_bReflectionProbe       = GS_TRUE;
	s_bIndirectMeshReflectionProbeViewPosition = GS_TRUE;

	/* デフォルトシェーダーの初期化 */
    s_ExecuteShader                = 0;
    s_ExecuteDefaultSkinMeshShader = 0;
    s_ExecuteDefaultMeshShader     = 0;
	s_ExecuteDefaultOctreeShader   = 0;
	s_ExecuteDefaultIndirectMeshShader = 0;

	/* レンダーターゲットスタックの初期化 */
	s_NumRenderTargetStack = 0;

	/* ライトマップの初期化 */
	gsInitLightmap();
	/* リフレクションプローブの初期化 */
	gsInitReflectionProbe();
	/* 補助ライトの初期化 */
	gsInitAuxLight();
	/* キューブマップのシームレスサンプリング */
	glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

	/* ２Ⅾスプライトの初期化 */
	gsInitSprite2D();
	/* ３Ⅾスプライトの初期化 */
	gsInitSprite3D();
	/* スプライトフォントの初期化 */
	gsInitSpriteFont();
	/* インダイレクトメッシュの初期化  */
	gsInitIndirectMesh();
}

/*=============================================================================
*
* Purpose : グラフィックシステムの終了処理．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsFinishGraphics
(
	void
)
{
	GSuint		i;

	/* 各種リソースの解放を行う */
	for ( i = 0; i < GS_MESH_MAX; i++ )
	{
		gsDeleteMesh( i );
	}
	for ( i = 0; i < GS_SKELETON_MAX; i++ )
	{
		gsDeleteSkeleton( i );
	}
	for ( i = 0; i < GS_ANIMATION_MAX; i++ )
	{
		gsDeleteAnimation( i );
	}
	for ( i = 0; i < GS_TEXTURE_MAX; i++ )
	{
		gsDeleteTexture( i );
	}
	for ( i = 0; i < GS_OCTREE_MAX; i++ )
	{
		gsDeleteOctree( i );
	}
	for (i = 0; i < GS_SHADER_MAX; i++)
	{
		gsDeleteShader(i);
	}
	for (i = 0; i < GS_RENDER_TARGET_MAX; i++)
	{
		gsDeleteRenderTarget(i);
	}
	for (i = 0; i < GS_UNIFORM_BLOCK_MAX; i++)
	{
		gsDeleteUniformBlock(i);
	}
	for (i = 0; i < GS_STRAGE_BUFFER_MAX; i++)
	{
		gsDeleteStorageBuffer(i);
	}
	for (i = 0; i < GS_INDIRECT_MESH_MAX; i++)
	{
		gsDeleteIndirectMesh(i);
	}

	/* ライトマップの削除 */
	gsCleanupLightmap();
	/* リフレクションプローブの削除 */
	gsCleanupReflectionProbe();
	/* 補助ライトの削除 */
	gsCleanupAuxLight();
	/* シャドウマップの削除 */
	gsDeleteShadowMap();

	/* ２Ⅾスプライトの終了処理 */
	gsFinishSprite2D();
	/* ３Ⅾスプライトの終了処理 */
	gsFinishSprite3D();
	/* スプライトフォントの終了処理 */
	gsFinishSpriteFont();
	/* インダイレクトメッシュの終了処理  */
	gsFinishIndirectMesh();
}

/*=============================================================================
*
* Purpose : メッシュデータの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadMesh
(
	GSuint			MeshID,				/* メッシュＩＤ				*/
	const char*		pszMshFileName		/* メッシュファイル名		*/
)
{
	if (s_bDefaultShaderMode == GS_TRUE)
	{
		/* シェーダー専用のメッシュデータの読み込み */
		return gsLoadMeshEx(MeshID, pszMshFileName);
	}
	else
	{
		/* 固定機能パイプラインのメッシュデータの読み込み */
		return gsLoadMeshFixed(MeshID, pszMshFileName);
	}
}

/*=============================================================================
*
* Purpose : メッシュデータの読み込み．（固定機能パイプライン専用）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadMeshFixed
(
	GSuint			MeshID,				/* メッシュＩＤ				*/
	const char*		pszMshFileName		/* メッシュファイル名		*/
)
{
	GSboolean		Result;

	/* メッシュデータが既に存在するか？ */
	if ( s_pMeshs[ MeshID ] == NULL )
	{
		/* メッシュデータの生成 */
		s_pMeshs[ MeshID ] = gsMeshNew();
	}

	/* メッシュデータの読み込み */
	Result = gsMeshLoadFile( s_pMeshs[ MeshID ], pszMshFileName );

	/* 読み込みに失敗した場合は生成したメッシュデータを削除する */
	if ( Result == GS_FALSE )
	{
		gsDeleteMesh( MeshID );
	}

	return	Result;
}

/*=============================================================================
*
* Purpose : メッシュデータの読み込み．（シェーダー専用）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadMeshEx
(
	GSuint			MeshID,				/* メッシュＩＤ				*/
	const char*		pszMshFileName		/* メッシュファイル名		*/
)
{
	GSboolean		Result;

	/* メッシュデータが既に存在するか？ */
	if (s_pMeshs[MeshID] == NULL)
	{
		/* メッシュデータの生成 */
		s_pMeshs[MeshID] = gsMeshNew();
	}

	/* メッシュデータの読み込み */
	Result = gsMeshLoadFileEx(s_pMeshs[MeshID], pszMshFileName);

	/* 読み込みに失敗した場合は生成したメッシュデータを削除する */
	if (Result == GS_FALSE)
	{
		gsDeleteMesh(MeshID);
	}

	return	Result;
}

/*=============================================================================
*
* Purpose : スケルトンデータファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadSkeleton
(
	GSuint			SkeletonID,			/* スケルトンＩＤ			*/
	const char*		pszSklFileName		/* スケルトンファイル名		*/
)
{
	GSboolean		Result;

	/* スケルトンデータが既に存在するか？ */
	if ( s_pSkeletons[ SkeletonID ] == NULL )
	{
		/* スケルトンデータの生成 */
		s_pSkeletons[ SkeletonID ] = gsSkeletonNew();
	}

	/* スケルトンデータの読み込み */
	Result = gsSkeletonLoadFile( s_pSkeletons[ SkeletonID ], pszSklFileName );

	/* 読み込みに失敗した場合は生成したスケルトンデータを削除する */
	if ( Result == GS_FALSE )
	{
		gsDeleteSkeleton( SkeletonID );
	}

	return	Result;
}

/*=============================================================================
*
* Purpose : アニメーションデータファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadAnimation
(
	GSuint			AnimationID,		/* アニメーションＩＤ		*/
	const char*		pszAnmFileName		/* アニメーションファイル名	*/
)
{
	GSboolean		Result;

	/* アニメーションデータが既に存在するか？ */
	if ( s_pAnimations[ AnimationID ] == NULL )
	{
		/* アニメーションデータの生成 */
		s_pAnimations[ AnimationID ] = gsAnimationNew();
	}

	/* アニメーションデータの読み込み */
	Result = gsAnimationLoadFile( s_pAnimations[ AnimationID ], pszAnmFileName );

	/* 読み込みに失敗した場合は生成したアニメーションデータを削除する */
	if ( Result == GS_FALSE )
	{
		gsDeleteAnimation( AnimationID );
	}

	return	Result;
}

/*=============================================================================
*
* Purpose : スキニングメッシュファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadSkinMesh
(
	GSuint		MeshID,				/* メッシュＩＤ		        */
	const char* pszMeshFileName		/* メッシュファイル名	    */
)
{
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char path[_MAX_PATH];
	GSboolean result = GS_TRUE;
	gsSplitPath(pszMeshFileName, drive, dir, fname, NULL);

	/* メッシュファイルの読み込み */
	result &= gsLoadMesh(MeshID, pszMeshFileName);

	/* スケルトンファイルの読み込み */
	gsMakePath(path, drive, dir, fname, ".skl");
	result &= gsLoadSkeleton(MeshID, path);

	/* アニメーションファイルの読み込み */
	gsMakePath(path, drive, dir, fname, ".anm");
	result &= gsLoadAnimation(MeshID, path);

	return result;
}

/*=============================================================================
*
* Purpose : スキニングメッシュファイルの読み込み．（固定機能パイプライン専用）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadSkinMeshFixed
(
	GSuint		MeshID,				/* メッシュＩＤ		        */
	const char* pszMeshFileName		/* メッシュファイル名	    */
)
{
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char path[_MAX_PATH];
	GSboolean result = GS_FALSE;
	gsSplitPath(pszMeshFileName, drive, dir, fname, NULL);

	/* メッシュファイルの読み込み */
	result &= gsLoadMeshFixed(MeshID, pszMeshFileName);

	/* スケルトンファイルの読み込み */
	gsMakePath(path, drive, dir, fname, ".skl");
	result &= gsLoadSkeleton(MeshID, path);

	/* アニメーションファイルの読み込み */
	gsMakePath(path, drive, dir, fname, ".anm");
	result &= gsLoadAnimation(MeshID, path);

	return result;
}

/*=============================================================================
*
* Purpose : スキニングメッシュファイルの読み込み．（シェーダー専用）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadSkinMeshEx
(
	GSuint		MeshID,				/* メッシュＩＤ		        */
	const char* pszMeshFileName		/* メッシュファイル名	    */
)
{
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char path[_MAX_PATH];
	GSboolean result = GS_FALSE;
	gsSplitPath(pszMeshFileName, drive, dir, fname, NULL);

	/* メッシュファイルの読み込み */
	result &= gsLoadMeshEx(MeshID, pszMeshFileName);

	/* スケルトンファイルの読み込み */
	gsMakePath(path, drive, dir, fname, ".skl");
	result &= gsLoadSkeleton(MeshID, path);

	/* アニメーションファイルの読み込み */
	gsMakePath(path, drive, dir, fname, ".anm");
	result &= gsLoadAnimation(MeshID, path);

	return result;
}

/*=============================================================================
*
* Purpose : テクスチャデータの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadTexture
(
	GSuint			TextureID,			/* テクスチャＩＤ			*/
	const char*		pszTexFileName		/* テクスチャファイル名		*/
)
{
	GStexture*		pTexture;

	/* テクスチャデータの読み込み */
	pTexture = gsLoadTextureFile(pszTexFileName);
	if (pTexture == NULL) {
		return GS_FALSE;
	}
	/* バインドレステクスチャのハンドルを常駐する */
	gsTextureMakeHandleResident(pTexture);

	/* 既にテクスチャがあった場合は削除  */
	if (s_pTextures[TextureID] != NULL)
	{
		gsDeleteTexture(TextureID);
	}
	/* テクスチャデータの更新 */
	s_pTextures[TextureID] = pTexture;

	return GS_TRUE;
}

/*=============================================================================
*
* Purpose : テクスチャデータの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadTextureEx
(
	GSuint			TextureID,			/* テクスチャＩＤ			*/
	const char*		pszTexFileName,		/* テクスチャファイル名		*/
	GSenum			Wrap,				/* ラップモード				*/
	GSenum			Filter,				/* フィルタ					*/
	GSboolean		GenMipmap			/* ミップマップ自動生成		*/
) 
{
	GStexture*		pTexture;

	/* テクスチャデータの読み込み */
	pTexture = gsLoadTextureFile(pszTexFileName);
	if (pTexture == NULL) {
		return GS_FALSE;
	}

	glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
	/* ミップマップの自動生成 */
	if (GenMipmap == GS_TRUE) {
		gsTextureGenerateMipmap(pTexture);
	}
	gsBindTexture(TextureID);
	/* ラップモードの設定 */
	if (Wrap == GS_TEX_CLAMP) {
		glTexParameteri(pTexture->Type, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(pTexture->Type, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(pTexture->Type, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	}
	/* テクスチャフィルタの設定 */
	if (Filter == GS_TEX_NEAREST) {
		if (pTexture->Mipmap <= 1) {
			glTexParameteri(pTexture->Type, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(pTexture->Type, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		} else {
			glTexParameteri(pTexture->Type, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
			glTexParameteri(pTexture->Type, GL_TEXTURE_MAG_FILTER, GL_NEAREST_MIPMAP_NEAREST);
		}
	} else if (Filter == GS_TEX_LINEAR) {
		if (pTexture->Mipmap == 1) {
			glTexParameteri(pTexture->Type, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(pTexture->Type, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		} else {
			glTexParameteri(pTexture->Type, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(pTexture->Type, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		}
	}
	glBindTexture(pTexture->Type, 0);
	glPopAttrib();

	/* バインドレステクスチャのハンドルを常駐する */
	gsTextureMakeHandleResident(pTexture);

	/* 既にテクスチャがあった場合は削除  */
	if (s_pTextures[TextureID] != NULL)
	{
		gsDeleteTexture(TextureID);
	}
	/* テクスチャデータの更新 */
	s_pTextures[TextureID] = pTexture;

	return GS_TRUE;
}

/*=============================================================================
*
* Purpose : オクツリーデータの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadOctree
(
	GSuint			OctreeID,			/* オクツリーＩＤ			*/
	const char* pszOctFileName			/* オクツリーファイル名		*/
)
{
	if (s_bDefaultShaderMode == GS_TRUE)
	{
		/* シェーダー専用のオクツリーデータの読み込み */
		return gsLoadOctreeEx(OctreeID, pszOctFileName);
	}
	else
	{
		/* 固定機能パイプラインのオクツリーデータの読み込み */
		return gsLoadOctreeFixed(OctreeID, pszOctFileName);
	}
}

/*=============================================================================
*
* Purpose : オクツリーデータの読み込み．(固定機能パイプライン用）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadOctreeFixed
(
	GSuint			OctreeID,			/* オクツリーＩＤ			*/
	const char*		pszOctFileName		/* オクツリーファイル名		*/
)
{
	GSboolean		Result;

	/* オクツリーデータが既に存在するか？ */
	if ( s_pOctrees[ OctreeID ] == NULL )
	{
		/* オクツリーデータの生成 */
		s_pOctrees[ OctreeID ] = gsOctreeNew();
	}

	/* オクツリーデータの読み込み */
	Result = gsOctreeLoadFile( s_pOctrees[ OctreeID ], pszOctFileName );

	/* 読み込みに失敗した場合は生成したオクツリーデータを削除する */
	if ( Result == GS_FALSE )
	{
		gsDeleteOctree( OctreeID );
	}

	return	Result;
}

/*=============================================================================
*
* Purpose : オクツリーデータの読み込み．(シェーダー対応）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadOctreeEx
(
	GSuint			OctreeID,			/* オクツリーＩＤ			*/
	const char*		pszOctFileName		/* オクツリーファイル名		*/
)
{
	GSboolean		Result;

	/* オクツリーデータが既に存在するか？ */
	if (s_pOctrees[OctreeID] == NULL)
	{
		/* オクツリーデータの生成 */
		s_pOctrees[OctreeID] = gsOctreeNew();
	}

	/* オクツリーデータの読み込み */
	Result = gsOctreeLoadFileEx(s_pOctrees[OctreeID], pszOctFileName);

	/* 読み込みに失敗した場合は生成したオクツリーデータを削除する */
	if (Result == GS_FALSE)
	{
		gsDeleteOctree(OctreeID);
	}

	return	Result;
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadIndirectMesh
(
	GSuint			IndirectMeshID,		/* インダイレクトメッシュＩＤ		*/
	const char*		pszInstFileName		/* インダイレクトメッシュファイル名	*/
)
{
	if (s_bDefaultShaderMode == GS_TRUE)
	{
		/* シェーダー専用のインダイレクトメッシュの読み込み */
		return gsLoadIndirectMeshEx(IndirectMeshID, pszInstFileName);
	}
	else
	{
		/* 固定機能パイプラインのインダイレクトメッシュの読み込み */
		return gsLoadIndirectMeshFixed(IndirectMeshID, pszInstFileName);
	}
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュの読み込み．(固定機能パイプライン用）※未対応
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadIndirectMeshFixed
(
	GSuint			IndirectMeshID,		/* インダイレクトメッシュＩＤ		*/
	const char*		pszInstFileName		/* インダイレクトメッシュファイル名	*/
)
{
	/* 未対応のためシェーダー対応の読み込みを呼び出す */
	return gsLoadIndirectMeshEx(IndirectMeshID, pszInstFileName);
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュの読み込み．(シェーダー対応）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadIndirectMeshEx
(
	GSuint			IndirectMeshID,		/* インダイレクトメッシュＩＤ		*/
	const char*		pszInstFileName		/* インダイレクトメッシュファイル名	*/
)
{
	GSboolean		Result;

	/* インダイレクトメッシュが既に存在しない？ */
	if (s_pIndirectMeshs[IndirectMeshID] == NULL)
	{
		/* インダイレクトメッシュの生成 */
		s_pIndirectMeshs[IndirectMeshID] = gsIndirectMeshNew();
	}

	/* インダイレクトメッシュの読み込み */
	Result = gsIndirectMeshLoadFileEx(s_pIndirectMeshs[IndirectMeshID], pszInstFileName);

	/* 読み込みに失敗した場合は生成したインダイレクトメッシュを削除する */
	if (Result == GS_FALSE)
	{
		gsDeleteIndirectMesh(IndirectMeshID);
	}

	return	Result;
}

/*=============================================================================
*
* Purpose : テクスチャデータの透明色の指定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsTextureColorKey
(
	GSubyte			ColorKeyR,			/* 赤成分					*/
	GSubyte			ColorKeyG,			/* 青成分					*/
	GSubyte			ColorKeyB			/* 緑成分					*/
)
{
	/* 透明色の設定をする */
	s_TexColorKeyR = ColorKeyR;
	s_TexColorKeyG = ColorKeyG;
	s_TexColorKeyB = ColorKeyB;
}

/*=============================================================================
*
* Purpose : テクスチャデータの透明色モードの指定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsTextureColorKeyMode
(
	GSenum			ColorKeyMode		/* カラーキーモード			*/
)
{
	/* 透明色の選択方法の設定 */
	s_TexColorKeyMode = ColorKeyMode;
}

/*=============================================================================
*
* Purpose : メッシュデータの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteMesh
(
	GSuint			MeshID				/* メッシュＩＤ				*/
)
{
	if ( s_pMeshs[ MeshID ] != NULL )
	{
		/* メッシュデータを消滅させる */
		gsMeshDelete( s_pMeshs[ MeshID ] );

		s_pMeshs[ MeshID ] = NULL;
	}
}

/*=============================================================================
*
* Purpose : スケルトンデータの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteSkeleton
(
	GSuint			SkeletonID			/* スケルトンＩＤ			*/
)
{
	if ( s_pSkeletons[ SkeletonID ] != NULL )
	{
		/* スケルトンデータを消滅させる */
		gsSkeletonDelete( s_pSkeletons[ SkeletonID ] );

		s_pSkeletons[ SkeletonID ] = NULL;
	}
}

/*=============================================================================
*
* Purpose : アニメーションデータファイルの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteAnimation
(
	GSuint			AnimationID			/* アニメーションＩＤ		*/
)
{
	if ( s_pAnimations[ AnimationID ] != NULL )
	{
		/* アニメーションデータを消滅させる */
		gsAnimationDelete( s_pAnimations[ AnimationID ] );

		s_pAnimations[ AnimationID ] = NULL;
	}
}

/*=============================================================================
*
* Purpose : スキンメッシュデータの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteSkinMesh
(
	GSuint			MeshID				/* メッシュＩＤ				*/
)
{
	gsDeleteMesh(MeshID);
	gsDeleteSkeleton(MeshID);
	gsDeleteAnimation(MeshID);
}

/*=============================================================================
*
* Purpose : テクスチャデータファイルの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteTexture
(
	GSuint			TextureID			/* テクスチャＩＤ		*/
)
{
	if ( s_pTextures[ TextureID ] != NULL )
	{
		/* アニメーションデータを消滅させる */
		gsTextureDelete( s_pTextures[ TextureID ] );

		s_pTextures[ TextureID ] = NULL;
	}
}

/*=============================================================================
*
* Purpose : オクツリーデータの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteOctree
(
	GSuint			OctreeID				/* オクツリーＩＤ		*/
)
{
	if ( s_pOctrees[ OctreeID ] != NULL )
	{
		/* オクツリーデータを消滅させる */
		gsOctreeDelete( s_pOctrees[ OctreeID ] );

		s_pOctrees[ OctreeID ] = NULL;
	}
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteIndirectMesh
(
	GSuint			IndirectMeshID				/* オクツリーＩＤ		*/
)
{
	if (s_pIndirectMeshs[IndirectMeshID] != NULL)
	{
		/* インダイレクトメッシュを消滅させる */
		gsIndirectMeshDelete(s_pIndirectMeshs[IndirectMeshID]);

		s_pIndirectMeshs[IndirectMeshID] = NULL;
	}
}

/*=============================================================================
*
* Purpose : メッシュの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawMesh
(
	GSuint			MeshID				/* メッシュＩＤ				*/
)
{
	if (s_bDefaultShaderMode == GS_TRUE)
	{
		// デフォルトシェーダーを使って描画
		gsDrawMeshEx(MeshID);
	}
	else
	{
		// 固定機能パイプラインを使って描画
		gsDrawMeshFixed(MeshID);
	}
}

/*=============================================================================
*
* Purpose : メッシュの描画．(インスタンシング）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawMeshInstanced
(
	GSuint			MeshID,				/* メッシュＩＤ				*/
	GLsizei			instancedCount		/* インスタンス数			*/
)
{
	gsDrawMeshInstancedEx(MeshID, instancedCount);
}

/*=============================================================================
*
* Purpose : メッシュの描画．(固定機能パイプライン専用）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawMeshFixed
(
	GSuint			MeshID				/* メッシュＩＤ				*/
)
{
	GSskeleton*		pSkeleton;
	GSmesh*			pMesh;

	/* メッシュデータを取得する */
	if ( ( pMesh = s_pMeshs[ MeshID ] ) == NULL )
	{
		return;
	}

	/* 視錐台カリングを行う */
	if (s_bFrustumCulling == GS_TRUE)
	{
		GSvector3 center;
		GSmatrix4 modelMatrix;
		/* ワールド変換行列を取得 */
		gsMatrix4GetModelViewProjectionFromOpenGL(&modelMatrix, NULL, NULL, NULL);
		/* メッシュのバウンディングスフィアを座標変換 */
		gsVector3Transform(&center, &pMesh->Center, &modelMatrix);
		/* 視錐台内にバウンディングスフィアがあるか？ */
		if (gsIsSphereInsideFrustum(&center, pMesh->fRadius * s_FrustumCullingObjectScale) == GS_FALSE)
		{
			return;
		}
	}

	/* バインド中のスケルトンの取得 */
	pSkeleton = s_pSkeletons[ s_BindSkeleton ];

	/* スキニングメッシュを描画するか？ */
	if ( s_bSkinMesh == GS_TRUE && pSkeleton != NULL && pMesh->numWeights > 0 )
	{
		/* スケルトンの自動計算が設定されているか？ */
		if ( s_bCalculateSkeleton == GS_TRUE)
		{
			/* 姿勢変換行列の計算を行う */
			gsCalculateSkeleton( NULL, s_AnimationMatrices, s_SkeletonMatrices );
		}

		/* 最終的な座標変換行列を計算する */
		gsSkeletonCalculateTransform
		(
			pSkeleton,
			s_TransformMatrices,
			s_SkeletonMatrices
		);

		/* セルシェーディングを行うか？ */
		if ( s_bCelShade == GS_TRUE )
		{
			/* セルシェーディングを使って描画する */
			gsMeshDrawSkinCelShade
			(
				pMesh,
				s_TransformMatrices,
				s_pTextures[ s_CelShadeTexture ],
				&s_CelShadeLightPosition,
				&s_CelShadeLineColor,
				s_CelShadeLineWidth
			);
		}
		else
		{
			/* メッシュを描画する */
			gsMeshDrawSkin( pMesh, s_TransformMatrices );
		}
	}
	else
	{
		/* セルシェーディングを行うか？ */
		if ( s_bCelShade == GS_TRUE )
		{
			/* セルシェーディングを使ってメッシュを描画する */
			gsMeshDrawCelShade
			(
				pMesh,
				s_pTextures[ s_CelShadeTexture ],
				&s_CelShadeLightPosition,
				&s_CelShadeLineColor,
				s_CelShadeLineWidth
			);
		}
		else
		{
			/* メッシュを描画する */
			gsMeshDraw( pMesh );
		}
	}
}

/*=============================================================================
*
* Purpose : メッシュの描画．(OpenGL 3.0以降）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawMeshEx
(
	GSuint			MeshID				/* メッシュＩＤ				*/
)
{
	GSskeleton*		pSkeleton;
	GSmesh*			pMesh;

	/* メッシュデータを取得する */
	if ((pMesh = s_pMeshs[MeshID]) == NULL)
	{
		return;
	}

	/* 視錐台カリングを行う */
	if (s_bFrustumCulling == GS_TRUE)
	{
		GSvector3 center;
		GSmatrix4 modelMatrix;
		/* ワールド変換行列を取得 */
		gsMatrix4GetModelViewProjectionFromOpenGL(&modelMatrix, NULL, NULL, NULL);
		/* メッシュのバウンディングスフィアを座標変換 */
		gsVector3Transform(&center, &pMesh->Center, &modelMatrix);
		/* 視錐台内にバウンディングスフィアがあるか？ */
		if (gsIsSphereInsideFrustum(&center, pMesh->fRadius * s_FrustumCullingObjectScale) == GS_FALSE)
		{
			return;
		}
	}

	/* バインド中のスケルトンの取得 */
	pSkeleton = s_pSkeletons[s_BindSkeleton];

	/* スキニングメッシュを描画するか？ */
	if (s_bSkinMesh == GS_TRUE && pSkeleton != NULL && pMesh->numWeights > 0)
	{
		/* スケルトンの自動計算が設定されているか？ */
		if (s_bCalculateSkeleton == GS_TRUE)
		{
			/* 姿勢変換行列の計算を行う */
			gsCalculateSkeleton(NULL, s_AnimationMatrices, s_SkeletonMatrices);
		}
		/* 最終的な座標変換行列を計算する */
		gsSkeletonCalculateTransform
		(
			pSkeleton,
			s_TransformMatrices,
			s_SkeletonMatrices
		);
        /* デフォルトのシェーダーの設定 */
        if (s_bDefaultSkinMeshShader == GS_TRUE) {
            gsBeginDefaultShader(s_ExecuteDefaultSkinMeshShader);
        }
        /* ボーンの変換行列の設定 */
        gsSetShaderParamArrayMatrix4("gs_BoneMatrices", gsSkeletonGetNumBones(pSkeleton), s_TransformMatrices);
        /* メッシュを描画する */
        gsMeshDrawEx(pMesh);
        /* デフォルトのシェーダーを解除 */
        if (s_bDefaultSkinMeshShader == GS_TRUE) {
			gsEndDefaultShader();
        }
	}
    else
    {
        /* デフォルトのシェーダーの設定 */
        if (s_bDefaultMeshShader == GS_TRUE) {
            gsBeginDefaultShader(s_ExecuteDefaultMeshShader);
        }
        /* メッシュを描画する */
        gsMeshDrawEx(pMesh);
        /* デフォルトのシェーダーの解除 */
        if (s_bDefaultMeshShader == GS_TRUE) {
			gsEndDefaultShader();
		}
    }
}

/*=============================================================================
*
* Purpose : メッシュの描画．(インスタンシング用）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawMeshInstancedEx
(
	GSuint			MeshID,				/* メッシュＩＤ				*/
	GLsizei			instancedCount		/* インスタンス数			*/
)
{
	GSskeleton* pSkeleton;
	GSmesh* pMesh;

	/* メッシュデータを取得する */
	if ((pMesh = s_pMeshs[MeshID]) == NULL)
	{
		return;
	}

	/* バインド中のスケルトンの取得 */
	pSkeleton = s_pSkeletons[s_BindSkeleton];

	/* スキニングメッシュを描画するか？ */
	if (s_bSkinMesh == GS_TRUE && pSkeleton != NULL && pMesh->numWeights > 0)
	{
		/* デフォルトのシェーダーの設定 */
		if (s_bDefaultSkinMeshShader == GS_TRUE) {
			gsBeginDefaultShader(s_ExecuteDefaultSkinMeshShader);
		}
		/* メッシュを描画する */
		gsMeshDrawInstancedEx(pMesh, instancedCount);
		/* デフォルトのシェーダーを解除 */
		if (s_bDefaultSkinMeshShader == GS_TRUE) {
			gsEndDefaultShader();
		}
	}
	else
	{
		/* デフォルトのシェーダーの設定 */
		if (s_bDefaultMeshShader == GS_TRUE) {
			gsBeginDefaultShader(s_ExecuteDefaultMeshShader);
		}
		/* メッシュを描画する */
		gsMeshDrawInstancedEx(pMesh, instancedCount);
		/* デフォルトのシェーダーの解除 */
		if (s_bDefaultMeshShader == GS_TRUE) {
			gsEndDefaultShader();
		}
	}
}

/*=============================================================================
*
* Purpose : オクツリーの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawOctree
(
	GSuint			OctreeID				/* オクツリーＩＤ				*/
)
{
	if (s_bDefaultShaderMode == GS_TRUE)
	{
		/* デフォルトシェーダーを使って描画 */
		gsDrawOctreeEx(OctreeID, NULL, NULL);
	}
	else
	{
		/* 固定機能パイプラインを使って描画 */
		gsDrawOctreeFixed(OctreeID);
	}
}

/*=============================================================================
*
* Purpose : オクツリーの描画．(固定機能パイプライン専用）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawOctreeFixed
(
	GSuint			OctreeID				/* オクツリーＩＤ				*/
)
{
	GSoctree*		pOctree;

	/* オクツリーデータを取得する */
	if ( ( pOctree = s_pOctrees[ OctreeID ] ) == NULL )
	{
		return;
	}
	/* オクツリーの描画 */
	gsOctreeDraw( pOctree );
}

/*=============================================================================
*
* Purpose : オクツリーの描画．(シェーダー対応）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawOctreeEx
(
	GSuint				OctreeID,			/* オクツリーＩＤ		*/
	const GSmatrix4*	pProjectionMatrix,	/* 透視変換行列			*/
	const GSmatrix4*	pViewMatix			/* 視野変換行列			*/
)
{
	GSoctree*		pOctree;
    GSmatrix4       ProjectionMatrix;
    GSmatrix4       ViewMatix;

	/* オクツリーデータを取得する */
	if ((pOctree = s_pOctrees[OctreeID]) == NULL)
	{
		return;
	}
    /* 透視変換行列の設定 */
    if (pProjectionMatrix == NULL) 
    {
        glGetFloatv(GL_PROJECTION_MATRIX, (GLfloat*)&ProjectionMatrix);
    }
    else 
    {
        ProjectionMatrix = *pProjectionMatrix;
    }
    /* 視野行列の設定 */
    if (pViewMatix == NULL)
    {
        glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat*)&ViewMatix);
    }
    else
	{
        ViewMatix = *pViewMatix;
    }
    /* デフォルトのシェーダーの設定 */
    if (s_bDefaultOctreeShader == GS_TRUE)
	{
        gsBeginDefaultShader(s_ExecuteDefaultOctreeShader);
		gsBindEnvironmentReflectionTexture();
		gsBindLightmapDefaultTexture();
    }
	/* オクツリーの描画 */
	gsOctreeDrawEx(pOctree, &ProjectionMatrix, &ViewMatix);   
    /* デフォルトのシェーダーの解除 */
    if (s_bDefaultOctreeShader == GS_TRUE)
	{
		gsEndDefaultShader();
    }
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawIndirectMesh
(
	GSuint			IndirectMeshID		/* インダイレクトメッシュＩＤ	*/
)
{
	if (s_bDefaultShaderMode == GS_TRUE)
	{
		/* デフォルトシェーダーを使って描画 */
		gsDrawIndirectMeshEx(IndirectMeshID);
	}
	else
	{
		/* 固定機能パイプラインを使って描画 */
		gsDrawIndirectMeshFixed(IndirectMeshID);
	}
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュの描画．(固定機能パイプライン専用）※未対応
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawIndirectMeshFixed
(
	GSuint			IndirectMeshID		/* インダイレクトメッシュＩＤ	*/
)
{
	/* 固定機能パイプライン描画は現在未対応のためシェーダー用を呼び出す */
	gsDrawIndirectMeshEx(IndirectMeshID);
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュの描画．(シェーダー対応）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawIndirectMeshEx
(
	GSuint			IndirectMeshID		/* インダイレクトメッシュＩＤ	*/
)
{
	GSindirectMesh* pIndirectMesh;

	/* インダイレクトメッシュを取得する */
	if ((pIndirectMesh = s_pIndirectMeshs[IndirectMeshID]) == NULL)
	{
		return;
	}
	/* 視錐台カリングを実行 */
	gsIndirectMeshFrustumCulling(pIndirectMesh);

	/* デフォルトのシェーダーの設定 */
	if (s_bDefaultIndirectMeshShader == GS_TRUE)
	{
		gsBeginDefaultShader(s_ExecuteDefaultIndirectMeshShader);
		/* デフォルトのライトマップの設定 */
		gsBindLightmapDefaultTexture();
		/* リフレクションプローブを視点の位置を基準に設定する */
		if (s_bIndirectMeshReflectionProbeViewPosition == GS_TRUE)
		{
			GSmatrix4 ViewMatrix;
			GSvector3 ViewPosition;
			gsMatrix4GetModelViewProjectionFromOpenGL(NULL, &ViewMatrix, NULL, NULL);
			gsMatrix4GetLookAtParamRH(&ViewMatrix, &ViewPosition, NULL, NULL);
			gsBindReflectionProbeTexture(&ViewPosition);
		}
	}

	/* インダイレクトメッシュの描画 */
	gsIndirectMeshDrawEx(pIndirectMesh, 0);

	/* デフォルトのシェーダーの解除 */
	if (s_bDefaultIndirectMeshShader == GS_TRUE)
	{
		gsEndDefaultShader();
	}
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュ用のLODカリング情報を更新する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUpdateIndirectMeshLod
(
	GSuint			IndirectMeshID		/* インダイレクトメッシュＩＤ	*/
)
{
	GSindirectMesh* pIndirectMesh;
	/* インダイレクトメッシュを取得する */
	if ((pIndirectMesh = s_pIndirectMeshs[IndirectMeshID]) == NULL)
	{
		return;
	}
	/* LODカリングを実行 */
	gsIndirectMeshUpdateLod(pIndirectMesh);
}

/*=============================================================================
*
* Purpose : テクスチャをバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindTexture
(
	GSuint			TextureID			/* テクスチャＩＤ			*/
)
{
	GStexture*		pTexture;

	if (TextureID >= GS_TEXTURE_MAX)
	{
		return;
	}
	if ( ( pTexture = s_pTextures[ TextureID ] ) == NULL )
	{
		return;
	}

	/* テクスチャをバインドする */
	gsTextureBind( s_pTextures[ TextureID ] );
}

/*=============================================================================
*
* Purpose : テクスチャをバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindTextureEx
(
	GSuint			TextureID,			/* テクスチャＩＤ			*/
	GSuint			Unit				/* テクスチャユニットの番号 */
)
{
	// 現在のアクティブテクスチャを取得する
	GLint activeTextureUnit;
	glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTextureUnit);
	// アクティブテクスチャを変更する
	glActiveTexture(GL_TEXTURE0 + Unit);
	gsBindTexture(TextureID);
	// アクティブテクスチャを元に戻す
	glActiveTexture(activeTextureUnit);
}

/*=============================================================================
*
* Purpose : テクスチャをアンバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindTexture
(
	GSuint			TextureID			/* テクスチャＩＤ			*/
)
{
	GStexture*		pTexture;

	if (TextureID >= GS_TEXTURE_MAX)
	{
		return;
	}
	if ((pTexture = s_pTextures[TextureID]) == NULL)
	{
		return;
	}
	gsTextureUnbind(s_pTextures[TextureID]);
}

/*=============================================================================
*
* Purpose : テクスチャハンドルを取得する．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint64
gsGetTextureHandle
(
	GSuint			TextureID			/* テクスチャＩＤ			*/
)
{
	GStexture* pTexture;

	if (TextureID >= GS_TEXTURE_MAX)
	{
		return 0;
	}
	if ((pTexture = s_pTextures[TextureID]) == NULL)
	{
		return 0;
	}
	return gsTextureGetHandle(s_pTextures[TextureID]);
}

/*=============================================================================
*
* Purpose : テクスチャをアンバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindTextureEx
(
	GSuint			TextureID,			/* テクスチャＩＤ			*/
	GSuint			UnitNo				/* テクスチャユニットの番号 */
)
{
	glActiveTexture(GL_TEXTURE0 + UnitNo);
	gsUnbindTexture(TextureID);
	glActiveTexture(GL_TEXTURE0);
}

/*=============================================================================
*
* Purpose : スケルトンをバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindSkeleton
(
	GSuint			SkeletonID			/* スケルトンＩＤ			*/
)
{
	/* スケルトンをバインドする */
	s_BindSkeleton = SkeletonID;
}

/*=============================================================================
*
* Purpose : アニメーションをバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindAnimation
(
	GSuint			AnimationID,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo,		/* アニメーションナンバ		*/
	GSfloat			fTimer				/* アニメーションタイマ		*/
)
{
	gsCalculateAnimation(AnimationID, AnimationNo, fTimer, s_AnimationMatrices);
}

/*=============================================================================
*
* Purpose : アニメーションをバインドする．（ 線形補間 ）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindAnimationLerp
(
	GSuint			AnimationID1,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo1,		/* アニメーションナンバ		*/
	GSfloat			fTimer1,			/* アニメーションタイマ		*/
	GSuint			AnimationID2,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo2,		/* アニメーションナンバ		*/
	GSfloat			fTimer2,			/* アニメーションタイマ		*/
	GSfloat			fLerp				/* 補間値					*/
)
{
	gsCalculateAnimationLerp(
		AnimationID1, AnimationNo1, fTimer1,
		AnimationID2, AnimationNo2, fTimer2,
		fLerp,
		s_AnimationMatrices
	);
}

/*=============================================================================
*
* Purpose : アニメーションをバインドする．（ 線形補間 ）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateAnimationLerp
(
	GSuint			AnimationID1,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo1,		/* アニメーションナンバ		*/
	GSfloat			fTimer1,			/* アニメーションタイマ		*/
	GSuint			AnimationID2,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo2,		/* アニメーションナンバ		*/
	GSfloat			fTimer2,			/* アニメーションタイマ		*/
	GSfloat			fLerp,				/* 補間値					*/
	GSmatrix4*		pAnimationMatrices	/*-> アニメーション変換行列	*/
)
{
	GSanimation*	pAnimation1;
	GSanimation*	pAnimation2;
	GSuint			numBones;
	GSuint			BoneNo;
	GSvector3		Scale;
	GSquaternion	Rotate;
	GSvector3		Position;
	GSvector3		Scale1;
	GSquaternion	Rotate1;
	GSvector3		Position1;
	GSvector3		Scale2;
	GSquaternion	Rotate2;
	GSvector3		Position2;

	/* ２つのアニメーションデータを取得する */
	if ( ( pAnimation1 = s_pAnimations[ AnimationID1 ] ) == NULL )
	{
		return;
	}
	if ( ( pAnimation2 = s_pAnimations[ AnimationID2 ] ) == NULL )
	{
		return;
	}

	/* ボーンデータ数を取得する */
	numBones = gsAnimationGetNumBones( pAnimation1, AnimationNo1 );

	/* アニメーション変換行列に設定する */
	for ( BoneNo = 0; BoneNo < numBones; BoneNo++ )
	{
		/* キーフレームデータを取得する */
		gsAnimationGetKeyFrame
		(
			pAnimation1,
			AnimationNo1, BoneNo, fTimer1,
			&Scale1, &Rotate1, &Position1
		);
		/* キーフレームデータを取得する */
		gsAnimationGetKeyFrame
		(
			pAnimation2,
			AnimationNo2, BoneNo, fTimer2,
			&Scale2, &Rotate2, &Position2
		);

		/* 各キーを線形補間する */
		gsVector3Lerp( &Scale, &Scale1, &Scale2, fLerp );
		gsQuaternionSlerp( &Rotate, &Rotate1, &Rotate2, fLerp );
		gsVector3Lerp( &Position, &Position1, &Position2, fLerp );

		/* 各キーを行列に変換する */
		gsMatrix4AffineTransformation(
			&pAnimationMatrices[BoneNo], &Scale, &Rotate, &Position);
	}
}

/*=============================================================================
*
* Purpose : 指定ボーンのアニメーション変換行列を計算する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateBoneAnimation
(
	GSuint			AnimationID,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo,		/* アニメーションナンバ		*/
	GSfloat			fTimer,				/* アニメーションタイマ		*/
	GSuint			BoneNo,				/* ボーン番号               */
	GSmatrix4*		pBoneMatrices		/*-> アニメーション変換行列	*/
)
{
	GSanimation*	pAnimation;
	GSvector3		Scale;
	GSquaternion	Rotate;
	GSvector3		Position;

	/* アニメーションデータが存在するか？ */
	if ((pAnimation = s_pAnimations[AnimationID]) == NULL)
	{
		gsMatrix4Identity(pBoneMatrices);
		return;
	}

	/* キーフレームデータを取得する */
	gsAnimationGetKeyFrame
	(
		pAnimation,
		AnimationNo, BoneNo, fTimer,
		&Scale, &Rotate, &Position
	);

	/* 各キーを行列に変換する */
	gsMatrix4AffineTransformation(
		pBoneMatrices, &Scale, &Rotate, &Position);
}

/*=============================================================================
*
* Purpose : 指定ボーンのアニメーション変換行列を計算する．（ 線形補間 ）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateBoneAnimationLerp
(
	GSuint			AnimationID1,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo1,		/* アニメーションナンバ		*/
	GSfloat			fTimer1,			/* アニメーションタイマ		*/
	GSuint			AnimationID2,		/* アニメーションＩＤ		*/
	GSuint			AnimationNo2,		/* アニメーションナンバ		*/
	GSfloat			fTimer2,			/* アニメーションタイマ		*/
	GSuint			BoneNo,				/* ボーン番号               */
	GSfloat			fLerp,				/* 補間値					*/
	GSmatrix4*		pBoneMatrices		/*-> アニメーション変換行列	*/
)
{
	GSanimation*	pAnimation1;
	GSanimation*	pAnimation2;
	GSvector3		Scale;
	GSquaternion	Rotate;
	GSvector3		Position;
	GSvector3		Scale1;
	GSquaternion	Rotate1;
	GSvector3		Position1;
	GSvector3		Scale2;
	GSquaternion	Rotate2;
	GSvector3		Position2;

	/* ２つのアニメーションデータを取得する */
	if ((pAnimation1 = s_pAnimations[AnimationID1]) == NULL)
	{
		return;
	}
	if ((pAnimation2 = s_pAnimations[AnimationID2]) == NULL)
	{
		return;
	}

	/* キーフレームデータを取得する */
	gsAnimationGetKeyFrame
	(
		pAnimation1,
		AnimationNo1, BoneNo, fTimer1,
		&Scale1, &Rotate1, &Position1
	);
	/* キーフレームデータを取得する */
	gsAnimationGetKeyFrame
	(
		pAnimation2,
		AnimationNo2, BoneNo, fTimer2,
		&Scale2, &Rotate2, &Position2
	);
	/* 各キーを線形補間する */
	gsVector3Lerp(&Scale, &Scale1, &Scale2, fLerp);
	gsQuaternionSlerp(&Rotate, &Rotate1, &Rotate2, fLerp);
	gsVector3Lerp(&Position, &Position1, &Position2, fLerp);

	/* 各キーを行列に変換する */
	gsMatrix4AffineTransformation(
		pBoneMatrices, &Scale, &Rotate, &Position);
}

/*=============================================================================
*
* Purpose : セルシェーディング用テクスチャをバインドする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindCelShadeTexture
(
	GSuint			TextureID			/* テクチャＩＤ				*/
)
{
	/* セルシェーディング用テクスチャのバインド */
	s_CelShadeTexture = TextureID;
}

/*=============================================================================
*
* Purpose : セルシェーディング用ライトの設定をする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsLightPositionCelShade
(
	GSfloat			LightPositionX,		/* ライトｘ座標 			*/
	GSfloat			LightPositionY,		/* ライトｙ座標 			*/
	GSfloat			LightPositionZ		/* ライトｚ座標 			*/
)
{
	s_CelShadeLightPosition.x = LightPositionX;
	s_CelShadeLightPosition.y = LightPositionY;
	s_CelShadeLightPosition.z = LightPositionZ;
}

/*=============================================================================
*
* Purpose : セルシェーディングの輪郭線の太さを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsLineWidthCelShade
(
	GSfloat			LineWidth			/* 輪郭線の太さ				*/
)
{
	s_CelShadeLineWidth = LineWidth;
}

/*=============================================================================
*
* Purpose : セルシェーディングの輪郭線のカラーを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsLineColorCelShade
(
	GSfloat			LineColorR,			/* 輪郭線の色の赤成分		*/
	GSfloat			LineColorG,			/* 輪郭線の色の緑成分		*/
	GSfloat			LineColorB,			/* 輪郭線の色の青成分		*/
	GSfloat			LineColorA			/* 輪郭線のアルファ成分		*/
)
{
	s_CelShadeLineColor.r = LineColorR;
	s_CelShadeLineColor.g = LineColorG;
	s_CelShadeLineColor.b = LineColorB;
	s_CelShadeLineColor.a = LineColorA;
}

/*=============================================================================
*
* Purpose : アニメーションデータのアニメーション数を取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetNumAnimations
(
	GSuint			AnimationID			/* アニメーションＩＤ			*/
)
{
	GSanimation* pAnimation;
	if ((pAnimation = s_pAnimations[AnimationID]) == NULL)
	{
		return 0;
	}
	/* アニメーションデータ数を取得する */
	return gsAnimationGetNumAnimations(pAnimation);
}

/*=============================================================================
*
* Purpose : 指定アニメーションのボーン数を取得．
*
* Return  : ボーン数を返す．
*
*============================================================================*/
extern GSuint
gsGetAnimationNumBones
(
	GSuint			AnimationID,		/* アニメーションＩＤ			*/
	GSuint			AnimationNo			/* アニメーションナンバ			*/
)
{
	GSanimation*	pAnimation;
	if ((pAnimation = s_pAnimations[AnimationID]) == NULL)
	{
		return 0;
	}
	/* ボーンデータ数を取得する */
	return gsAnimationGetNumBones(pAnimation, AnimationNo);
}

/*=============================================================================
*
* Purpose : 指定アニメーションのキーフレームデータを取得．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetAnimationKeyFrame
(
	GSuint			AnimationID,		/* アニメーションＩＤ			*/
	GSuint			AnimationNo,		/* アニメーションナンバ			*/
	GSuint			BoneID,				/* ボーンID						*/
	GSfloat			fTimer,				/* アニメーションタイマ			*/
	GSvector3*		pScale,				/*-> 拡大縮小キー				*/
	GSquaternion*	pRotate,			/*-> 回転キー					*/
	GSvector3*		pPosition			/*-> 平行移動キー				*/
)
{
	GSanimation*	pAnimation;

	/* アニメーションデータが存在するか？ */
	if ((pAnimation = s_pAnimations[AnimationID]) == NULL)
	{
		return;
	}
	/* キーフレームデータを取得する */
	gsAnimationGetKeyFrame
	(
		pAnimation,
		AnimationNo, BoneID, fTimer,
		pScale, pRotate, pPosition
	);
}

/*=============================================================================
*
* Purpose : アニメーション変換行列を計算する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateAnimation
(
	GSuint			AnimationID,		/* アニメーションＩＤ			*/
	GSuint			AnimationNo,		/* アニメーションナンバ			*/
	GSfloat			fTimer,				/* アニメーションタイマ			*/
	GSmatrix4*		pAnimationMatrices	/*-> アニメーション変換行列		*/
)
{
	GSanimation*	pAnimation;
	GSuint			numBones;
	GSuint			BoneNo;
	GSvector3		Scale;
	GSquaternion	Rotate;
	GSvector3		Position;

	/* アニメーションデータが存在するか？ */
	if ((pAnimation = s_pAnimations[AnimationID]) == NULL)
	{
		/* アニメーションが取得できなかった場合は全て単位行列を設定する */
		for (BoneNo = 0; BoneNo < GS_MATRIX_MAX; BoneNo++)
		{
			gsMatrix4Identity(&s_AnimationMatrices[BoneNo]);

		}
		return;
	}

	/* ボーンデータ数を取得する */
	numBones = gsAnimationGetNumBones(pAnimation, AnimationNo);

	/* アニメーション変換行列に設定する */
	for (BoneNo = 0; BoneNo < numBones; BoneNo++)
	{
		/* キーフレームデータを取得する */
		gsAnimationGetKeyFrame
		(
			pAnimation,
			AnimationNo, BoneNo, fTimer,
			&Scale, &Rotate, &Position
		);

		/* 各キーを行列に変換する */
		gsMatrix4AffineTransformation(
			&pAnimationMatrices[BoneNo], &Scale, &Rotate, &Position);
	}
}

/*=============================================================================
*
* Purpose : アニメーション変換行列を設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetMatrixAnimation
(
	GSuint				numMatrices,		/* アニメーション変換行列数			*/
	const GSmatrix4*	pAnimationMatrices	/* アニメーション変換行列配列		*/
)
{
	GSuint i;
	for (i = 0; i < numMatrices; ++i) {
		s_AnimationMatrices[i] =  pAnimationMatrices[i];
	}
}

/*=============================================================================
*
* Purpose : スケルトンデータの姿勢変換行列を計算する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateSkeleton
(
	const GSmatrix4*	pParentMatrix,		/* 親のモデリング変換行列		*/
	const GSmatrix4*	pAnimationMatrices,	/* アニメーション変換行列配列	*/
	GSmatrix4*			pSkeletonMatrices	/*-> 姿勢変換行列配列			*/
)
{
	GSskeleton*		pSkeleton;

	/* スケルトンデータを取得する*/
	if ( ( pSkeleton = s_pSkeletons[ s_BindSkeleton ] ) != NULL )
	{
		/* スケルトンデータから姿勢変換行列を計算する */
		gsSkeletonCalculateOrientation
		(
			pSkeleton,
			pSkeletonMatrices,
			pParentMatrix,
			pAnimationMatrices
		);
	}
}

/*=============================================================================
*
* Purpose : スケルトンの姿勢変換行列を設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetMatrixSkeleton
(
	const GSmatrix4*	pSkeletonMatrices	/* 姿勢変換行列配列			*/
)
{
	GSuint			i;

	/* 変換行列の設定をする */
	for ( i = 0; i < gsGetSkeletonNumBones(s_BindSkeleton); i++ )
	{
		s_SkeletonMatrices[i] = pSkeletonMatrices[i];
	}
}

/*=============================================================================
*
* Purpose : スケルトンの姿勢変換行列を設定する．(旧形式）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetMatrixOrientation
(
	GSuint				numMatrices,		/* 座標変換行列数			*/
	const GSmatrix4*	pOrientationMatrices	/* 姿勢変換行列配列			*/
)
{
	GSuint			i;

	/* 変換行列の設定をする */
	for (i = 0; i < numMatrices; i++)
	{
		s_SkeletonMatrices[i] = pOrientationMatrices[i];
	}
}

/*=============================================================================
*
* Purpose : スキニングメッシュ用変換行列を計算する
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateSkinTransform
(
	const GSmatrix4*	pSkeletonMatrices,		/* 姿勢変換行列配列				*/
	GSmatrix4*			pSkinTransformMatrices	/*-> スキニングメッシュ用配列	*/
)
{
	GSskeleton*		pSkeleton;

	/* スケルトンデータを取得する*/
	if ((pSkeleton = s_pSkeletons[s_BindSkeleton]) != NULL)
	{
		/* スケルトンデータから姿勢変換行列を計算する */
		gsSkeletonCalculateTransform
		(
			pSkeleton,
			pSkinTransformMatrices,
			pSkeletonMatrices
		);
	}
}

/*=============================================================================
*
* Purpose : スケルトンデータのボーン数を取得する．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetSkeletonNumBones
(
	GSuint		SkeletonID				/* スケルトンのＩＤ 		*/
)
{
	GSskeleton*	pSkeleton;

	if ( ( pSkeleton = s_pSkeletons[ SkeletonID ] ) == NULL )
	{
		return	0;
	}

	/* スケルトンデータからボーン数を取得する */
	return	gsSkeletonGetNumBones( pSkeleton );
}

/*=============================================================================
*
* Purpose : アニメーションの終了タイマを取得する．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetEndAnimationTime
(
	GSuint		AnimationID,			/* アニメーションのＩＤ		*/
	GSuint		AnimationNo				/* アニメーションナンバ		*/
)
{
	GSanimation*	pAnimation;

	if ( ( pAnimation = s_pAnimations[ AnimationID ] ) == NULL )
	{
		return	0;
	}

	/* アニメーションデータからアニメーションの終了タイマを取得 */
	return	gsAnimationGetEndTime( pAnimation, AnimationNo );
}

/*=============================================================================
*
* Purpose : アニメーションのキーフレームの差分を取得する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetAnimationKeyFrameDelta
(
	GSuint			AnimationID,		/* アニメーションのＩＤ			*/
	GSuint			AnimationNo,		/* アニメーションナンバ			*/
	GSuint			BoneNo,				/* 取得するボーンナンバ			*/
	GSfloat			fCurrentTime,		/* 現在のキーのタイマ			*/
	GSfloat			fPrevTime,			/* 前回のキーのタイマ			*/
	GSquaternion*	pOutRotate,			/*-> ローテート値の差分			*/
	GSvector3*		pOutPosition		/*-> ポジション値の差分			*/
)
{
	GSanimation* pAnimation;

	if ((pAnimation = s_pAnimations[AnimationID]) == NULL)
	{
		return;
	}
	/* アニメーションのキーフレームの差分を取得する */
	gsAnimationGetKeyFrameDelta(
		pAnimation,
		AnimationNo, BoneNo,
		fCurrentTime, fPrevTime,
		pOutRotate, pOutPosition
	);
}

/*=============================================================================
*
* Purpose : アニメーションのキーフレームがループするか確認する．
*
* Return  : ループ再生であれば真を返す．
*
*============================================================================*/
extern GSboolean
gsIsAnimationKeyFrameLoop
(
	GSuint			AnimationID,		/* アニメーションのＩＤ		*/
	GSuint			AnimationNo			/* アニメーションナンバ		*/
)
{
	GSanimation* pAnimation;

	if ((pAnimation = s_pAnimations[AnimationID]) == NULL)
	{
		return	0;
	}
	return gsAnimationIsLoop(pAnimation, AnimationNo);
}

/*=============================================================================
*
* Purpose : テキストの描画位置を設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsTextPos
(
	GSfloat		PositoinX,		/* ｘ座標					*/
	GSfloat		PositoinY		/* ｙ座標					*/
)
{
	s_TextPosition.x = PositoinX;
	s_TextPosition.y = PositoinY;
}

/*=============================================================================
*
* Purpose : 文字フォントのパラメータを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsFontParameter
(
	GSbitfield	FontCode,		/* 文字フォントの属性		*/
	GSuint		FontPoint,		/* 文字フォントのポイント数	*/
	const char*	pszFontName		/* 文字フォント名			*/
)
{
	gsFontParameterEx(FontCode, FontPoint, pszFontName, SHIFTJIS_CHARSET);
}

/*=============================================================================
*
* Purpose : 文字フォントのパラメータを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsFontParameterEx
(
	GSbitfield	FontCode,		/* 文字フォントの属性		*/
	GSuint		FontPoint,		/* 文字フォントのポイント数	*/
	const char* pszFontName,	/* 文字フォント名			*/
	GSuint		CharSet			/* 文字セット               */
)
{
	/* 文字フォントの属性を設定 */
	s_FontCode = FontCode;

	/* 文字フォントのポイント数を設定 */
	s_FontPoint = FontPoint;

	/* 文字セットのキャラクタセット */
	s_FontCharSet = CharSet;

	/* 文字フォント名の設定 */
	strcpy(s_FontName, pszFontName);
}

/*=============================================================================
*
* Purpose : テキスト描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawText
(
	const char*	pString,			/* 表示する文字列		*/
	...								/* オプションの引数		*/
)
{
	char		String[512];		/* 表示文字列バッファ	*/
	GLint		Viewport[4];
	va_list		ArgList;

	/* 可変長引数の使用開始 */
	va_start( ArgList, pString );

	/* 文字列のフォーマット変換を行う */
	vsprintf( String, pString, ArgList );

	/* 可変数引数の使用終了 */
	va_end( ArgList );

	/* 各種設定フラグの退避 */
	glPushAttrib( GL_ENABLE_BIT );

	/* ライティングを無効にする */
	glDisable( GL_LIGHTING );

	/* ｚバッファを無効にする */
	glDisable( GL_DEPTH_TEST );

	/* 面カリングを無効にする */
	glDisable( GL_CULL_FACE );

	/* 透視変換行列の退避 */
	glMatrixMode( GL_PROJECTION );
	glPushMatrix();

	/* ビューポートの取得 */
	glGetIntegerv( GL_VIEWPORT, Viewport );

	/* 透視変換行列の設定 */
	glLoadIdentity();
	gluOrtho2D( 0, Viewport[2], Viewport[3], 0 );

	/* モデルビュー変換行列の退避 */
	glMatrixMode( GL_MODELVIEW );
	glPushMatrix();

	/* 変換行列の初期化 */
	glLoadIdentity();

	/* テキストの位置を設定する */
	glRasterPos2f( s_TextPosition.x, s_TextPosition.y );

	/* テキストを描画する */
	gsTextDraw
	(
		s_FontCode,			/* フォントコード		*/
		s_FontPoint,		/* フォントのポイント数	*/
		s_FontName,			/* フォント名			*/
		s_FontCharSet,		/* フォントの文字セット */
		String				/* 文字列				*/
	);

	/* モデルビュー変換行列を復帰 */
	glPopMatrix();

	/* 透視変換行列を復帰 */
	glMatrixMode( GL_PROJECTION );
	glPopMatrix();

	/* モデルビュー変換行列に設定 */
	glMatrixMode( GL_MODELVIEW );

	/* 各種設定フラグの復帰 */
	glPopAttrib();
}

/*=============================================================================
*
* Purpose : スクリーン座標からレイを計算する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateRay
(
	GSint		ScreenX,				/* スクリーンｘ座標		*/
	GSint		ScreenY,				/* スクリーンｙ座標		*/
	GSfloat*	pRayPosX,				/*-> レイのｘ座標		*/
	GSfloat*	pRayPosY,				/*-> レイのｙ座標		*/
	GSfloat*	pRayPosZ,				/*-> レイのｙ座標		*/
	GSfloat*	pRayDirX,				/*-> レイのベクトル		*/
	GSfloat*	pRayDirY,				/*-> レイのベクトル		*/
	GSfloat*	pRayDirZ				/*-> レイのベクトル		*/
)
{
	GSvector3	Pos;
	GSvector3	Dir;
	GSvector2	Window;
	GSmatrix4	matProj;
	GSmatrix4	matView;
	GLint		Viewport[4];

	/* ビューポートの取得 */
	glGetIntegerv( GL_VIEWPORT, Viewport );

	/* 透視変換行列の取得 */
	glGetFloatv( GL_PROJECTION_MATRIX, (GLfloat*)&matProj );

	/* 視点変換行列の取得 */
	glGetFloatv( GL_MODELVIEW_MATRIX, (GLfloat*)&matView );

	/* スクリーン座標をウィンドウ座標に変換 */
	Window.x = (GSfloat)ScreenX;
	Window.y = Viewport[3] - (GSfloat)ScreenY;

	/* ビューポート変換の逆変換を行う */
	Pos.x = ( ( ( Window.x - Viewport[0] ) * 2.0f / Viewport[2] ) - 1.0f );
	Pos.y = ( ( ( Window.y - Viewport[1] ) * 2.0f / Viewport[3] ) - 1.0f );

	/* 透視変換の逆変換を行う */
	Pos.x /= matProj.m[0][0];
	Pos.y /= matProj.m[1][1];
	Pos.z = -1.0f;

	/* 視野変換行列の逆行列を求める */
	gsMatrix4InverseFast( &matView, &matView );

	/* 視野変換の逆変換を行う */
	gsVector3TransformNormal( &Dir, &Pos, &matView );

	/* レイの位置を設定 */
	*pRayPosX = matView.m[3][0];
	*pRayPosY = matView.m[3][1];
	*pRayPosZ = matView.m[3][2];

	/* レイの方向を正規化する */
	gsVector3Normalize( &Dir, &Dir );

	/* レイの方向を設定する */
	*pRayDirX = Dir.x;
	*pRayDirY = Dir.y;
	*pRayDirZ = Dir.z;
}

/*=============================================================================
*
* Purpose : スクリーン座標を計算する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCalculateScreen
(
	GSvector2*			pScreen,		/*-> スクリーン座標		*/
	const GSvector3*	pWorld			/* ワールド座標			*/
)
{
	GSmatrix4	matViewProjScreen;
	GSmatrix4	matProj;
	GSmatrix4	matView;
	GSmatrix4   matScreen;
	GLint		Viewport[4];
	GSvector3   result;

	/* ビューポートの取得 */
	glGetIntegerv(GL_VIEWPORT, Viewport);
	/* スクリーン座標変換行列を作成 */
	gsMatrix4Screen(&matScreen, Viewport[2], Viewport[3]);
	/* 透視変換行列の取得 */
	glGetFloatv(GL_PROJECTION_MATRIX, (GLfloat*)&matProj);
	/* 視点変換行列の取得 */
	glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat*)&matView);
	/* 座標変換を行う */
	gsMatrix4Multiply(&matViewProjScreen, &matView, &matProj);
	gsMatrix4Multiply(&matViewProjScreen, &matViewProjScreen, &matScreen);
	gsVector3TransformCoord(&result, pWorld, &matViewProjScreen);
	pScreen->x = result.x;
	pScreen->y = result.y;
}

/*=============================================================================
*
* Purpose : 現在のビューポートのアスペクト比を取得する．
*
* Return  : なし．
*
*============================================================================*/
extern GSfloat
gsGetVeiwportAspect
(
	void
)
{
	GLint	Viewport[4];
	/* ビューポートの取得 */
	glGetIntegerv(GL_VIEWPORT, Viewport);
	/* ビューポートのアスペクト比を求める */
	return (GSfloat)Viewport[2] / (GSfloat)Viewport[3];
}

/*=============================================================================
*
* Purpose : 現在の近クリップ面と遠クリップ面の位置を取得する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetClippingPlane
(
	GSfloat*	pNear,		/*-> 近クリップ面の位置 */
	GSfloat*	pFar		/*-> 遠クリップ面の位置 */
)
{
	GSmatrix4	ProjectionMatrix;

	/* 現在の透視変換行列を取得 */
	glGetFloatv(GL_PROJECTION_MATRIX, (GLfloat*)&ProjectionMatrix);
	/* 近クリップ面と遠クリップ面を取得 */
	gsMatrix4GetPerspectiveParams(
		&ProjectionMatrix, NULL, NULL, pNear, pFar);
}

/*=============================================================================
*
* Purpose : Zバッファパラメータを取得する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetZbufferParamsEx
(
	GSvector4*	pParams,		/*-> Zバッファパラメータ */
	GSfloat     Near,			/* 近クリップ面の位置 */
	GSfloat     Far				/* 遠クリップ面の位置 */
)
{
	pParams->x = 1.0f - (Far / Near);
	pParams->y = (Far / Near);
	pParams->z = pParams->x / Far;
	pParams->w = pParams->y / Far;
}

/*=============================================================================
*
* Purpose : Zバッファパラメータを取得する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetZbufferParams
(
	GSvector4* pParams			/*-> Zバッファパラメータ */
)
{
	GSfloat     Near, Far;
	/* 近クリップ面と遠クリップ面を取得 */
	gsGetClippingPlane(&Near, &Far);
	/* Zバッファパラメータを取得 */
	gsGetZbufferParamsEx(pParams, Near, Far);
}

/*=============================================================================
*
* Purpose : スクリーンパラメータを取得する．(x:幅 y:高さ z:1.0/幅 w:1.0/高さ)
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetScreenParams
(
	GSvector4* pParams			/*-> スクリーンパラメータ */
)
{
	// ビューポートの取得
	int viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	// スクリーンパラメータの作成
	pParams->x = (float)viewport[2];
	pParams->y = (float)viewport[3];
	pParams->z = 1.0f / pParams->x;
	pParams->w = 1.0f / pParams->y;
}

/*=============================================================================
*
* Purpose : メッシュデータの取得．
*
* Return  : メッシュデータのポインタを返す．
*
*============================================================================*/
extern GSmesh*
gsGetMesh
(
	GSuint			MeshID				/* メッシュＩＤ				*/
)
{
	return	s_pMeshs[ MeshID ];
}

/*=============================================================================
*
* Purpose : スケルトンデータの取得．
*
* Return  : スケルトンデータのポインタを返す．
*
*============================================================================*/
extern GSskeleton*
gsGetSkeleton
(
	GSuint			SkeletonID			/* スケルトンＩＤ			*/
)
{
	return	s_pSkeletons[ SkeletonID ];
}

/*=============================================================================
*
* Purpose : アニメショーンデータの取得．
*
* Return  : アニメーションデータのポインタを返す．
*
*============================================================================*/
extern GSanimation*
gsGetAnimation
(
	GSuint			AnimationID			/* アニメーションＩＤ		*/
)
{
	return	s_pAnimations[ AnimationID ];
}

/*=============================================================================
*
* Purpose : オクツリーデータの取得．
*
* Return  : オクツリーデータのポインタを返す．
*
*============================================================================*/
extern GSoctree*
gsGetOctree
(
	GSuint			OctreeID			/* オクツリーＩＤ		*/
)
{
	return	s_pOctrees[ OctreeID ];
}

/*=============================================================================
*
* Purpose : テクスチャデータの取得．
*
* Return  : テクスチャデータのポインタを返す．
*
*============================================================================*/
extern GStexture*
gsGetTexture
(
	GSuint			TextureID			/* テクスチャＩＤ		*/
)
{
	return	s_pTextures[ TextureID ];
}

/*=============================================================================
*
* Purpose : インダイレクトメッシュデータの取得．
*
* Return  : インダイレクトメッシュデータのポインタを返す．
*
*============================================================================*/
extern GSindirectMesh*
gsGetIndirectMesh
(
	GSuint			IndirectMeshID		/* インダイレクトメッシュID		*/
)
{
	return	s_pIndirectMeshs[IndirectMeshID];
}

/*=============================================================================
*
* Purpose : 特定機能の有効化．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsEnable
(
	GSenum		Cap					/* 特定機能を示すシンボル定数 */
)
{
	switch( Cap )
	{
	case GS_SKIN_MESH:
		s_bSkinMesh = GS_TRUE;
		break;

	case GS_CALC_SKELETON:
		s_bCalculateSkeleton = GS_TRUE;
		break;

	case GS_CEL_SHADE:
		s_bCelShade = GS_TRUE;
		break;

    case GS_DEFAULT_MESH_SHADER:
        s_bDefaultMeshShader = GS_TRUE;
        break;
   
    case GS_DEFAULT_SKIN_MESH_SHADER:
        s_bDefaultSkinMeshShader = GS_TRUE;
        break;

	case GS_DEFAULT_OCTREE_SHADER:
		s_bDefaultOctreeShader = GS_TRUE;
		break;

	case GS_DEFAULT_INDIRECT_MESH_SHADER:
		s_bDefaultIndirectMeshShader = GS_TRUE;
		break;

	case GS_DEFAULT_SHADER_MODE:
		s_bDefaultShaderMode = GS_TRUE;
		s_bDefaultMeshShader = GS_TRUE;
		s_bDefaultSkinMeshShader = GS_TRUE;
		s_bDefaultOctreeShader = GS_TRUE;
		s_bDefaultIndirectMeshShader = GS_TRUE;
		break;

	case GS_FRUSTUM_CULLING:
		s_bFrustumCulling = GS_TRUE;
		break;

	case GS_REFLECTION_PROBE:
		s_bReflectionProbe = GS_TRUE;
		break;

	case GS_INDIRECT_MESH_REFLECTION_PROBE_VIEW_POSITION:
		s_bIndirectMeshReflectionProbeViewPosition = GS_TRUE;
		break;
	}
}

/*=============================================================================
*
* Purpose : 特定機能の無効化．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDisable
(
	GSenum		Cap					/* 特定機能を示すシンボル定数 */
)
{
	switch( Cap )
	{
	case GS_SKIN_MESH:
		s_bSkinMesh = GS_FALSE;
		break;

	case GS_CALC_SKELETON:
		s_bCalculateSkeleton = GS_FALSE;
		break;

	case GS_CEL_SHADE:
		s_bCelShade = GS_FALSE;
		break;

    case GS_DEFAULT_MESH_SHADER:
		s_bDefaultMeshShader = GS_FALSE;
		break;

    case GS_DEFAULT_SKIN_MESH_SHADER:
        s_bDefaultSkinMeshShader = GS_FALSE;
        break;

	case GS_DEFAULT_OCTREE_SHADER:
		s_bDefaultOctreeShader = GS_FALSE;
		break;

	case GS_DEFAULT_INDIRECT_MESH_SHADER:
		s_bDefaultIndirectMeshShader = GS_FALSE;
		break;

	case GS_DEFAULT_SHADER_MODE:
		s_bDefaultShaderMode = GS_FALSE;
		s_bDefaultSkinMeshShader = GS_FALSE;
		s_bDefaultMeshShader = GS_FALSE;
		s_bDefaultOctreeShader = GS_FALSE;
		s_bDefaultIndirectMeshShader = GS_FALSE;
		break;

	case GS_FRUSTUM_CULLING:
		s_bFrustumCulling = GS_FALSE;
		break;

	case GS_REFLECTION_PROBE:
		s_bReflectionProbe = GS_FALSE;
		break;

	case GS_INDIRECT_MESH_REFLECTION_PROBE_VIEW_POSITION:
		s_bIndirectMeshReflectionProbeViewPosition = GS_FALSE;
		break;
	}
}

/*=============================================================================
*
* Purpose : シェーダーファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadShader
(
	GSuint			ShaderID,				/* シェーダーＩＤ		*/
	const char*		pszVertexShaderName,	/* 頂点シェーダー名		*/
	const char*		pszFragmentShaderName	/* ピクセルシェーダー名	*/
)
{
	return gsLoadShaderEx(ShaderID, pszVertexShaderName, pszFragmentShaderName, NULL, NULL, NULL);
}

/*=============================================================================
*
* Purpose : シェーダーファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadShaderEx
(
	GSuint			ShaderID,					/* シェーダーＩＤ			*/
	const char*		pszVertexShaderName,		/* 頂点シェーダー名			*/
	const char*		pszFragmentShaderName,		/* ピクセルシェーダー名		*/
	const char*		pszGeometryShaderName,		/* ジオメトリシェーダー名	*/
	const char*		pszTessControlShaderName,	/* ハルシェーダー名			*/
	const char*		pszTessEvaluationShaderName	/* ドメインシェーダー名		*/
)
{
	GSshaderProgram*	pShader;
	GSboolean			compled;
	GSboolean			linked;

	/* シェーダーの作成 */
	pShader = gsShaderProgramNew();
	if (pShader == NULL) {
		return GS_FALSE;
	}
	/* 頂点シェーダーのコンパイル */
	if (pszVertexShaderName != NULL) {
		compled = gsShaderProgramCompleShader(pShader, GL_VERTEX_SHADER, pszVertexShaderName);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* フラグメントシェーダーのコンパイル */
	if (pszFragmentShaderName != NULL) {
		compled = gsShaderProgramCompleShader(pShader, GL_FRAGMENT_SHADER, pszFragmentShaderName);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* ジオメトリシェーダーのコンパイル */
	if (pszGeometryShaderName != NULL) {
		compled = gsShaderProgramCompleShader(pShader, GL_GEOMETRY_SHADER, pszGeometryShaderName);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* ハルシェーダーのコンパイル */
	if (pszTessControlShaderName != NULL) {
		compled = gsShaderProgramCompleShader(pShader, GL_TESS_CONTROL_SHADER, pszTessControlShaderName);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* ドメインシェーダーのコンパイル */
	if (pszTessEvaluationShaderName != NULL) {
		compled = gsShaderProgramCompleShader(pShader, GL_TESS_EVALUATION_SHADER, pszTessEvaluationShaderName);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* シェーダーのリンク */
	linked = gsShaderProgramLinkShader(pShader);
	if (linked == GS_FALSE) {
		gsShaderProgramDelete(pShader);
		return GL_FALSE;
	}
	/* 古いシェーダーを削除 */
	gsDeleteShader(ShaderID);
	/* テクスチャデータの更新 */
	s_pShaders[ShaderID] = pShader;

	return GS_TRUE;
}

/*=============================================================================
*
* Purpose : シェーダーファイルの読み込み．(ソースコードを直接指定）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadShaderFromString
(
	GSuint			ShaderID,						/* シェーダーＩＤ		*/
	const char*		pszVertexShaderSource,			/* 頂点シェーダー		*/
	const char*		pszFragmentShaderSource			/* ピクセルシェーダー	*/
)
{
	return gsLoadShaderFromStringEx(ShaderID, pszVertexShaderSource, pszFragmentShaderSource, NULL, NULL, NULL);
}

/*=============================================================================
*
* Purpose : シェーダーファイルの読み込み．(ソースコードを直接指定）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadShaderFromStringEx
(
	GSuint			ShaderID,						/* シェーダーＩＤ			*/
	const char*		pszVertexShaderSource,			/* 頂点シェーダー			*/
	const char*		pszFragmentShaderSource,		/* ピクセルシェーダー		*/
	const char*		pszGeometryShaderSource,		/* ジオメトリシェーダー		*/
	const char*		pszTessControlShaderSource,		/* ハルシェーダー			*/
	const char*		pszTessEvaluationShaderSource	/* ドメインシェーダー		*/
)
{
	GSshaderProgram* pShader;
	GSboolean			compled;
	GSboolean			linked;

	/* シェーダーの作成 */
	pShader = gsShaderProgramNew();
	if (pShader == NULL) {
		return GS_FALSE;
	}
	/* 頂点シェーダーのコンパイル */
	if (pszVertexShaderSource != NULL) {
		compled = gsShaderProgramCompleShaderFromString(pShader, GL_VERTEX_SHADER, pszVertexShaderSource);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* フラグメントシェーダーのコンパイル */
	if (pszFragmentShaderSource != NULL) {
		compled = gsShaderProgramCompleShaderFromString(pShader, GL_FRAGMENT_SHADER, pszFragmentShaderSource);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* ジオメトリシェーダーのコンパイル */
	if (pszGeometryShaderSource != NULL) {
		compled = gsShaderProgramCompleShaderFromString(pShader, GL_GEOMETRY_SHADER, pszGeometryShaderSource);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* ハルシェーダーのコンパイル */
	if (pszTessControlShaderSource != NULL) {
		compled = gsShaderProgramCompleShaderFromString(pShader, GL_TESS_CONTROL_SHADER, pszTessControlShaderSource);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* ドメインシェーダーのコンパイル */
	if (pszTessEvaluationShaderSource != NULL) {
		compled = gsShaderProgramCompleShaderFromString(pShader, GL_TESS_EVALUATION_SHADER, pszTessEvaluationShaderSource);
		if (compled == GS_FALSE) {
			gsShaderProgramDelete(pShader);
			return GL_FALSE;
		}
	}
	/* シェーダーのリンク */
	linked = gsShaderProgramLinkShader(pShader);
	if (linked == GS_FALSE) {
		gsShaderProgramDelete(pShader);
		return GL_FALSE;
	}
	/* 古いシェーダーを削除 */
	gsDeleteShader(ShaderID);
	/* シェーダーの更新 */
	s_pShaders[ShaderID] = pShader;

	return GS_TRUE;
}

/*=============================================================================
*
* Purpose : コンピュートシェーダーファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadComputeShader
(
	GSuint			ShaderID,				/* シェーダーＩＤ				*/
	const char*		pszComputeShaderName	/* コンピュートシェーダー名		*/
)
{
	GSshaderProgram*	pShader;
	GSboolean			compled;
	GSboolean			linked;

	/* シェーダーの作成 */
	pShader = gsShaderProgramNew();
	if (pShader == NULL) {
		return GS_FALSE;
	}
	/* コンピュートシェーダーのコンパイル */
	compled = gsShaderProgramCompleShader(pShader, GL_COMPUTE_SHADER, pszComputeShaderName);
	if (compled == GS_FALSE) {
		gsShaderProgramDelete(pShader);
		return GL_FALSE;
	}
	/* シェーダーのリンク */
	linked = gsShaderProgramLinkShader(pShader);
	if (linked == GS_FALSE) {
		gsShaderProgramDelete(pShader);
		return GL_FALSE;
	}
	/* 古いシェーダーを削除 */
	gsDeleteShader(ShaderID);
	/* シェーダーの更新 */
	s_pShaders[ShaderID] = pShader;

	return GS_TRUE;
}

/*=============================================================================
*
* Purpose : コンピュートシェーダーファイルの読み込み．(ソースコードを直接指定）
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadComputeShaderFromString
(
	GSuint		ShaderID,				/* シェーダーＩＤ				*/
	const char* pszComputeShaderSource	/* コンピュートシェーダー名		*/
)
{
	GSshaderProgram*	pShader;
	GSboolean			compled;
	GSboolean			linked;

	/* シェーダーの作成 */
	pShader = gsShaderProgramNew();
	if (pShader == NULL) {
		return GS_FALSE;
	}
	/* コンピュートシェーダーのコンパイル */
	compled = gsShaderProgramCompleShaderFromString(pShader, GL_COMPUTE_SHADER, pszComputeShaderSource);

	if (compled == GS_FALSE) {
		gsShaderProgramDelete(pShader);
		return GL_FALSE;
	}
	/* シェーダーのリンク */
	linked = gsShaderProgramLinkShader(pShader);
	if (linked == GS_FALSE) {
		gsShaderProgramDelete(pShader);
		return GL_FALSE;
	}
	/* 古いシェーダーを削除 */
	gsDeleteShader(ShaderID);
	/* シェーダーの更新 */
	s_pShaders[ShaderID] = pShader;

	return GS_TRUE;
}

/*=============================================================================
*
* Purpose : シェーダーの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteShader
(
	GSuint			ShaderID				/* シェーダーＩＤ			*/
)
{
	if (s_pShaders[ShaderID] != NULL)
	{
		glUseProgram(0);
		gsShaderProgramDelete(s_pShaders[ShaderID]);
		s_pShaders[ShaderID] = NULL;
	}
}

/*=============================================================================
*
* Purpose : シェーダーの開始．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBeginShader
(
	GSuint			ShaderID				/* シェーダーＩＤ			*/
)
{
	s_ExecuteShader = ShaderID;
	if (s_pShaders[s_ExecuteShader] == NULL) {
		glUseProgram(0);
		return;
	}
	gsShaderProgramBegin(s_pShaders[s_ExecuteShader]);
}

/*=============================================================================
*
* Purpose : シェーダーの終了．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsEndShader
(
	void
)
{
	if (s_pShaders[s_ExecuteShader] != NULL)
	{
		gsShaderProgramEnd(s_pShaders[s_ExecuteShader]);
	}
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParam1i
(
	const char* name,				/* パラメータ名		*/
	GSint		param				/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform1i(location, param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParam1ui
(
	const char* name,				/* パラメータ名		*/
	GSuint		param				/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform1ui(location, param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParam1f
(
	const char*			name,			/* パラメータ名		*/
	GSfloat				param			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform1f(location, param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamArray1f
(
	const char*			name,			/* パラメータ名		*/
	GSuint				size,			/* 配列のサイズ		*/
	const GSfloat		param[]			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform1fv(location, size, param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParam2f
(
	const char*			name,			/* パラメータ名		*/
	const GSvector2*	param			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform2f(location, param->x, param->y);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamArray2f
(
	const char*			name,			/* パラメータ名		*/
	GSuint				size,			/* 配列のサイズ		*/
	const GSvector2		param[]			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform2fv(location, size, (GLfloat*)param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParam3f
(
	const char*			name,			/* パラメータ名		*/
	const GSvector3*	param			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform3f(location, param->x, param->y, param->z);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamArray3f
(
	const char*			name,			/* パラメータ名		*/
	GSuint				size,			/* 配列のサイズ		*/
	const GSvector3		param[]			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform3fv(location, size, (GLfloat*)param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParam4f
(
	const char*			name,			/* パラメータ名		*/
	const GSvector4*	param			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform4f(location, param->x, param->y, param->z, param->w);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamArray4f
(
	const char*			name,			/* パラメータ名		*/
	GSuint				size,			/* 配列のサイズ		*/
	const GSvector4		param[]			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform4fv(location, size, (GLfloat*)param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamMatrix4
(
	const char*			name,			/* パラメータ名		*/
	const GSmatrix4*	param			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniformMatrix4fv(location, 1, GL_FALSE, (GLfloat*)param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamArrayMatrix4
(
	const char*			name,			/* パラメータ名		*/
	GSuint				size,			/* 配列のサイズ		*/
	const GSmatrix4		param[]			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniformMatrix4fv(location, size, GL_FALSE, (GLfloat*)param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamTexture
(
	const char*			name,			/* パラメータ名		*/
	const GSint			param			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniform1i(location, param);
}

/*=============================================================================
*
* Purpose : シェーダーにパラメータを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamTextureHandle
(
	const char*			name,			/* パラメータ名		*/
	const GSuint64		param			/* パラメータ		*/
)
{
	GLint location = gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
	glUniformHandleui64ARB(location, param);
}

/*=============================================================================
*
* Purpose : シェーダーにUniform Blackのインデックスを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetShaderParamUniformBlock
(
	const char*			name,			/* パラメータ名		*/
	const GSuint		binding			/* インデックス		*/
)
{
	gsShaderProgramUniformBlockBainding(s_pShaders[s_ExecuteShader], name, binding);
}

/*=============================================================================
*
* Purpose : シェーダーのUniromの位置を取得．
*
* Return  : なし．
*
*============================================================================*/
extern GLuint
gsGetShaderUnirom
(
	const char*			name			/* Unirom名			*/
)
{
	return gsShaderProgramUniform(s_pShaders[s_ExecuteShader], name);
}

/*=============================================================================
*
* Purpose : シェーダーのAttributeの位置を取得．
*
* Return  : なし．
*
*============================================================================*/
extern GLuint
gsGetShaderAttribute
(
	const char*			name			/* Attribute名		*/
)
{
	return gsShaderProgramAttribute(s_pShaders[s_ExecuteShader], name);
}

/*=============================================================================
*
* Purpose : レンダーターゲットの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateRenderTarget
(
	GSuint			RenderTargetID,			/* レンダーターゲットＩＤ		*/
	GSuint			width,					/* 幅							*/
	GSuint			height,					/* 高さ							*/
	GSboolean		colorBuffer,			/* カラーバッファを作成			*/
	GSboolean		depthBuffer,			/* デプスバッファを作成			*/
	GSboolean		formatFloat				/* 浮動小数点フォーマット		*/
)
{
	const GSpixelFormat* colorBufferrFormat;
	const GSpixelFormat* depthBufferrFormat;
	int numColorBuffer = (colorBuffer) ? 1 : 0;
	colorBufferrFormat = (formatFloat) ? &GS_PIXEL_FORMAT_R16G16B16A16_FLOAT: &GS_PIXEL_FORMAT_R8G8B8A8_UNORM;
	depthBufferrFormat = (formatFloat) ? &GS_PIXEL_FORMAT_D32_FLOAT_S8X24_UINT: &GS_PIXEL_FORMAT_D24_UNORM_S8_UINT;
	colorBufferrFormat = (colorBuffer) ? colorBufferrFormat : NULL;
	depthBufferrFormat = (depthBuffer) ? depthBufferrFormat : NULL;
	gsCreateRenderTargetEx(
		RenderTargetID,
		width, height,
		numColorBuffer,
		colorBufferrFormat,
		depthBufferrFormat,
		GS_TEX_LINEAR
	);
}

/*=============================================================================
*
* Purpose : レンダーターゲットの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateRenderTargetEx
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ		*/
	GSuint					width,			/* 幅							*/
	GSuint					height,			/* 高さ							*/
	GSuint					numColorBuffer,	/* カラーバッファ数				*/
	const GSpixelFormat		colorBuffer[],	/* カラーバッファフォーマット	*/
	const GSpixelFormat*	depthBuffer,	/* デプスバッファフォーマット	*/
	GSenum					filter			/* テクスチャフィルタ			*/
)
{
	GSrendertarget* pRenderTagrget;

	/* テクスチャフィルタの変換 */
	if (filter == GS_TEX_LINEAR)
	{
		filter = GL_LINEAR;
	}
	else if (filter == GS_TEX_NEAREST)
	{
		filter = GL_NEAREST;
	}
	/* レンダーターゲットの作成 */
	pRenderTagrget = gsRenderTargetNew(width, height, numColorBuffer, colorBuffer, depthBuffer, filter);

	/* レンダーターゲットのテクスチャのハンドルを作成・常駐せさる */
	// Intel GPUでは未対応なので廃止
	// gsRenderTargetTextureMakeHandleResident(pRenderTagrget);

	/* 既にレンダーターゲットがあった場合は削除  */
	gsDeleteRenderTarget(RenderTargetID);

	/* レンダーターゲットの更新 */
	s_pRenderTargets[RenderTargetID] = pRenderTagrget;
}

/*=============================================================================
*
* Purpose : シャドウマップ用レンダーターゲットの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateRenderTargetShadowMap
(
	GSuint			RenderTargetID,			/* レンダーターゲットＩＤ		*/
	GSuint			width,					/* 幅							*/
	GSuint			height,					/* 高さ							*/
	GSboolean		PCFshadow				/* PCFShadowを使うか？          */
)
{
	GSrendertarget* pRenderTagrget;

	/* レンダーターゲットの作成 */
	pRenderTagrget = gsRenderTargetNew(width, height, 0, NULL, &GS_PIXEL_FORMAT_D32_FLOAT_S8X24_UINT, GS_TEX_LINEAR);
	/* PCFShadowを使うか？ */
	if (PCFshadow == GS_TRUE)
	{
		gsBindRenderTargetDepthEx(RenderTargetID, 0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		gsUnbindRenderTargetDepth(RenderTargetID);
	}
	/* レンダーターゲットのテクスチャのハンドルを作成・常駐せさる */
	// Intel GPUでは未対応なので廃止
	// gsRenderTargetTextureMakeHandleResident(pRenderTagrget);

	/* 既にレンダーターゲットがあった場合は削除  */
	gsDeleteRenderTarget(RenderTargetID);

	/* レンダーターゲットの更新 */
	s_pRenderTargets[RenderTargetID] = pRenderTagrget;
}

/*=============================================================================
*
* Purpose : キューブマップレンダーターゲットの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateRenderTargetCube
(
	GSuint			RenderTargetID,			/* レンダーターゲットＩＤ		*/
	GSuint			width,					/* 幅							*/
	GSuint			height,					/* 高さ							*/
	GSboolean		formatFloat				/* 浮動小数点フォーマット		*/
)
{
	const GSpixelFormat* colorBufferrFormat;
	const GSpixelFormat* depthBufferrFormat;
	colorBufferrFormat = (formatFloat) ? &GS_PIXEL_FORMAT_R16G16B16A16_FLOAT   : &GS_PIXEL_FORMAT_R8G8B8A8_UNORM;
	depthBufferrFormat = (formatFloat) ? &GS_PIXEL_FORMAT_D32_FLOAT_S8X24_UINT : &GS_PIXEL_FORMAT_D24_UNORM_S8_UINT;
	gsCreateRenderTargetCubeEx(
		RenderTargetID,
		width, height,
		colorBufferrFormat,
		depthBufferrFormat,
		GS_TEX_LINEAR
	);
}

/*=============================================================================
*
* Purpose : キューブマップレンダーターゲットの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateRenderTargetCubeEx
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ		*/
	GSuint					width,			/* 幅							*/
	GSuint					height,			/* 高さ							*/
	const GSpixelFormat*	colorBuffer,	/* カラーバッファフォーマット	*/
	const GSpixelFormat*	depthBuffer,	/* デプスバッファフォーマット	*/
	GSenum					filter			/* テクスチャフィルタ			*/
)
{
	GSrendertarget* pRenderTagrget;
	/* テクスチャファイルの変換 */
	if (filter == GS_TEX_LINEAR)
	{
		filter = GL_LINEAR;
	}
	else if (filter == GS_TEX_NEAREST)
	{
		filter = GL_NEAREST;
	}
	/* レンダーターゲットの作成 */
	pRenderTagrget = gsRenderTargetCubeNew(width, height, colorBuffer, depthBuffer, filter);

	/* レンダーターゲットのテクスチャのハンドルを作成・常駐せさる */
	// Intel GPUでは未対応なので廃止
	// gsRenderTargetTextureMakeHandleResident(pRenderTagrget);

	/* 既にレンダーターゲットがあった場合は削除  */
	gsDeleteRenderTarget(RenderTargetID);

	/* テクスチャデータの更新 */
	s_pRenderTargets[RenderTargetID] = pRenderTagrget;
}

/*=============================================================================
*
* Purpose : レンダーターゲットの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteRenderTarget
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ		*/
)
{
	if (s_pRenderTargets[RenderTargetID] != NULL)
	{
		gsRenderTargetDelete(s_pRenderTargets[RenderTargetID]);
		s_pRenderTargets[RenderTargetID] = NULL;
	}
}

/*=============================================================================
*
* Purpose : レンダーターゲットの使用開始．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBeginRenderTarget
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ		*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	/* 現在使用中のレンダーターゲットID */
	s_RenderTargetID = RenderTargetID;
	/* ビューポートの退避 */
	glGetIntegerv(GL_VIEWPORT, &s_Viewport[s_NumRenderTargetStack][0]);
	/* バインド中のフレームバッファオブジェクトを退避 */
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, (GLint*)&s_FrameBufferBinding[s_NumRenderTargetStack]);
	/* レンダーターゲットスタックの更新 */
	++s_NumRenderTargetStack;
	/* レンダーターゲットのサイズにビューポートを設定 */
	glViewport(0, 0, s_pRenderTargets[s_RenderTargetID]->Width, s_pRenderTargets[s_RenderTargetID]->Height);
	/* レンダーターゲットを有効にする */
	gsRenderTargetBegin(s_pRenderTargets[s_RenderTargetID]);
}

/*=============================================================================
*
* Purpose : レンダーターゲットの使用終了．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsEndRenderTarget
(
	void
)
{
	/* レンダーターゲットの終了処理 */
	gsRenderTargetEnd(s_pRenderTargets[s_RenderTargetID]);
	/* レンダーターゲットスタックの更新 */
	--s_NumRenderTargetStack;
	/* フレームバッファオブジェクトを元に戻す */
	glBindFramebuffer(GL_FRAMEBUFFER, s_FrameBufferBinding[s_NumRenderTargetStack]);
	/* ビューポートを元に戻す */
	glViewport(s_Viewport[s_NumRenderTargetStack][0],
		       s_Viewport[s_NumRenderTargetStack][1], 
		       s_Viewport[s_NumRenderTargetStack][2],
		       s_Viewport[s_NumRenderTargetStack][3]);
}

/*=============================================================================
*
* Purpose : キューブレンダーターゲットの使用開始．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBeginRenderTargetCube
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ		*/
	GSenum					faceNo			/* キューブマップの面番号		*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	/* 現在使用中のレンダーターゲットID */
	s_RenderTargetID = RenderTargetID;
	/* ビューポートの退避 */
	glGetIntegerv(GL_VIEWPORT, &s_Viewport[s_NumRenderTargetStack][0]);
	/* バインド中のフレームバッファオブジェクトを退避 */
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, (GLint*)&s_FrameBufferBinding[s_NumRenderTargetStack]);
	/* レンダーターゲットスタックの更新 */
	++s_NumRenderTargetStack;
	/* レンダーターゲットのサイズにビューポートを設定 */
	glViewport(0, 0, s_pRenderTargets[s_RenderTargetID]->Width, s_pRenderTargets[s_RenderTargetID]->Height);
	/* レンダーターゲットを有効にする */
	gsRenderTargetCubeBegin(s_pRenderTargets[RenderTargetID], faceNo);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のカラーバッファテクスチャをバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindRenderTargetTexture
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ	*/
	GSuint					colorBuffer		/* カラーバッファの番号		*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	gsRenderTargetBindColorBufferTexture(s_pRenderTargets[RenderTargetID], colorBuffer);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のデプスバッファテクスチャをバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindRenderTargetDepth
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ	*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	gsRenderTargetBindDepthBufferTexture(s_pRenderTargets[RenderTargetID]);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のカラーバッファテクスチャをバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindRenderTargetTextureEx
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ	*/
	GSuint					ColorBuffer,	/* カラーバッファの番号		*/
	GSuint					UnitNo			/* テクスチャの番号			*/
)
{
	glActiveTexture(GL_TEXTURE0 + UnitNo);
	gsRenderTargetBindColorBufferTexture(s_pRenderTargets[RenderTargetID], ColorBuffer);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のデプスバッファテクスチャをバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindRenderTargetDepthEx
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ	*/
	GSuint					UnitNo			/* テクスチャの番号			*/
)
{
	glActiveTexture(GL_TEXTURE0 + UnitNo);
	gsRenderTargetBindDepthBufferTexture(s_pRenderTargets[RenderTargetID]);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のカラーバッファテクスチャをアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindRenderTargetTexture
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ	*/
	GSuint					colorBuffer		/* カラーバッファの番号		*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	gsRenderTargetUnbindColorBufferTexture(s_pRenderTargets[RenderTargetID], colorBuffer);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のデプスバッファテクスチャをアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindRenderTargetDepth
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ	*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	gsRenderTargetUnbindDepthBufferTexture(s_pRenderTargets[RenderTargetID]);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のカラーバッファテクスチャをアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindRenderTargetTextureEx
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ	*/
	GSuint					ColorBuffer,	/* カラーバッファの番号		*/
	GSuint					UnitNo			/* テクスチャの番号			*/
)
{
	glActiveTexture(GL_TEXTURE0 + UnitNo);
	gsRenderTargetUnbindColorBufferTexture(s_pRenderTargets[RenderTargetID], ColorBuffer);
	glActiveTexture(GL_TEXTURE0);
}

/*=============================================================================
*
* Purpose : レンダーターゲット用のデプスバッファテクスチャをアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindRenderTargetDepthEx
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ	*/
	GSuint					UnitNo			/* テクスチャの番号			*/
)
{
	glActiveTexture(GL_TEXTURE0 + UnitNo);
	gsRenderTargetUnbindDepthBufferTexture(s_pRenderTargets[RenderTargetID]);
	glActiveTexture(GL_TEXTURE0);
}

/*=============================================================================
*
* Purpose : レンダーターゲットの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawRenderTarget
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ	*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	gsRenderTargetDraw(s_pRenderTargets[RenderTargetID]);
}

/*=============================================================================
*
* Purpose : レンダーターゲットの描画．（シェーダー対応）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawRenderTargetEx
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ	*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return;
	}
	gsRenderTargetDrawEx(s_pRenderTargets[RenderTargetID]);
}

/*=============================================================================
*
* Purpose : レンダーターゲットのテクスチャを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GStexture*
gsGetRenderTargetTexture
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ		*/
	GSuint					ColorBuffer		/* カラーバッファの番号			*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return NULL;
	}
	return gsRenderTargetGetColorBufferTexture(s_pRenderTargets[RenderTargetID], ColorBuffer);
}

/*=============================================================================
*
* Purpose : レンダーターゲットのデプステクスチャを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GStexture*
gsGetRenderTargetDepthTexture
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ		*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return NULL;
	}
	return gsRenderTargetGetDepthBufferTexture(s_pRenderTargets[RenderTargetID]);
}

/*=============================================================================
*
* Purpose : レンダーターゲットのテクスチャを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint64
gsGetRenderTargetTextureHandle
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ		*/
	GSuint					ColorBuffer		/* カラーバッファの番号			*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return 0;
	}
	return gsTextureGetHandle(gsGetRenderTargetTexture(RenderTargetID, ColorBuffer));
}

/*=============================================================================
*
* Purpose : レンダーターゲットのデプステクスチャを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint64
gsGetRenderTargetDepthTextureHandle
(
	GSuint					RenderTargetID	/* レンダーターゲットＩＤ		*/
)
{
	if (s_pRenderTargets[RenderTargetID] == NULL)
	{
		return 0;
	}
	return gsTextureGetHandle(gsGetRenderTargetDepthTexture(RenderTargetID));
}

/*=============================================================================
*
* Purpose : レンダーターゲットにデプスバッファをアタッチする．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsAttachDepthBufferToRenderTarget
(
	GSuint					RenderTargetID,	/* レンダーターゲットＩＤ		*/
	GSuint					DepthBufferID	/* デプスバッファＩＤ			*/
) 
{
	GSrendertarget* renderTarget;
	GSrendertarget* depthBufferrenderTarget;
    // デプスバッファをアタッチするレンダーターゲットを取得
	renderTarget = s_pRenderTargets[RenderTargetID];
	if (renderTarget == NULL) {
		return;
	}
    // アタッチするデプスバッファを取得
	depthBufferrenderTarget = s_pRenderTargets[DepthBufferID];
	if (depthBufferrenderTarget == NULL) {
		return;
	}
    // フレームバッファオブジェクトをバインド
	glBindFramebuffer(GL_FRAMEBUFFER, renderTarget->FrameBuffer);
    // デプスバッファ用のテクスチャをバインド
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthBufferrenderTarget->DepthBuffer->dwTexName, 0);
    // フレームバッファオブジェクトのバインド解除
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

/*=============================================================================
*
* Purpose : デプスバッファパラメータを計算する．
*
* Return  : デプスバッファパラメータを返す．
*
*============================================================================*/
extern void
gsCaluculateDepthBufferParams
(
	GSvector4*	pParam,			/*-> デプスバッファパラメータ */
	GSfloat		zNear,			/* 近クリップ面の位置		  */
	GSfloat		zFar			/* 遠クリップ面の位置		  */
)
{
	pParam->x = 1.0f - (zFar / zNear);
	pParam->y = (zFar / zNear);
	pParam->z = pParam->x / zFar;
	pParam->w = pParam->y / zFar;
}

/*=============================================================================
*
* Purpose : デプスバッファパラメータを取得する．
*
* Return  : デプスバッファパラメータを返す．
*
*============================================================================*/
extern void
gsGetDepthBufferParams
(
	GSvector4* pParam			/*-> デプスバッファパラメータ */
)
{
	GSfloat		zNear;
	GSfloat		zFar;
	gsGetClippingPlane(&zNear, &zFar);
	gsCaluculateDepthBufferParams(pParam, zNear, zFar);
}

/*=============================================================================
*
* Purpose : UniformBlockの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateUnifomBlock
(
	GSuint			UniformBlockID,			/* Uniform Block ＩＤ		    */
	GSuint			Size,					/* サイズ						*/
	const GSvoid*	pData					/* データ						*/
)
{
	GSunifomBlock* pUniformBlock;
	/* UniformBlockの作成 */
	pUniformBlock = gsUnifomBlockNew(Size, pData);

	/* UniformBlockがあった場合は削除  */
	gsDeleteUniformBlock(UniformBlockID);

	/* UniformBlockの更新 */
	s_pUniformBlocks[UniformBlockID] = pUniformBlock;
}

/*=============================================================================
*
* Purpose : Uniform Blockの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteUniformBlock
(
	GSuint				UniformBlockID		/* Uniform Block ＩＤ		*/
)
{
	if (s_pUniformBlocks[UniformBlockID] != NULL)
	{
		gsUniformBlockDelete(s_pUniformBlocks[UniformBlockID]);
		s_pUniformBlocks[UniformBlockID] = NULL;
	}
}

/*=============================================================================
*
* Purpose : Uniform Blockのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindUnifomBlock
(
	GSuint				UniformBlockID,		/* Uniform Block ＩＤ		*/
	GSuint               index				/* バッファインデックス     */
)
{
	if (s_pUniformBlocks[UniformBlockID] == NULL)
	{
		return;
	}
	gsUniformBlockBind(s_pUniformBlocks[UniformBlockID], index);
}

/*=============================================================================
*
* Purpose : Uniform Blockのアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindUnifomBlock
(
	GSuint				UniformBlockID,		/* Uniform Block ＩＤ		*/
	GSuint              index				/* バッファインデックス     */
)
{
	if (s_pUniformBlocks[UniformBlockID] == NULL)
	{
		return;
	}
	gsUniformBlockUnbind(s_pUniformBlocks[UniformBlockID], index);
}

/*=============================================================================
*
* Purpose : Uniform Blockの更新．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUpdateUnifomBlock
(
	GSuint				UniformBlockID,		/* Uniform Block ＩＤ				*/
	const GSvoid*		pData				/* 更新するバッファデータ           */
)
{
	if (s_pUniformBlocks[UniformBlockID] == NULL)
	{
		return;
	}
	gsUpdateUnifomBlockEx(
		UniformBlockID,
		gsUniformBlockGetSize(s_pUniformBlocks[UniformBlockID]),
		0,
		pData
	);
}

/*=============================================================================
*
* Purpose : Uniform Blockの更新．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUpdateUnifomBlockEx
(
	GSuint				UniformBlockID,		/* Uniform Block ＩＤ				*/
	GSuint				Size,				/* 更新するバッファデータのバイト数 */
	GSuint				Offset,				/* 更新する場所のオフセット         */
	const GSvoid*		pData				/* 更新するバッファデータ           */
)
{
	if (s_pUniformBlocks[UniformBlockID] == NULL)
	{
		return;
	}
	gsUniformBlockUpdate(s_pUniformBlocks[UniformBlockID], Size, Offset, pData);
}

/*=============================================================================
*
* Purpose : デフォルトのメッシュシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindDefaultMeshShader
(
    GSuint ShaderID                         /* シェーダーID */
)
{
    s_ExecuteDefaultMeshShader = ShaderID;
}

/*=============================================================================
*
* Purpose : デフォルトスキニングメッシュシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindDefaultSkinMeshShader
(
    GSuint ShaderID                         /* シェーダーID */
)
{
    s_ExecuteDefaultSkinMeshShader = ShaderID;
}

/*=============================================================================
*
* Purpose : デフォルトオクツリーシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindDefaultOctreeShader
(
	GSuint ShaderID                         /* シェーダーID */
)
{
	s_ExecuteDefaultOctreeShader = ShaderID;
}

/*=============================================================================
*
* Purpose : デフォルトインダイレクトメッシュシェーダーのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindDefaultIndirectMeshShader
(
	GSuint ShaderID                         /* シェーダーID */
)
{
	s_ExecuteDefaultIndirectMeshShader = ShaderID;
}

/*=============================================================================
*
* Purpose : バインド中のデフォルトメッシュシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindDefaultMeshShader
(
	void
)
{
	return s_ExecuteDefaultMeshShader;
}

/*=============================================================================
*
* Purpose : バインド中のデフォルトスキニングメッシュシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindDefaultSkinMeshShader
(
	void
)
{
	return s_ExecuteDefaultSkinMeshShader;
}

/*=============================================================================
*
* Purpose : バインド中のデフォルトオクツリーシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindDefaultOctreeShader
(
	void
)
{
	return s_ExecuteDefaultOctreeShader;
}

/*=============================================================================
*
* Purpose : バインド中のデフォルトインダイレクトメッシュシェーダーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsGetBindDefaultIndirectMeshShader
(
	void
)
{
	return s_ExecuteDefaultIndirectMeshShader;
}

/*=============================================================================
*
* Purpose :  デフォルトシェーダーの使用開始．
*
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBeginDefaultShader
(
    GSuint shaderID			/* シェーダーID */
)
{
	/* 座標変換行列 */
	GSmatrix4	ModelViewMatrix;
	GSmatrix4	ModelViewProjectionMatrix;
	GSmatrix4	InvModelViewMatrix;
	GSmatrix4	ProjectionMatrix;
	GSmatrix4	NormalMatrix;
	GSmatrix4	ViewMatrix;
	GSmatrix4	ModelMatrix;
	GSmatrix4	ModelNormalMatrix;
	GSmatrix4	InvViewMatrix;
	/* 視点の座標・ワールド座標　*/
	GSvector3	ViewPosition;
	GSvector3	WorldPosition;
	/* スクリーンパラメータ */
	GSvector4   ScreenParams;
	/* ライトのパラメータ */
    GSvector4	LightAmbient;
    GSvector4	LightDiffuse;
    GSvector4	LightSpecular;
    GSvector4	LightPosition;
    GSvector3	LightSpotDirection;
	GLfloat		LightSpotExponent;
	GLfloat		LightSpotCutoff;
	GLfloat		LightConstantAttenuation;
	GLfloat		LightLinearAttenuation;
	GLfloat		LightQuadraticAttenuation;
    GSvector4	LightModelAmbient;
	/* リムライトカラー */
	GSvector4   RimLightColor;
	/* フォグパラメータ */
	GLint		FogMode;
	GLfloat		FogDensity;
	GLfloat		FogStart;
	GLfloat		FogEnd;
	GScolor		FogColor;

	/* 描画前のテクスチャの情報を退避 */
	glPushAttrib(GL_TEXTURE_BIT);

	/* シェーダーの使用開始 */
	gsBeginShader(shaderID);

	/* モデリング・ビュー・プロジェクション変換行列を取得 */
	gsMatrix4GetModelViewProjectionFromOpenGL(&ModelMatrix, &ViewMatrix, &ProjectionMatrix, &ModelViewMatrix);
	/* モデル・ビュー・プロジェクション変換行列の作成 */
    gsMatrix4Multiply(&ModelViewProjectionMatrix, &ModelViewMatrix, &ProjectionMatrix);
	/* モデルビュー変換行列の逆行列 */
	gsMatrix4Inverse(&InvModelViewMatrix, &ModelViewMatrix);
	/* 法線ベクトル用の変換行列の作成 */
    NormalMatrix = InvModelViewMatrix;
	// 回転部分だけを残す
    NormalMatrix._41 = 0.0f; NormalMatrix._42 = 0.0f; NormalMatrix._43 = 0.0f;
    gsMatrix4Transpose(&NormalMatrix, &NormalMatrix);
	/* 視野変換行列の逆行列を作成 */
	gsMatrix4InverseFast(&InvViewMatrix, &ViewMatrix);
	/* モデリング変換行列を作成 */
	gsMatrix4Multiply(&ModelMatrix, &ModelViewMatrix, &InvViewMatrix);
	/* 法線ベクトル用の変換行列の作成 */
	ModelNormalMatrix = ModelMatrix;
	ModelNormalMatrix._41 = 0.0f; ModelNormalMatrix._42 = 0.0f; ModelNormalMatrix._43 = 0.0f;
	gsMatrix4Inverse(&ModelNormalMatrix, &ModelNormalMatrix);
	gsMatrix4Transpose(&ModelNormalMatrix, &ModelNormalMatrix);
	/* 視点の座標を取得*/
	gsMatrix4GetLookAtParamRH(&ViewMatrix, &ViewPosition, NULL, NULL);

	/* ライトパラメータの取得 */
	glGetLightfv(GL_LIGHT0, GL_AMBIENT, (GLfloat*)&LightAmbient);
	glGetLightfv(GL_LIGHT0, GL_DIFFUSE, (GLfloat*)&LightDiffuse);
	glGetLightfv(GL_LIGHT0, GL_SPECULAR, (GLfloat*)&LightSpecular);
	glGetLightfv(GL_LIGHT0, GL_POSITION, (GLfloat*)&LightPosition);
	glGetLightfv(GL_LIGHT0, GL_SPOT_EXPONENT, (GLfloat*)&LightSpotExponent);
	glGetLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, (GLfloat*)&LightSpotDirection);
	glGetLightfv(GL_LIGHT0, GL_SPOT_CUTOFF, (GLfloat*)&LightSpotCutoff);
	glGetLightfv(GL_LIGHT0, GL_CONSTANT_ATTENUATION, (GLfloat*)&LightConstantAttenuation);
	glGetLightfv(GL_LIGHT0, GL_LINEAR_ATTENUATION, (GLfloat*)&LightLinearAttenuation);
	glGetLightfv(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, (GLfloat*)&LightQuadraticAttenuation);
	/* グローバルアンビエントの取得 */
	glGetFloatv(GL_LIGHT_MODEL_AMBIENT, (GLfloat*)&LightModelAmbient);
	/* ライトの座標をワールド座標系に変換 */
	gsVector4Transform(&LightPosition, &LightPosition, &InvViewMatrix);
	/* スポットライトの方向をワールド座標系に変換 */
	gsVector3TransformNormal(&LightSpotDirection, &LightSpotDirection, &InvViewMatrix);

	/* ライトパラメータの設定 */
	gsSetShaderParam4f("gs_LightAmbient", &LightAmbient);
    gsSetShaderParam4f("gs_LightDiffuse", &LightDiffuse);
    gsSetShaderParam4f("gs_LightSpecular", &LightSpecular);
    gsSetShaderParam4f("gs_LightPosition", &LightPosition);
    gsSetShaderParam3f("gs_LightSpotDirection", &LightSpotDirection);
    gsSetShaderParam1f("gs_LightSpotExponent", LightSpotExponent);;
	gsSetShaderParam1f("gs_LightSpotCosInnerCutoff", gsCos(LightSpotExponent));
	gsSetShaderParam1f("gs_LightSpotCutoff", LightSpotCutoff);
    gsSetShaderParam1f("gs_LightSpotCosCutoff", gsCos(LightSpotCutoff));
    gsSetShaderParam1f("gs_LightConstantAttenuation", LightConstantAttenuation);
    gsSetShaderParam1f("gs_LightLinearAttenuation", LightLinearAttenuation);
    gsSetShaderParam1f("gs_LightQuadraticAttenuation", LightQuadraticAttenuation);
	/* グローバルアンビエントの設定 */
    gsSetShaderParam4f("gs_LightModelAmbient", &LightModelAmbient);

	/* リムライトの設定 */
	RimLightColor = s_RimLightColor;
	RimLightColor.a = s_RimLightExponent;
	gsSetShaderParam4f("gs_RimLightColor", &RimLightColor);

	/* ディザ半透明の設定 */
	gsSetShaderParam1f("gs_DitheredTransparency", s_DitheredTransparency);

    /* 変換行列の設定 */
	gsSetShaderParamMatrix4("gs_ModelMatrix", &ModelMatrix);
	gsSetShaderParamMatrix4("gs_ViewMatrix", &ViewMatrix);
	gsSetShaderParamMatrix4("gs_ProjectionMatrix", &ProjectionMatrix);
    gsSetShaderParamMatrix4("gs_ModelViewMatrix", &ModelViewMatrix);
    gsSetShaderParamMatrix4("gs_ModelViewProjectionMatrix", &ModelViewProjectionMatrix);
	gsSetShaderParamMatrix4("gs_NormalMatrix", &NormalMatrix);
	gsSetShaderParamMatrix4("gs_ModelNormalMatrix", &ModelNormalMatrix);

	/* 視点の座標の設定 */
	gsSetShaderParam3f("gs_ViewPosition", &ViewPosition);

	/* スクリーンパラメータの設定 */
	gsGetScreenParams(&ScreenParams);
	gsSetShaderParam4f("gs_ScreenParams", &ScreenParams);
	
	/* フォグパラメータの取得 */
	glGetIntegerv(GL_FOG_MODE, &FogMode);
	glGetFloatv(GL_FOG_COLOR, (GLfloat*)&FogColor);
	glGetFloatv(GL_FOG_START, &FogStart);
	glGetFloatv(GL_FOG_END, &FogEnd);
	glGetFloatv(GL_FOG_DENSITY, &FogDensity);
	/* フォグパラメータの設定 */
	gsSetShaderParam1i("gs_FogEnable", glIsEnabled(GL_FOG) == GL_TRUE ? 1 : 0);
	gsSetShaderParam1i("gs_FogMode", (FogMode == GL_EXP) ? 0 : (FogMode == GL_EXP2) ? 1: 2);
	gsSetShaderParam1f("gs_FogDensity", FogDensity);
	gsSetShaderParam1f("gs_FogStart", FogStart);
	gsSetShaderParam1f("gs_FogEnd", FogEnd);
	gsSetShaderParam4f("gs_FogColor", &FogColor);

	/* テクスチャパラメータの設定 */
	gsSetShaderParamTexture("gs_DiffuseTexture", 0);
	gsSetShaderParamTexture("gs_NormalTexture", 1);
	gsSetShaderParamTexture("gs_SpecularTexture", 2);
	gsSetShaderParamTexture("gs_AmbientOcclusionTexture", 3);
	gsSetShaderParamTexture("gs_EmissionTexture", 4);
	gsSetShaderParamTexture("gs_HeightTexture", 5);
	gsSetShaderParamTexture("gs_DiffuseTexture2", 6);
	gsSetShaderParamTexture("gs_NormalTexture2", 7);
	gsSetShaderParamTexture("gs_MaskTexture", 8);
	gsSetShaderParamTexture("gs_CubeTexture", 9);

    /* リフレクションプローブの設定 */
	if (s_bReflectionProbe == GS_TRUE)
	{
		WorldPosition.x = ModelMatrix.m[3][0];
		WorldPosition.y = ModelMatrix.m[3][1];
		WorldPosition.z = ModelMatrix.m[3][2];
		gsBindReflectionProbeTexture(&WorldPosition);
	}
	/* シャドウマップの設定 */
	gsBindShadowMap();
	/* 補助ライトの設定 */
	gsSetAuxLightShaderParam();
}

/*=============================================================================
*
* Purpose :  デフォルトシェーダーの使用終了．
*
*
* Return  : なし．
*
*============================================================================*/
extern void
gsEndDefaultShader
(
	void
)
{
	/* シェーダーの使用終了 */
	gsEndShader();

	/* OpenGLの状態を復帰 */
	glPopAttrib();
}

/*=============================================================================
*
* Purpose :  視錐台を更新する．
*
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUpdateFrustum
(
	void
)
{
	GSmatrix4 ProjectionMatrix;
	GSmatrix4 ViewMatrix;
	/* 透視変換行列の取得 */
	glGetFloatv(GL_PROJECTION_MATRIX, (GLfloat*)&ProjectionMatrix);
	/* 視野変換行列の取得 */
	glGetFloatv(GL_MODELVIEW_MATRIX, (GLfloat*)&ViewMatrix);
	/* 視錐台を作成する */
	gsFrustumFromMatrices(&s_Frustum, &ViewMatrix, &ProjectionMatrix);
}

/*=============================================================================
*
* Purpose : 視錐台を更新する．
*
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUpdateFrustumEx
(
	const GSmatrix4* pViewMatrix,			/* 視野変換行列		*/
	const GSmatrix4* pProjectionMatrix		/* 透視変換行列		*/
)
{
	/* 視錐台を作成する */
	gsFrustumFromMatrices(&s_Frustum, pViewMatrix, pProjectionMatrix);
}

/*=============================================================================
*
* Purpose : 視錐台を取得する
*
*
* Return  : なし．
*
*============================================================================*/
extern GSfrustum*
gsGetFrustum
(
	void
)
{
	return &s_Frustum;
}

/*=============================================================================
*
* Purpose : ボックスが視錐台内に存在するか調べる．
*
* Return  : 視錐台内に存在すれば真，存在しなければ偽を返す．
*
*============================================================================*/
extern GSboolean
gsIsBoxInsideFrustum
(
	const GSvector3* pMin,			/* ボックスを表す座標１	*/
	const GSvector3* pMax			/* ボックスを表す座標２	*/
)
{
	return gsFrustumIsBoxInside(&s_Frustum, pMin, pMax);
}

/*=============================================================================
*
* Purpose : 球体が視錐台内に存在するか調べる．
*
* Return  : 視錐台内に存在すれば真，存在しなければ偽を返す．
*
*============================================================================*/
extern GSboolean
gsIsSphereInsideFrustum
(
	const GSvector3* pCenter,		/* 球体の中心座標			*/
	GSfloat			 Radius			/* 球体の半径				*/
)
{
	return gsFrustumIsSphereInside(&s_Frustum, pCenter, Radius);
}

/*=============================================================================
*
* Purpose : 視錐台カリングをするオブジェクトのスケール値を設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetFrustumCullingObjectScale
(
	GSfloat			 scale			/* スケール値				*/
)
{
	s_FrustumCullingObjectScale = scale;
}

/*=============================================================================
*
* Purpose : 視錐台カリングをするオブジェクトのスケール値を取得する．
*
* Return  : なし．
*
*============================================================================*/
extern GSfloat
gsGetFrustumCullingObjectScale
(
	void
)
{
	return s_FrustumCullingObjectScale;
}

/*=============================================================================
*
* Purpose : リムライトのカラーを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetRimLightColor
(
	const GScolor* pColor			/* リムライトのカラーを設定する */
)
{
	s_RimLightColor = *pColor;
}

/*=============================================================================
*
* Purpose : リムライトのカラーを取得する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetRimLightColor
(
	GScolor* pColor					/* リムライトのカラーを設定する */
)
{
	*pColor = s_RimLightColor;
}

/*=============================================================================
*
* Purpose : リムライトのべき乗パラメータを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetRimLightExponent
(
	GSfloat exponent				/* リムライトのべき乗パラメータ */
)
{
	s_RimLightExponent = exponent;
}

/*=============================================================================
*
* Purpose : リムライトのカラーを設定する．
*
* Return  : なし．
*
*============================================================================*/
extern GSfloat
gsGetRimLightExponent
(
	void
)
{
	return s_RimLightExponent;
}

/*=============================================================================
*
* Purpose : ディザ半透明のα値を設定する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetDitheredTransparency
(
	GSfloat		alhpa				/* ディザ半透明のα値(0.0f～1.0) */
)
{
	s_DitheredTransparency = alhpa;
}

/*=============================================================================
*
* Purpose : ディザ半透明のα値を取得する．
*
* Return  : ディザ半透明のα値(0.0f～1.0) を返す．
*
*============================================================================*/
extern GSfloat
gsGetDitheredTransparency
(
	void
)
{
	return s_DitheredTransparency;
}

/*=============================================================================
*
* Purpose : Storage Bufferの作成．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateStorageBuffer
(
	GSuint			StorageBufferID,	/* Storage Buffer ID		    */
	GSuint			Size,				/* サイズ						*/
	const GSvoid*	pData				/* データ						*/
)
{
	/* バッファの使用方法を設定する */
	GLenum usage = (pData == NULL) ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW;
	/* Storage Bufferの作成 */
	gsCreateStorageBufferEx(StorageBufferID, Size, pData, usage);
}

/*=============================================================================
*
* Purpose : Storage Bufferの作成．(バッファの使用法の指定あり）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCreateStorageBufferEx
(
	GSuint			StorageBufferID,	/* Storage Buffer ID		    */
	GSuint			Size,				/* サイズ						*/
	const GSvoid*	pData,				/* データ						*/
	GLenum			Usage				/* バッファの使用方法			*/	
)
{
	/* StorageBufferの作成 */
	GSstorageBuffer* pStorageBuffer = gsStorageBufferNew(Size, pData, Usage);

	/* StorageBufferがあった場合は削除  */
	gsDeleteUniformBlock(StorageBufferID);

	/* StorageBufferの更新 */
	s_pStorageBuffers[StorageBufferID] = pStorageBuffer;
}

/*=============================================================================
*
* Purpose : Storage Bufferの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteStorageBuffer
(
	GSuint			StorageBufferID		/* Storage Buffer ID		    */
)
{
	if (s_pStorageBuffers[StorageBufferID] != NULL)
	{
		gsStorageBufferDelete(s_pStorageBuffers[StorageBufferID]);
		s_pStorageBuffers[StorageBufferID] = NULL;
	}
}

/*=============================================================================
*
* Purpose : Storage Bufferのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindStorageBuffer
(
	GSuint			StorageBufferID,	/* Storage Buffer ID		*/
	GSuint          index				/* バッファインデックス     */
)
{
	if (s_pStorageBuffers[StorageBufferID] == NULL)
	{
		return;
	}
	gsStorageBufferBind(s_pStorageBuffers[StorageBufferID], index);
}

/*=============================================================================
*
* Purpose : Storage Bufferのアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindStorageBuffer
(
	GSuint			StorageBufferID,	/* Storage Buffer ID		*/
	GSuint          index				/* バッファインデックス     */
)
{
	if (s_pStorageBuffers[StorageBufferID] == NULL)
	{
		return;
	}
	gsStorageBufferUnbind(s_pStorageBuffers[StorageBufferID], index);
}

/*=============================================================================
*
* Purpose : Storage Bufferの更新．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUpdateStorageBuffer
(
	GSuint			StorageBufferID,	/* Storage Buffer ID		*/
	const GSvoid*	pData				/* 更新するバッファデータ   */
)
{
	if (s_pStorageBuffers[StorageBufferID] == NULL)
	{
		return;
	}
	gsStorageBufferUpdate(
		s_pStorageBuffers[StorageBufferID],
		gsStorageBufferGetSize(s_pStorageBuffers[StorageBufferID]),
		0,
		pData
	);
}

/*=============================================================================
*
* Purpose : Storage Bufferの更新．(オフセット・サイズ指定あり）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUpdateStorageBufferEx
(
	GSuint			StorageBufferID,	/* Storage Buffer ID		        */
	GSuint			Size,				/* 更新するバッファデータのバイト数 */
	GSuint			Offset,				/* 更新する場所のオフセット         */
	const GSvoid*	pData				/* 更新するバッファデータ           */
)
{
	if (s_pStorageBuffers[StorageBufferID] == NULL)
	{
		return;
	}
	gsStorageBufferUpdate(s_pStorageBuffers[StorageBufferID], Size, Offset, pData);
}

/*=============================================================================
*
* Purpose : Storage Bufferからデータを取得．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetStorageBufferData
(
	GSuint			StorageBufferID,	/* Storage Buffer ID		        */
	GSuint			Size,				/* 取得するデータのバイト数			*/
	GSuint			Offset,				/* 取得するデータのオフセット       */
	GSvoid*			pData				/* 取得するデータを格納するアドレス */
)
{
    if (s_pStorageBuffers[StorageBufferID] == NULL)
    {
        return;
    }
    gsStorageBufferGetData(s_pStorageBuffers[StorageBufferID], Size, Offset, pData);
}

/********** End of File ******************************************************/
