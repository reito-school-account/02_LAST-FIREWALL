/******************************************************************************
* File Name : GSanimation.c                      Ver : 1.00  Date : 2002-07-31
*
* Description :
*
*       アニメーションデータ管理．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include	"GSanimation.h"
#include	"GSquaternion.h"
#include	"GSvector3.h"
#include	"GSmath.h"
#include	"gfile.h"
#include	"heap.h"
#include    "GSfile_path.h"
#include	<string.h>
#include	<memory.h>
#include	<math.h>

/****** 関数プロトタイプ宣言 *************************************************/

static void gsBoneFrameCleanUp( GSboneframe* );
static void gsKeyFrameCleanUp( GSkeyframe* );
static void gsAnimationInitialize( GSanimation*, GSuint );
static void gsBoneFrameInitialize( GSboneframe*, GSuint );
static void gsKeyFrameInitialize( GSkeyframe*, GSuint, GSuint, GSuint, GSuint );
static GSboolean gsBoneFrameLoadFile( GSboneframe*, GFILE );
static GSboolean gsKeyFrameLoadFile( GSkeyframe*, GFILE );
static GSboolean gsScaleKeyLoadFile( GSscalekey*, GFILE );
static GSboolean gsRotateKeyLoadFile( GSrotatekey*, GFILE );
static GSboolean gsPositionKeyLoadFile( GSpositionkey*, GFILE );
static GSboolean gsBoneFrameLoadFileBin( GSboneframe*, GFILE );
static GSboolean gsKeyFrameLoadFileBin( GSkeyframe*, GFILE );
static GSboolean gsScaleKeyLoadFileBin( GSscalekey*, GFILE );
static GSboolean gsRotateKeyLoadFileBin( GSrotatekey*, GFILE );
static GSboolean gsPositionKeyLoadFileBin( GSpositionkey*, GFILE );
static void gsBoneFrameGetKeyFrame( GSboneframe*, GSuint, GSfloat, GSvector3*, GSquaternion*, GSvector3* );
static GSuint gsBoneFrameGetEndTime( GSboneframe* );
static void gsKeyFrameGetKey( GSkeyframe*, GSfloat, GSvector3*, GSquaternion*, GSvector3* );
static void gsScaleKeyGetScale( GSuint, GSscalekey*, GSfloat, GSvector3* );
static void gsRotateKeyGetRotate( GSuint, GSrotatekey*, GSfloat, GSquaternion* );
static void gsPositionKeyGetPosition( GSuint, GSpositionkey*, GSfloat, GSvector3* );
static void gsBoneFrameGetKeyFrameDelta(GSboneframe* pBoneFrame, GSuint, GSfloat, GSfloat, GSquaternion*, GSvector3* );
static void gsKeyFrameGetKeyDelta(GSkeyframe*, GSfloat, GSfloat, GSboolean, GSquaternion*, GSvector3* );
static void gsRotateKeyGetRotateDelta(GSuint, GSrotatekey*, GSfloat, GSfloat, GSboolean, GSquaternion*);
static void gsPositionKeyGetPositionDelta(GSuint numPositionKeys, GSpositionkey* pPositionKeys, GSfloat, GSfloat, GSboolean, GSvector3*);
static void gsBoneFrameSetLoop( GSboneframe* );

/*=============================================================================
*
* Purpose : アニメーションデータの生成．
*
* Return  : アニメーションデータを返す．
*
*============================================================================*/
extern GSanimation*
gsAnimationNew
(
	void
)
{
	GSanimation*		pAnimation;

	pAnimation = new_object( sizeof( GSanimation ) );

	memset( pAnimation, 0, sizeof( GSanimation ) );

	return	pAnimation;
}

/*=============================================================================
*
* Purpose : アニメーションデータの消滅．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsAnimationDelete
(
	GSanimation*	pAnimation			/* アニメーションデータ			*/
)
{
	/* アニメーションデータのクリーンアップ */
	gsAnimationCleanUp( pAnimation );

	/* アニメーションデータを消滅させる */
	del_object( pAnimation );
}

/*=============================================================================
*
* Purpose : アニメーションデータのクリーンアップ．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsAnimationCleanUp
(
	GSanimation*	pAnimation			/* アニメーションデータ			*/
)
{
	GSuint			i;

	/* ボーンフレーム配列のクリーンアップ */
	for ( i = 0; i < pAnimation->numAnimations; i++ )
	{
		gsBoneFrameCleanUp( &pAnimation->pAnimations[i] );
	}

	if ( pAnimation->pAnimations != NULL )
	{
		/* ボーンフレーム配列を消滅 */
		del_object( pAnimation->pAnimations );

		pAnimation->pAnimations = NULL;
	}

	pAnimation->numAnimations = 0;
}

/*=============================================================================
*
* Purpose : アニメーションキーの取得．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsAnimationGetKeyFrame
(
	GSanimation*	pAnimation,			/* アニメーションデータ			*/
	GSuint			AnimationNo,		/* 取得するモーションナンバ		*/
	GSuint			BoneNo,				/* 取得するボーンナンバ			*/
	GSfloat			fGlobalTime,		/* 取得するキーのタイマ			*/
	GSvector3*		pOutScale,			/*-> スケール値					*/
	GSquaternion*	pOutRotate,			/*-> ローテート値				*/
	GSvector3*		pOutPosition		/*-> ポジション値				*/
)
{
	/* 各キーの値を初期化する */
	if (pOutScale != NULL)
	{
		gsVector3Init(pOutScale, 1.0f, 1.0f, 1.0f);
	}
	if (pOutRotate != NULL)
	{
		gsQuaternionIdentity(pOutRotate);

	}
	if (pOutPosition != NULL)
	{
		gsVector3Init(pOutPosition, 0.0f, 0.0f, 0.0f);
	}
	/* アニメーションナンバがアニメーションデータ数よりも大きい？ */
	if ( AnimationNo >= pAnimation->numAnimations )
	{
		return;
	}
	/* 指定アニメーション，指定ボーンのアニメーションキーを取得する */
	gsBoneFrameGetKeyFrame
	(
		&pAnimation->pAnimations[ AnimationNo ],
		BoneNo, fGlobalTime,
		pOutScale, pOutRotate, pOutPosition
	);
}

/*=============================================================================
*
* Purpose : アニメーションキーの差分を取得．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsAnimationGetKeyFrameDelta
(
	GSanimation*	pAnimation,			/* アニメーションデータ			*/
	GSuint			AnimationNo,		/* 取得するモーションナンバ		*/
	GSuint			BoneNo,				/* 取得するボーンナンバ			*/
	GSfloat			fCurrentTime,		/* 現在のキーのタイマ			*/
	GSfloat			fPrevTime,			/* 前回のキーのタイマ			*/
	GSquaternion*	pOutRotate,			/*-> ローテート値の差分			*/
	GSvector3*		pOutPosition		/*-> ポジション値の差分			*/
)
{
	/* 各キーの値を初期化する */
	if (pOutRotate != NULL)
	{
		gsQuaternionIdentity(pOutRotate);

	}
	if (pOutPosition != NULL)
	{
		gsVector3Init(pOutPosition, 0.0f, 0.0f, 0.0f);
	}
	/* アニメーションナンバがアニメーションデータ数よりも大きい？ */
	if (AnimationNo >= pAnimation->numAnimations)
	{
		return;
	}
	/* 指定ボーンのアニメーションキーの差分を取得する */
	gsBoneFrameGetKeyFrameDelta
	(
		&pAnimation->pAnimations[AnimationNo],
		BoneNo, fCurrentTime, fPrevTime,
		pOutRotate, pOutPosition
	);
}

/*=============================================================================
*
* Purpose : アニメーションファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsAnimationLoadFileTxt
(
	GSanimation*	pAnimation,			/* アニメーションデータ			*/
	const char*		pszFileName			/* モーションファイル名		*/
)
{
	GFILE			file;
	GSuint			numAnimations;
	GSuint			i;

	/* アニメーションファイルのオープン */
	if ( ( file = GFileOpen( pszFileName, "r" ) ) == NULL )
	{
		return	GS_FALSE;
	}

	/* アニメーションデータのクリーンアップ */
	gsAnimationCleanUp( pAnimation );

	/* アニメーションデータ数の読み込み */
	GFileReadDword( file, &numAnimations );

	/* アニメーションデータの初期化 */
	gsAnimationInitialize( pAnimation, numAnimations );

	/* ボーンフレームの読み込み */
	for ( i = 0; i < pAnimation->numAnimations; i++ )
	{
		gsBoneFrameLoadFile( &pAnimation->pAnimations[i], file );
		/* ループ再生フラグの設定 */
		gsBoneFrameSetLoop(&pAnimation->pAnimations[i]);
	}

	/* アニメーションファイルのクローズ */
	GFileClose( file );

	return	GS_TRUE;
}

/*=============================================================================
*
* Purpose : アニメーションファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsAnimationLoadFileBin
(
	GSanimation*	pAnimation,			/* アニメーションデータ			*/
	const char*		pszFileName			/* モーションファイル名		*/
)
{
	GFILE			file;
	GSuint			numAnimations;
	GSuint			i;

	/* アニメーションファイルのオープン */
	if ((file = GFileOpen(pszFileName, "rb")) == NULL)
	{
		return	GS_FALSE;
	}

	/* アニメーションデータのクリーンアップ */
	gsAnimationCleanUp(pAnimation);

	/* アニメーションデータ数の読み込み */
	GFileReadDwordBin(file, &numAnimations);

	/* アニメーションデータの初期化 */
	gsAnimationInitialize(pAnimation, numAnimations);

	/* ボーンフレームの読み込み */
	for (i = 0; i < pAnimation->numAnimations; i++)
	{
		gsBoneFrameLoadFileBin(&pAnimation->pAnimations[i], file);
		/* ループ再生フラグの設定 */
		gsBoneFrameSetLoop(&pAnimation->pAnimations[i]);
	}

	/* アニメーションファイルのクローズ */
	GFileClose(file);

	return	GS_TRUE;
}

/*=============================================================================
*
* Purpose : アニメーションファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsAnimationLoadFile
(
	GSanimation*	pAnimation,			/* アニメーションデータ		*/
	const char*		pszFileName			/* モーションファイル名		*/
)
{
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char animation_file[_MAX_PATH];
	/* ファイル名を分解する */
	gsSplitPath(pszFileName, drive, dir, fname, NULL);

	/* anmb -> anm の優先順位で読み込みをする */
	gsMakePath(animation_file, drive, dir, fname, ".anmb");
	if (gsAnimationLoadFileBin(pAnimation, animation_file) == GS_TRUE) {
		return GS_TRUE;
	}
	gsMakePath(animation_file, drive, dir, fname, ".anm");
	if (gsAnimationLoadFileTxt(pAnimation, animation_file) == GS_TRUE) {
		return GS_TRUE;
	}
	return GS_FALSE;
}

/*=============================================================================
*
* Purpose : 指定アニメーションのボーン数を返す．
*
* Return  : ボーン数を返す．
*
*============================================================================*/
extern GSuint
gsAnimationGetNumBones
(
	GSanimation*	pAnimation,			/* アニメーションデータ		*/
	GSuint			AnimationNo			/* アニメーションナンバ		*/
)
{
	if ( AnimationNo >= pAnimation->numAnimations )
	{
		return	0;
	}

	return	pAnimation->pAnimations[ AnimationNo ].numBoneFrames;
}

/*=============================================================================
*
* Purpose : アニメーションの終了タイマを調べる．
*
* Return  : アニメーションの終了タイマを返す．
*
*============================================================================*/
extern GSuint
gsAnimationGetEndTime
(
	GSanimation*	pAnimation,			/* アニメーションデータ		*/
	GSuint			AnimationNo			/* アニメーションナンバ		*/
)
{
	if ( AnimationNo >= pAnimation->numAnimations )
	{
		return	0;
	}
	return gsBoneFrameGetEndTime(&pAnimation->pAnimations[AnimationNo]);
}

/*=============================================================================
*
* Purpose : アニメーションのループ再生の指定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsAnimationSetLoop
(
	GSanimation* pAnimation,			/* アニメーションデータ		*/
	GSuint		 AnimationNo,			/* アニメーションナンバ		*/
	GSboolean	 bLoop					/* ループ再生フラグ		    */
)
{
	if (AnimationNo >= pAnimation->numAnimations)
	{
		return;
	}
	pAnimation->pAnimations[AnimationNo].bLoop = bLoop;
}

/*=============================================================================
*
* Purpose : アニメーションがループ再生確認する．
*
* Return  : ループアニメーションであれば真を返す。
*
*============================================================================*/
extern GSboolean
gsAnimationIsLoop
(
	GSanimation* pAnimation,			/* アニメーションデータ		*/
	GSuint		 AnimationNo			/* アニメーションナンバ		*/
)
{
	if (AnimationNo >= pAnimation->numAnimations)
	{
		return GS_TRUE;
	}
	return pAnimation->pAnimations[AnimationNo].bLoop;
}

/*=============================================================================
*
* Purpose : アニメーション情報の設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsAnimationSetKeyFrameInfo
(
	GSanimation*	pAnimation,			/* アニメーションデータ			*/
	GSuint			AnimationNo,		/* 設定するモーションナンバ		*/
	GSuint			BoneNo,				/* 設定するボーンナンバ			*/
	GSbitfield		fKeyFrameInfo		/* キーフレーム情報				*/
)
{
	if (AnimationNo >= pAnimation->numAnimations)
	{
		return;
	}
	if (BoneNo >= pAnimation->pAnimations[AnimationNo].numBoneFrames)
	{
		return;
	}
	pAnimation->pAnimations[AnimationNo].pBoneFrames[BoneNo].fKeyFrameInfo = fKeyFrameInfo;
}

/*=============================================================================
*
* Purpose : アニメーション情報の取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSbitfield
gsAnimationGetKeyFrameInfo
(
	GSanimation*	pAnimation,			/* アニメーションデータ			*/
	GSuint			AnimationNo,		/* 取得するモーションナンバ		*/
	GSuint			BoneNo				/* 取得するボーンナンバ			*/
)
{
	if (AnimationNo >= pAnimation->numAnimations)
	{
		return 0;
	}
	if (BoneNo >= pAnimation->pAnimations[AnimationNo].numBoneFrames)
	{
		return 0;
	}
	return pAnimation->pAnimations[AnimationNo].pBoneFrames[BoneNo].fKeyFrameInfo;
}

/*=============================================================================
*
* Purpose : アニメーション数を取得する．
*
* Return  : アニメーション数を返す．
*
*============================================================================*/
extern GSuint
gsAnimationGetNumAnimations
(
	GSanimation* pAnimation			/* アニメーションデータ		*/
)
{
	return pAnimation->numAnimations;
}

/*-----------------------------------------------------------------------------
*
* Purpose : ボーンフレームのクリーンアップ．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsBoneFrameCleanUp
(
	GSboneframe*		pBoneFrame			/* ボーンフレーム			*/
)
{
	GSuint			i;

	/* キーフレーム配列のクリーンアップ */
	for ( i = 0; i < pBoneFrame->numBoneFrames; i++ )
	{
		gsKeyFrameCleanUp( &pBoneFrame->pBoneFrames[i] );
	}

	if ( pBoneFrame->pBoneFrames != NULL )
	{
		/* キーフレーム配列を消滅 */
		del_object( pBoneFrame->pBoneFrames );

		pBoneFrame->pBoneFrames = NULL;
	}

	pBoneFrame->pBoneFrames = 0;
}

/*-----------------------------------------------------------------------------
*
* Purpose : キーフレームのクリーンアップ．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsKeyFrameCleanUp
(
	GSkeyframe*	pKeyFrame				/* キーフレーム				*/
)
{
	/* スケールキーを消滅 */
	if ( pKeyFrame->pScaleKeys != NULL )
	{
		del_object( pKeyFrame->pScaleKeys );
	}

	/* ローテートキーを消滅 */
	if ( pKeyFrame->pRotateKeys != NULL )
	{
		del_object( pKeyFrame->pRotateKeys );
	}

	/* ポジションキーを消滅 */
	if ( pKeyFrame->pPositionKeys != NULL )
	{
		del_object( pKeyFrame->pPositionKeys );
	}

	/* キーフレームデータを初期化 */
	pKeyFrame->fKeyFrameInfo   = 0;
	pKeyFrame->numScaleKeys    = 0;
	pKeyFrame->numRotateKeys   = 0;
	pKeyFrame->numPositionKeys = 0;
	pKeyFrame->pScaleKeys      = NULL;
	pKeyFrame->pRotateKeys     = NULL;
	pKeyFrame->pPositionKeys   = NULL;
}

/*-----------------------------------------------------------------------------
*
* Purpose : アニメーションデータの初期化．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsAnimationInitialize
(
	GSanimation*	pAnimation,			/* アニメーションデータ			*/
	GSuint			numAnimations		/* アニメーションデータ数		*/
)
{
	size_t			size;

	/* アニメーションデータのクリーンアップ */
	gsAnimationCleanUp( pAnimation );

	pAnimation->numAnimations = numAnimations;

	/* ボーンフレーム配列の生成 */
	if ( ( size = sizeof(GSboneframe) * pAnimation->numAnimations ) != 0 )
	{
		pAnimation->pAnimations = new_object( size );

		memset( pAnimation->pAnimations, 0, size );
	}
}

/*-----------------------------------------------------------------------------
*
* Purpose : ボーンフレームの初期化．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsBoneFrameInitialize
(
	GSboneframe*	pBoneFrame,			/* ボーンフレーム			*/
	GSuint			numBones			/* ボーンデータ数			*/
)
{
	size_t			size;

	/* ボーンフレームのクリーンアップ */
	gsBoneFrameCleanUp( pBoneFrame );

	/* ボーンフレーム数を設定 */
	pBoneFrame->numBoneFrames = numBones;

	/* デフォルトがループ再生 */
	pBoneFrame->bLoop = GS_TRUE;

	/* ボーンフレーム配列の生成 */
	if ( ( size = sizeof(GSkeyframe) * pBoneFrame->numBoneFrames ) != 0 )
	{
		pBoneFrame->pBoneFrames = new_object( size );

		memset( pBoneFrame->pBoneFrames, 0, size );
	}
}

/*-----------------------------------------------------------------------------
*
* Purpose : キーフレームの初期化．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsKeyFrameInitialize
(
	GSkeyframe*	pKeyFrame,				/* キーフレーム				*/
	GSuint		fKeyFrameInfo,			/* キーフレーム情報			*/
	GSuint		numScaleKeys,			/* スケールキー数			*/
	GSuint		numRotateKeys,			/* ローテートキー数			*/
	GSuint		numPositionKeys			/* ポジションキー数			*/
)
{
	size_t			size;

	/* キーフレームデータのクリーンアップ */
	gsKeyFrameCleanUp( pKeyFrame );

	/* キーフレームデータの初期化 */
	pKeyFrame->fKeyFrameInfo   = fKeyFrameInfo;
	pKeyFrame->numScaleKeys    = numScaleKeys;
	pKeyFrame->numRotateKeys   = numRotateKeys;
	pKeyFrame->numPositionKeys = numPositionKeys;

	/* スケールキーの生成 */
	pKeyFrame->pScaleKeys = NULL;
	if ( ( size = sizeof(GSscalekey) * pKeyFrame->numScaleKeys ) != 0 )
	{
		pKeyFrame->pScaleKeys = new_object( size );

		memset( pKeyFrame->pScaleKeys, 0, size );
	}

	/* ローテートキーの生成 */
	pKeyFrame->pRotateKeys = NULL;
	if ( ( size = sizeof(GSrotatekey) * pKeyFrame->numRotateKeys ) != 0 )
	{
		pKeyFrame->pRotateKeys = new_object( size );

		memset( pKeyFrame->pRotateKeys, 0, size );
	}

	/* ポジションキーの生成 */
	pKeyFrame->pPositionKeys = NULL;
	if ( ( size = sizeof(GSpositionkey) * pKeyFrame->numPositionKeys ) != 0 )
	{
		pKeyFrame->pPositionKeys = new_object( size );

		memset( pKeyFrame->pPositionKeys, 0, size );
	}
}

/*-----------------------------------------------------------------------------
*
* Purpose : ボーンフレームの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsBoneFrameLoadFile
(
	GSboneframe*	pBoneFrame,			/* ボーンフレーム			*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	GSuint		i;
	GSuint		numBoneFrames = 0;

	/* ボーンデータ数の読み込み */
	GFileReadDword( file, &numBoneFrames );

	/* ボーンフレームの初期化 */
	gsBoneFrameInitialize( pBoneFrame, numBoneFrames );

	/* キーフレームデータを読み込む */
	for ( i = 0; i < pBoneFrame->numBoneFrames; i++ )
	{
		gsKeyFrameLoadFile( &pBoneFrame->pBoneFrames[i], file );
		/* インデックスからボーン名を作成(テキスト形式のファイルにはボーン名がないため） */
		sprintf_s(pBoneFrame->pBoneFrames[i].BoneName, 64, "Bone%u", i);
	}
	/* アニメーションの終了時間を調べる */
	pBoneFrame->EndKeyFrameTime = gsBoneFrameGetEndTime(pBoneFrame);

	return	GFileIsSuccess( file );
}

/*-----------------------------------------------------------------------------
*
* Purpose : キーフレームの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsKeyFrameLoadFile
(
	GSkeyframe*		pKeyFrame,			/* キーフレーム				*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	GSuint		i;
	GSuint		fKeyFrameInfo   = 0;
	GSuint		numMatrixKeys   = 0;
	GSuint		numScaleKeys    = 0;
	GSuint		numRotateKeys   = 0;
	GSuint		numPositionKeys = 0;

	/* キーフレーム情報の読み込み */
	GFileReadDwordHex( file, &fKeyFrameInfo );

	/* スケールキー数の読み込み */
	GFileReadDword( file, &numScaleKeys );

	/* ローテートキー数の読み込み */
	GFileReadDword( file, &numRotateKeys );

	/* ポジションキー数の読み込み */
	GFileReadDword( file, &numPositionKeys );

	/* マトリクスキー数の読み込み（現在マトリクスキーは使用しない） */
	GFileReadDword( file, &numMatrixKeys );

	/* キーフレームデータの初期化*/
	gsKeyFrameInitialize
	(
		pKeyFrame,
		fKeyFrameInfo,
		numScaleKeys,
		numRotateKeys,
		numPositionKeys
	);

	/* スケールキーの読み込み */
	for ( i = 0 ;i < pKeyFrame->numScaleKeys; i++ )
	{
		gsScaleKeyLoadFile( &pKeyFrame->pScaleKeys[i], file );
	}

	/* ローテートキーの読み込み */
	for ( i = 0 ;i < pKeyFrame->numRotateKeys; i++ )
	{
		gsRotateKeyLoadFile( &pKeyFrame->pRotateKeys[i], file );
	}

	/* ポジションキーの読み込み */
	for ( i = 0 ;i < pKeyFrame->numPositionKeys; i++ )
	{
		gsPositionKeyLoadFile( &pKeyFrame->pPositionKeys[i], file );
	}

	return	GFileIsSuccess( file );
}

/*-----------------------------------------------------------------------------
*
* Purpose : スケールキーの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsScaleKeyLoadFile
(
	GSscalekey*		pKey,				/* スケールキー				*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	/* タイマ値の読み込み */
	GFileReadDword( file, &pKey->Time );

	/* スケール値の読み込み */
	GFileReadVector3( file, &pKey->Scale );

	return	GFileIsSuccess( file );
}

/*-----------------------------------------------------------------------------
*
* Purpose : ローテートキーの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsRotateKeyLoadFile
(
	GSrotatekey*	pKey,				/* ローテートキー			*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	/* タイマ値の読み込み */
	GFileReadDword( file, &pKey->Time );

	/* ローテート値の読み込み */
	GFileReadQuaternion( file, &pKey->Rotate );

	/* クォータニオンを正規化する */
	gsQuaternionNormalize( &pKey->Rotate, &pKey->Rotate );

	return	GFileIsSuccess( file );
}

/*-----------------------------------------------------------------------------
*
* Purpose : ポジションキーの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsPositionKeyLoadFile
(
	GSpositionkey*	pKey,				/* ポジションキー			*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	/* タイマ値の読み込み */
	GFileReadDword( file, &pKey->Time );

	/* ポジション値の読み込み */
	GFileReadVector3( file, &pKey->Position );

	return	GFileIsSuccess( file );
}

/*-----------------------------------------------------------------------------
*
* Purpose : ボーンフレームの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsBoneFrameLoadFileBin
(
	GSboneframe*	pBoneFrame,			/* ボーンフレーム			*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	GSuint		i;
	GSuint		numBoneFrames = 0;

	/* ボーンデータ数の読み込み */
	GFileReadDwordBin(file, &numBoneFrames);

	/* ボーンフレームの初期化 */
	gsBoneFrameInitialize(pBoneFrame, numBoneFrames);

	/* キーフレームデータを読み込む */
	for (i = 0; i < pBoneFrame->numBoneFrames; i++)
	{
		gsKeyFrameLoadFileBin(&pBoneFrame->pBoneFrames[i], file);
	}
	/* アニメーションの終了時間を調べる */
	pBoneFrame->EndKeyFrameTime = gsBoneFrameGetEndTime(pBoneFrame);

	return	GFileIsSuccess(file);
}

/*-----------------------------------------------------------------------------
*
* Purpose : キーフレームの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsKeyFrameLoadFileBin
(
	GSkeyframe*		pKeyFrame,			/* キーフレーム				*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	GSuint		i;
	GSuint		fKeyFrameInfo = 0;
	GSuint		numMatrixKeys = 0;
	GSuint		numScaleKeys = 0;
	GSuint		numRotateKeys = 0;
	GSuint		numPositionKeys = 0;

	/* ボーン名の読み込み */
	GFileReadStringBin(file, 64, pKeyFrame->BoneName);

	/* キーフレーム情報の読み込み */
	GFileReadDwordBin(file, &fKeyFrameInfo);

	/* スケールキー数の読み込み */
	GFileReadDwordBin(file, &numScaleKeys);

	/* ローテートキー数の読み込み */
	GFileReadDwordBin(file, &numRotateKeys);

	/* ポジションキー数の読み込み */
	GFileReadDwordBin(file, &numPositionKeys);

	/* マトリクスキー数の読み込み（現在マトリクスキーは使用しない） */
	GFileReadDwordBin(file, &numMatrixKeys);

	/* キーフレームデータの初期化*/
	gsKeyFrameInitialize
	(
		pKeyFrame,
		fKeyFrameInfo,
		numScaleKeys,
		numRotateKeys,
		numPositionKeys
	);

	/* スケールキーの読み込み */
	for (i = 0; i < pKeyFrame->numScaleKeys; i++)
	{
		gsScaleKeyLoadFileBin(&pKeyFrame->pScaleKeys[i], file);
	}

	/* ローテートキーの読み込み */
	for (i = 0; i < pKeyFrame->numRotateKeys; i++)
	{
		gsRotateKeyLoadFileBin(&pKeyFrame->pRotateKeys[i], file);
	}

	/* ポジションキーの読み込み */
	for (i = 0; i < pKeyFrame->numPositionKeys; i++)
	{
		gsPositionKeyLoadFileBin(&pKeyFrame->pPositionKeys[i], file);
	}

	return	GFileIsSuccess(file);
}

/*-----------------------------------------------------------------------------
*
* Purpose : スケールキーの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsScaleKeyLoadFileBin
(
	GSscalekey*		pKey,				/* スケールキー				*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	/* タイマ値の読み込み */
	GFileReadDwordBin(file, &pKey->Time);

	/* スケール値の読み込み */
	GFileReadVector3Bin(file, &pKey->Scale);

	return	GFileIsSuccess(file);
}

/*-----------------------------------------------------------------------------
*
* Purpose : ローテートキーの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsRotateKeyLoadFileBin
(
	GSrotatekey*	pKey,				/* ローテートキー			*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	/* タイマ値の読み込み */
	GFileReadDwordBin(file, &pKey->Time);

	/* ローテート値の読み込み */
	GFileReadQuaternionBin(file, &pKey->Rotate);

	/* クォータニオンを正規化する */
	gsQuaternionNormalize(&pKey->Rotate, &pKey->Rotate);

	return	GFileIsSuccess(file);
}

/*-----------------------------------------------------------------------------
*
* Purpose : ポジションキーの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すると偽を返す．
*
*----------------------------------------------------------------------------*/
static GSboolean
gsPositionKeyLoadFileBin
(
	GSpositionkey*	pKey,				/* ポジションキー			*/
	GFILE			file				/* ファイルハンドラ			*/
)
{
	/* タイマ値の読み込み */
	GFileReadDwordBin(file, &pKey->Time);

	/* ポジション値の読み込み */
	GFileReadVector3Bin(file, &pKey->Position);

	return	GFileIsSuccess(file);
}

/*-----------------------------------------------------------------------------
*
* Purpose : 指定ボーンのキーフレームデータの取得．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsBoneFrameGetKeyFrame
(
	GSboneframe*	pBoneFrame,			/* ボーンフレームキーフレーム	*/
	GSuint			BoneNo,				/* 取得するボーンのＩＤ			*/
	GSfloat			fGlobalTime,		/* 取得するキーのタイマ			*/
	GSvector3*		pOutScale,			/*-> スケール値					*/
	GSquaternion*	pOutRotate,			/*-> ローテート値				*/
	GSvector3*		pOutPosition		/*-> ポジション値				*/
)
{
	GSfloat time;
	/* ボーンナンバがボーンフレーム数よりも大きい？ */
	if ( BoneNo >= pBoneFrame->numBoneFrames )
	{
		return;
	}

	if (pBoneFrame->bLoop == GS_TRUE)
	{
		/* アニメーションタイマをループさせる */
		time = fmodf(fGlobalTime, (GSfloat)pBoneFrame->EndKeyFrameTime);
	}
	else
	{
		/* アニメーションタイマをクランプする */
		time = MIN(fGlobalTime, (GSfloat)pBoneFrame->EndKeyFrameTime);
	}

	/* キーフレームデータからスケール値，ローテート値，ポジション値を取得 */
	gsKeyFrameGetKey
	(
		&pBoneFrame->pBoneFrames[ BoneNo ],	
		time, pOutScale, pOutRotate, pOutPosition
	);
}

/*-----------------------------------------------------------------------------
*
* Purpose : 指定ボーンのキーフレームデータの取得．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsBoneFrameGetKeyFrameDelta
(
	GSboneframe*	pBoneFrame,			/* ボーンフレームキーフレーム	*/
	GSuint			BoneNo,				/* 取得するボーンのＩＤ			*/
	GSfloat			fCurrentTime,		/* 現在のキーのタイマ			*/
	GSfloat			fPrevTime,			/* 前回のキーのタイマ			*/
	GSquaternion*	pOutRotate,			/*-> ローテート値の差分			*/
	GSvector3*		pOutPosition		/*-> ポジション値の差分			*/
)
{
	/* ボーンナンバがボーンフレーム数よりも大きい？ */
	if (BoneNo >= pBoneFrame->numBoneFrames)
	{
		return;
	}
	/* キーフレームデータからローテート値，ポジション値の差分を取得 */
	gsKeyFrameGetKeyDelta
	(
		&pBoneFrame->pBoneFrames[BoneNo],
		fCurrentTime, fPrevTime,
		pBoneFrame->bLoop,
		pOutRotate, pOutPosition
	);
}

/*-----------------------------------------------------------------------------
*
* Purpose : ボーンフレームのアニメーション終了タイマを調べる．
*
* Return  : アニメーションの終了タイマを返す．
*
*----------------------------------------------------------------------------*/
static GSuint
gsBoneFrameGetEndTime
(
	GSboneframe*	pBoneFrame			/* ボーンフレームキーフレーム	*/
)
{
	GSkeyframe*		pKeyFrame;
	GSuint			EndTime;
	GSuint			i;

	/* 終了タイムの初期化 */
	EndTime = 0;

	/* 終了タイマの一番多いキーを検索する */
	for (i = 0; i < pBoneFrame->numBoneFrames; i++)
	{
		pKeyFrame = &pBoneFrame->pBoneFrames[i];

		if (pKeyFrame->numScaleKeys != 0)
		{
			EndTime = MAX(EndTime, pKeyFrame->pScaleKeys[pKeyFrame->numScaleKeys - 1].Time);
		}
		if (pKeyFrame->numRotateKeys != 0)
		{
			EndTime = MAX(EndTime, pKeyFrame->pRotateKeys[pKeyFrame->numRotateKeys - 1].Time);
		}
		if (pKeyFrame->numPositionKeys != 0)
		{
			EndTime = MAX(EndTime, pKeyFrame->pPositionKeys[pKeyFrame->numPositionKeys - 1].Time);
		}
	}

	return	EndTime;
}


/*-----------------------------------------------------------------------------
*
* Purpose : ボーンフレームにループ設定をする
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsBoneFrameSetLoop
(
	GSboneframe* pBoneFrame			/* ボーンフレームキーフレーム	*/
)
{
	if (pBoneFrame->numBoneFrames > 0) {
		pBoneFrame->bLoop = (pBoneFrame->pBoneFrames[0].fKeyFrameInfo & GS_ANIMATION_CLAMP) != 0 ? GS_FALSE : GS_TRUE;
	}
}

/*-----------------------------------------------------------------------------
*
* Purpose : キーフレームデータの取得．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsKeyFrameGetKey
(
	GSkeyframe*		pKeyFrame,			/* マトリクスキー配列			*/
	GSfloat			fGlobalTime,		/* 取得するキーのタイマ			*/
	GSvector3*		pOutScale,			/*-> スケール値					*/
	GSquaternion*	pOutRotate,			/*-> ローテート値				*/
	GSvector3*		pOutPosition		/*-> ポジション値				*/
)
{
	/* 各キーの値を初期化する */
	if (pOutScale != NULL)
	{
		gsVector3Init(pOutScale, 1.0f, 1.0f, 1.0f);
	}
	if (pOutRotate != NULL)
	{
		gsQuaternionIdentity(pOutRotate);
	}
	if (pOutPosition != NULL)
	{
		gsVector3Init(pOutPosition, 0.0f, 0.0f, 0.0f);
	}

	/* スケールキーを持っているか？ */
	if ( pKeyFrame->numScaleKeys != 0 && pOutScale != NULL)
	{
		/* スケールキーを取得する */
		gsScaleKeyGetScale
		(
			pKeyFrame->numScaleKeys,
			pKeyFrame->pScaleKeys,
			fGlobalTime,
			pOutScale
		);
	}

	/* ローテートキーを持っているか？ */
	if ( pKeyFrame->numRotateKeys != 0 && pOutRotate != NULL)
	{
		/* ローテートキーを取得する */
		gsRotateKeyGetRotate
		(
			pKeyFrame->numRotateKeys,
			pKeyFrame->pRotateKeys,
			fGlobalTime,
			pOutRotate
		);
		// ルートモーションの指定がある場合は、回転キーを無効にする
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_R) != 0) {
			gsQuaternionIdentity(pOutRotate);
		}
	}

	/* ポジションキーを持っているか？ */
	if (pKeyFrame->numPositionKeys != 0 && pOutPosition != NULL)
	{
		/* ポジションキーを取得する */
		gsPositionKeyGetPosition
		(
			pKeyFrame->numPositionKeys,
			pKeyFrame->pPositionKeys,
			fGlobalTime,
			pOutPosition
		);
		// ルートモーションの指定がある場合は、平行移動量を無効にする
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_X) != 0) {
			pOutPosition->x = 0.0f;
		}
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_Y) != 0) {
			pOutPosition->y = 0.0f;
		}
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_Z) != 0) {
			pOutPosition->z = 0.0f;
		}
	}
}

/*-----------------------------------------------------------------------------
*
* Purpose : キーフレームデータの差分の取得．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsKeyFrameGetKeyDelta
(
	GSkeyframe*		pKeyFrame,			/* キーフレーム					*/
	GSfloat			fCurrentTime,		/* 現在のキーのタイマ			*/
	GSfloat			fPrevTime,			/* 前回のキーのタイマ			*/
	GSboolean       bLoop,				/* ループ再生か？				*/
	GSquaternion*	pOutRotate,			/*-> ローテート値の差分			*/
	GSvector3*		pOutPosition		/*-> ポジション値の差分			*/
)
{
	/* 各キーの値を初期化する */
	if (pOutRotate != NULL)
	{
		gsQuaternionIdentity(pOutRotate);
	}
	if (pOutPosition != NULL)
	{
		gsVector3Init(pOutPosition, 0.0f, 0.0f, 0.0f);
	}

	/* ローテートキーを持っているか？ */
	if (pKeyFrame->numRotateKeys != 0 && pOutRotate != NULL)
	{
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_R) == 0)
		{
			/* ルートモーションの指定がない場合は、回転キーを無効にする */
			gsQuaternionIdentity(pOutRotate);
		}
		else
		{
			/* ローテートキーを取得する */
			gsRotateKeyGetRotateDelta
			(
				pKeyFrame->numRotateKeys,
				pKeyFrame->pRotateKeys,
				fCurrentTime, fPrevTime,
				bLoop,
				pOutRotate
			);
		}
	}

	/* ポジションキーを持っているか？ */
	if (pKeyFrame->numPositionKeys != 0 && pOutPosition != NULL)
	{
		/* ポジションキーを取得する */
		gsPositionKeyGetPositionDelta
		(
			pKeyFrame->numPositionKeys,
			pKeyFrame->pPositionKeys,
			fCurrentTime, fPrevTime,
			bLoop,
			pOutPosition
		);
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_X) == 0)
		{
			pOutPosition->x = 0.0f;
		}
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_Y) == 0)
		{
			pOutPosition->y = 0.0f;
		}
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_Z) == 0)
		{
			pOutPosition->z = 0.0f;
		}
		/* ルートローテーションの指定がある場合はポジションキーをローカル座標に変換する　*/
		if ((pKeyFrame->fKeyFrameInfo & GS_ANIMATION_ROOT_MOTION_R) != 0)
		{
			if (pKeyFrame->numRotateKeys == 0)
			{
				return;
			}
			GSfloat endTime = (GSfloat)pKeyFrame->pRotateKeys[pKeyFrame->numRotateKeys - 1].Time;
			if (bLoop == GS_TRUE)
			{
				fCurrentTime = (GSfloat)fmod(fCurrentTime, endTime);
			}
			else
			{
				fCurrentTime = MIN(fCurrentTime, endTime);
			}
			GSquaternion currentRotate;
			GSquaternion invCurrentRotate;
			/* ローテートキーを取得する */
			gsRotateKeyGetRotate
			(
				pKeyFrame->numRotateKeys,
				pKeyFrame->pRotateKeys,
				fCurrentTime,
				&currentRotate
			);
			/* ポジションをローカル座標系に変換する */
			gsQuaternionInverse(&invCurrentRotate, &currentRotate);
			gsQuaternionTransform(pOutPosition, &invCurrentRotate, pOutPosition);
		}
	}
}

/*-----------------------------------------------------------------------------
*
* Purpose : スケールキーの取得．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsScaleKeyGetScale
(
	GSuint			numScaleKeys,		/* スケールキー数		*/
	GSscalekey*		pScaleKeys,			/* スケールキー配列		*/
	GSfloat			fGlobalTime,		/* 取得するキーのタイマ	*/
	GSvector3*		pScale				/*-> 取得したスケール値	*/
)
{
	GSfloat			fTime1;
	GSfloat			fTime2;
	GSfloat			fLerpValue;
	GSuint			iKey1;
	GSuint			iKey2;

	if (fGlobalTime <= (GSfloat)pScaleKeys[0].Time)
	{
		*pScale = pScaleKeys[0].Scale;
		return;
	}
	if (fGlobalTime >= (GSfloat)pScaleKeys[numScaleKeys - 1].Time)
	{
		*pScale = pScaleKeys[numScaleKeys - 1].Scale;
		return;
	}

	/* キーフレームの区間を2分探索する */
	iKey1 = 0;
	iKey2 = numScaleKeys - 1;
	while ((iKey1 + 1) < iKey2)
	{
		int mid = (iKey1 + iKey2) / 2;
		GSfloat midTime = (GSfloat)pScaleKeys[mid].Time;
		if (midTime == fGlobalTime) {
			iKey1 = mid;
			iKey2 = mid;
		}
		else if (midTime < fGlobalTime)
		{
			iKey1 = mid;
		}
		else
		{
			iKey2 = mid;
		}
	}

	fTime1 = (GSfloat)pScaleKeys[iKey1].Time;
	fTime2 = (GSfloat)pScaleKeys[iKey2].Time;

	if ( ( fTime2 - fTime1 ) == 0 )
	{
		fLerpValue = 0;
	}
	else
	{
		fLerpValue =  ( fGlobalTime - fTime1 )  / ( fTime2 - fTime1 );
	}

	/* スケールキーの線形補間を行う */
	gsVector3Lerp
	(
		pScale,
		&pScaleKeys[iKey1].Scale, 
		&pScaleKeys[iKey2].Scale,
		fLerpValue
	);
}

/*-----------------------------------------------------------------------------
*
* Purpose : ローテートキーの取得．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsRotateKeyGetRotate
(
	GSuint			numRotateKeys,		/* ローテートキー数			*/
	GSrotatekey*	pRotateKeys,		/* ローテートキー配列		*/
	GSfloat			fGlobalTime,		/* 取得するキーのタイマ		*/
	GSquaternion*	pRotate				/*-> 取得したローテート値	*/
)
{
	GSfloat			fTime1;
	GSfloat			fTime2;
	GSfloat			fLerpValue;
	GSuint			iKey1;
	GSuint			iKey2;

	if (fGlobalTime <= (GSfloat)pRotateKeys[0].Time)
	{
		*pRotate = pRotateKeys[0].Rotate;
		return;
	}
	if (fGlobalTime >= (GSfloat)pRotateKeys[numRotateKeys - 1].Time)
	{
		*pRotate = pRotateKeys[numRotateKeys - 1].Rotate;
		return;
	}

	/* キーフレームの区間を2分探索する */
	iKey1 = 0;
	iKey2 = numRotateKeys - 1;
	while ((iKey1 + 1) < iKey2)
	{
		int mid = (iKey1 + iKey2) / 2;
		GSfloat midTime = (GSfloat)pRotateKeys[mid].Time;
		if (midTime == fGlobalTime) {
			iKey1 = mid;
			iKey2 = mid;
		}
		else if (midTime < fGlobalTime)
		{
			iKey1 = mid;
		}
		else
		{
			iKey2 = mid;
		}
	}

	fTime1 = (GSfloat)pRotateKeys[iKey1].Time;
	fTime2 = (GSfloat)pRotateKeys[iKey2].Time;

	if ( ( fTime2 - fTime1 ) == 0 )
	{
		fLerpValue = 0;
	}
	else
	{
		fLerpValue =  ( fGlobalTime - fTime1 )  / ( fTime2 - fTime1 );
	}

	/* ローテートキーの線形補間を行う */
	gsQuaternionSlerp
	(
		pRotate,
		&pRotateKeys[iKey1].Rotate,
		&pRotateKeys[iKey2].Rotate,
		fLerpValue
	);
}

/*-----------------------------------------------------------------------------
*
* Purpose : ポジションキーの取得．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsPositionKeyGetPosition
(
	GSuint			numPositionKeys,	/* ポジションキー数		*/
	GSpositionkey*	pPositionKeys,		/* ポジションキー配列	*/
	GSfloat			fGlobalTime,		/* 取得するキーのタイマ	*/
	GSvector3*		pPosition			/*-> 取得したポジション	*/
)
{
	GSfloat			fTime1;
	GSfloat			fTime2;
	GSfloat			fLerpValue;
	GSuint			iKey1;
	GSuint			iKey2;

	if (fGlobalTime <= (GSfloat)pPositionKeys[0].Time)
	{
		*pPosition = pPositionKeys[0].Position;
		return;
	}
	if (fGlobalTime >= (GSfloat)pPositionKeys[numPositionKeys - 1].Time)
	{
		*pPosition = pPositionKeys[numPositionKeys - 1].Position;
		return;
	}

	/* キーフレームの区間を2分探索（バイナリサーチ）する */
	iKey1 = 0;
	iKey2 = numPositionKeys - 1;
	while ((iKey1 + 1) < iKey2)
	{
		int mid = (iKey1 + iKey2) / 2;
		GSfloat midTime = (GSfloat)pPositionKeys[mid].Time;
		if (midTime == fGlobalTime) {
			iKey1 = mid;
			iKey2 = mid;
		}
		else if (midTime < fGlobalTime)
		{
			iKey1 = mid;
		}
		else
		{
			iKey2 = mid;
		}
	}
	fTime1 = (GSfloat)pPositionKeys[iKey1].Time;
	fTime2 = (GSfloat)pPositionKeys[iKey2].Time;

	if ( ( fTime2 - fTime1 ) ==0 )
	{
		fLerpValue = 0;
	}
	else
	{
		fLerpValue =  ( fGlobalTime - fTime1 )  / ( fTime2 - fTime1 );
	}

	/* ポジションキーの線形補間を行う */
	gsVector3Lerp
	(
		pPosition,
		&pPositionKeys[iKey1].Position,
		&pPositionKeys[iKey2].Position,
		fLerpValue
	);
}

/*-----------------------------------------------------------------------------
*
* Purpose : ポジションキーの差分を取得
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsPositionKeyGetPositionDelta
(
	GSuint			numPositionKeys,	/* ポジションキー数		    */
	GSpositionkey*  pPositionKeys,		/* ポジションキー配列	    */
	GSfloat			fCurrentTime,		/* 現在のタイマ	            */
	GSfloat			fPrevTime,			/* 前回のタイマ             */
	GSboolean		bLoop,				/* ループアニメーションか？ */
	GSvector3*		pPosition			/*-> 取得したポジション	    */
)
{
	// 終了時間を取得
	GSfloat   endTime       = (GSfloat)pPositionKeys[numPositionKeys - 1].Time;
	// 開始位置を取得
	GSvector3 startPosition = pPositionKeys[0].Position;
	// 終了位置を取得
	GSvector3 endPosition   = pPositionKeys[numPositionKeys - 1].Position;
	if (bLoop == GS_FALSE)
	{
		// ループではない場合は各時間を終了時間でクランプする
		fCurrentTime = MIN(fCurrentTime, endTime);
		fPrevTime    = MIN(fPrevTime,    endTime);
	}
	// 差分を計算
	GSfloat deltaTime = fCurrentTime - fPrevTime;
	// 余りを求める
	GSfloat modCurrentTime = (GSfloat)fmod(fCurrentTime, endTime);
	GSfloat modPrevTime    = (GSfloat)fmod(fPrevTime,    endTime);
	GSfloat repeatCount = 0.0f;
	if (deltaTime > endTime)
	{
		// 繰り返し回数を計算する
		repeatCount = (deltaTime - (endTime - modPrevTime) - modCurrentTime) / endTime;
	}
	// リピート回数分の移動量を計算する
	GSvector3 repeatDeltaPosition;
	gsVector3Scale(&repeatDeltaPosition, &endPosition, repeatCount);
	if (bLoop == GS_TRUE)
	{
		// 時間をループさせる
		fCurrentTime = modCurrentTime;
		fPrevTime    = modPrevTime;
	}
	// 前回の位置を取得
	GSvector3 prevPosition;
	gsPositionKeyGetPosition(numPositionKeys, pPositionKeys, fPrevTime,    &prevPosition);
	// 今回の位置を取得
	GSvector3 currentPosition;
	gsPositionKeyGetPosition(numPositionKeys, pPositionKeys, fCurrentTime, &currentPosition);
	if (fPrevTime <= fCurrentTime)
	{
		// ループしなかった場合は今回の位置と前回の位置の差分を求める
		gsVector3Subtract(pPosition, &currentPosition, &prevPosition);
		// リピート回数分の移動量を加える
		gsVector3Add(pPosition, pPosition, &repeatDeltaPosition);
		return;
	}
	GSvector3 endDeltaPosition;
	GSvector3 startDeltaPosition;
	// 終了位置と前回位置のとの差分を求める
	gsVector3Subtract(&endDeltaPosition, &endPosition, &prevPosition);
	// 開始位置と今回位置のとの差分を求める
	gsVector3Subtract(&startDeltaPosition, &currentPosition, &startPosition);
	// 開始と終了位置の差分を加算
	gsVector3Subtract(pPosition, &startDeltaPosition, &endDeltaPosition);
	// リピート回数分の移動量を加える
	gsVector3Add(pPosition, pPosition, &repeatDeltaPosition);
}

/*-----------------------------------------------------------------------------
*
* Purpose : 回転キーの差分を取得
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
gsRotateKeyGetRotateDelta
(
	GSuint			numRotateKeys,		/* ローテートキー数			*/
	GSrotatekey*	pRotateKeys,		/* ローテートキー配列		*/
	GSfloat			fCurrentTime,		/* 現在のタイマ	            */
	GSfloat			fPrevTime,			/* 前回のタイマ             */
	GSboolean		bLoop,				/* ループアニメーションか？ */
	GSquaternion*	pRotate				/*-> 取得したローテート値	*/
)
{
	// 終了時間を取得
	GSfloat endTime = (GSfloat)pRotateKeys[numRotateKeys - 1].Time;
	// 開始位置を取得
	GSquaternion startRotate = pRotateKeys[0].Rotate;
	// 終了位置を取得
	GSquaternion endRotate = pRotateKeys[numRotateKeys - 1].Rotate;
	if (bLoop == GS_FALSE)
	{
		// ループではない場合は各時間を終了時間でクランプする
		fCurrentTime = MIN(fCurrentTime, endTime);
		fPrevTime = MIN(fPrevTime, endTime);
	}
	// 差分を計算
	GSfloat deltaTime = fCurrentTime - fPrevTime;
	// 余りを求める
	GSfloat modCurrentTime = (GSfloat)fmod(fCurrentTime, endTime);
	GSfloat modPrevTime    = (GSfloat)fmod(fPrevTime,    endTime);
	GSfloat repeatCount    = 0.0f;
	if (deltaTime > endTime)
	{
		// 繰り返し回数を計算する
		repeatCount = (deltaTime - (endTime - modPrevTime) - modCurrentTime) / endTime;
	}
	// リピート回数分の回転量を計算する
	GSfloat endAngle;
	GSvector3 endAxis;
	gsQuaternionToRotate(&endRotate, &endAngle, &endAxis.x, &endAxis.y, &endAxis.z);
	GSquaternion repeatDeltaRotate;
	gsQuaternionRotate(&repeatDeltaRotate, endAngle * repeatCount, endAxis.x, endAxis.y, endAxis.z);
	if (bLoop == GS_TRUE)
	{
		// 時間をループさせる
		fCurrentTime = modCurrentTime;
		fPrevTime    = modPrevTime;
	}
	// 前回のローテーションを取得
	GSquaternion prevRotation;
	gsRotateKeyGetRotate(numRotateKeys, pRotateKeys, fPrevTime, &prevRotation);
	// 今回のローテーションを取得
	GSquaternion currentRotation;
	gsRotateKeyGetRotate(numRotateKeys, pRotateKeys, fCurrentTime, &currentRotation);
	if (fPrevTime <= fCurrentTime)
	{
		// ループしなかった場合は今回の位置と前回の位置の差分を求める
		GSquaternion invPrevRotate;
		gsQuaternionInverse(&invPrevRotate, &prevRotation);
		// 回転の差分を計算する
		gsQuaternionMultiply(pRotate, &invPrevRotate, &currentRotation);
		// リピート回数分の回転を合成
		gsQuaternionMultiply(pRotate, &repeatDeltaRotate, pRotate);
		return;
	}
	// 終了回転と前回回転のとの差分を求める
	GSquaternion invPrevRotate;
	gsQuaternionInverse(&invPrevRotate, &prevRotation);
	GSquaternion endDeltaRotate;
	gsQuaternionMultiply(&endDeltaRotate, &invPrevRotate, &endRotate);
	// 開始回転と今回回転のとの差分を求める
	GSquaternion invStartRotate;
	gsQuaternionInverse(&invStartRotate, &startRotate);
	GSquaternion startDeltaRotate;
	gsQuaternionMultiply(&startDeltaRotate, &invStartRotate, &currentRotation);
	// 開始回転と終了回転の差分を合成
	gsQuaternionMultiply(pRotate, &startDeltaRotate, &endDeltaRotate);
	// リピート回数分の回転を合成
	gsQuaternionMultiply(pRotate, &repeatDeltaRotate, pRotate);
}


/********** End of File ******************************************************/
