/******************************************************************************
* File Name : gssound.c                            Ver : 1.00  Date : 98-10-22
*
* Description :
*
*       サウンドシステム．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include	"gssound.h"
#include	"gmidires.h"
#include	"gwaveres.h"
#include    "GSogg_sound.h"
#include    <math.h>

/****** 定数宣言 *************************************************************/

#define	DEFAULT_SE_MAX	512		/* デフォルトのＳＥリソースの最大数		*/
#define	DEFAULT_BGM_MAX	32		/* デフォルトのＢＧＭリソースの最大数	*/

/****** 変数宣言 *************************************************************/

static HWND          Hwnd   = 0;    /* ウィンドウハンドラ       */
static GSOUND        GSound = NULL;	/* サウンドハンドラ         */
static GMIDIRESOURCE MRes   = NULL;	/* ＭＩＤＩリソースハンドラ */
static GWAVERESOURCE WRes   = NULL;	/* ＷＡＶＥリソースハンドラ */
static GMIDI         Bgm    = NULL;	/* 現在再生中のＢＧＭ       */

/* SEのマスターボリューム */
static float MasterVolumeSE = 1.0f;

/* 各SEのボリューム */
static float VolumeSE[DEFAULT_SE_MAX];

/* BGMのボリューム */
static float VolumeBGM = 1.0f;

/* DirectSoundのプライマリバッファのボリューム */
static float PrimaryVolume = 1.0f;

/****** 関数プロトタイプ宣言 *************************************************/

static int volume_to_ds_volume(float);

/*=============================================================================
*
* Purpose : サウンドシステムの初期化．
*
* Return  : 初期化に成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
BOOL
gsInitSound
(
	HWND			hwnd			/* ウィンドウハンドラ       */
)
{
	/* ウィンドウハンドラの保存 */
	Hwnd = hwnd;
	
	/* DirectSoundのプライマリバッファのボリュームを初期化 */
	PrimaryVolume = 1.0f;

	/* BGMのボリュームを初期化 */
	VolumeBGM = 1.0f;

	if ( GSound == NULL )
	{
		/* ゲームシステム用サウンドの生成 */
		GSound = GSoundNew( hwnd );
	}

	if ( GSound != NULL )
	{
		/* ＭＩＤＩリソースの生成 */
		if ( MRes == NULL )
		{
			MRes = GMidiResNew( GSound );
		}

		/* ＷＡＶＥリソースの生成 */
		if ( WRes == NULL )
		{
			WRes = GWaveResNew( GSound );
		}

		/* ＢＧＭの初期化 */
		gsInitBGM( DEFAULT_BGM_MAX );

		/* ＳＥの初期化   */
		gsInitSE( DEFAULT_SE_MAX );

		return	TRUE;
	}
	return	FALSE;
}

/*=============================================================================
*
* Purpose : サウンドシステムの終了処理．
*
* Return  : なし．
*
*============================================================================*/
void
gsFinishSound
(
	void
)
{
	if ( GSound == NULL )
	{
		return;
	}

	/* ＭＩＤＩサウンドの停止 */
	GSoundStopMidi( GSound );

	/* ＷＡＶＥサウンドの停止 */
	GSoundStopWave( GSound );

	/* ＭＩＤＩリソース管理の消滅 */
	GMidiResDelete( MRes );

	/* ＷＡＶＥリソース管理の消滅 */
	GWaveResDelete( WRes );

	/* ゲームシステム用サウンドの消滅 */
	GSoundDelete( GSound );

	/* ハンドラを全て初期化 */
	GSound = NULL;
	MRes   = NULL;
	WRes   = NULL;

	/* Oggサウンドの終了処理 */
	gsFinishOggSound();
}

/*=============================================================================
*
* Purpose : ウィンドウがアクティブになった時の処理．
*
* Return  : なし．
*
*============================================================================*/
void
gsActivateSound
(
	BOOL		active				/* アクティブフラグ         */
)
{
	if ( GSound == NULL )
	{
		return;
	}

	GSoundActivateApp( GSound, active );
}

/*=============================================================================
*
* Purpose : 全てのサウンドを停止する．
*
* Return  : なし．
*
*============================================================================*/
void
gsStopSound
(
	void
)
{
	if ( GSound == NULL )
	{
		return;
	}

	/* ＭＩＤＩとＷＡＶＥの再生を停止 */
	GSoundStop( GSound );

	/* BGMの停止 */
	gsStopBGM();
}

/*=============================================================================
*
* Purpose : ＢＧＭの初期化．
*
* Return  : なし．
*
*============================================================================*/
void
gsInitBGM
(
	int				n				/* ＢＧＭリソースデータ数   */
)
{
	(void)n;
	/* Oggサウンドの初期化 */
	gsInitOggSound(Hwnd);
}

/*=============================================================================
*
* Purpose : ＢＧＭデータファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
BOOL
gsLoadBGM
(
	GRESOURCEID		id,				/* ＢＧＭリソースＩＤ       */
	const char*		fname,			/* ＢＧＭファイル名         */
	BOOL			flag			/* ループ指定フラグ         */
)
{
	BOOL result;

	/* Oggサウンドの読み込み */
	result = gsLoadOggSound(id, fname, flag);

	/* ボリュームの設定 */
	gsSetVolumeBGM(VolumeBGM);

	return result;
}

/*=============================================================================
*
* Purpose : ＢＧＭの解放．
*
* Return  : なし．
*
*============================================================================*/
void
gsDeleteBGM
(
	GRESOURCEID		id				/* ＢＧＭリソースＩＤ       */
)
{
	/* Oggサウンドの削除 */
	gsDeleteOggSound(id);
}

/*=============================================================================
*
* Purpose : ＢＧＭの再生．
*
* Return  : なし．
*
*============================================================================*/
void
gsPlayBGM
(
	GRESOURCEID		id				/* ＢＧＭリソースＩＤ   */
)
{
	/* Oggサウンドの再生 */
	gsPlayOggSound(id);
}

/*=============================================================================
*
* Purpose : ＢＧＭの停止．
*
* Return  : なし．
*
*============================================================================*/
void
gsStopBGM
(
	void
)
{
	/* Oggサウンドの停止 */
	gsStopOggSound();
}

/*=============================================================================
*
* Purpose : ＢＧＭの一時停止．
*
* Return  : なし．
*
*============================================================================*/
void
gsPauseBGM
(
	void
)
{
	/* Oggサウンドの一時停止 */
	gsPauseOggSound();
}

/*=============================================================================
*
* Purpose : ＢＧＭの一時停止からの再開．
*
* Return  : なし．
*
*============================================================================*/
void
gsRestartBGM
(
	void
)
{
	/* Oggサウンド一時停止からの再開 */
	gsRestartOggSound();
}

/*=============================================================================
*
* Purpose : ＢＧＭが再生中か調べる．
*
* Return  : 再生中であれば真，再生中でなければ偽を返す．
*
*============================================================================*/
BOOL
gsIsPlayBGM
(
	void
)
{
	/* Oggサウンドが再生中か？ */
	return gsIsPlayOggSound();
}

/*=============================================================================
*
* Purpose : ＢＧＭが一時停止中か調べる．
*
* Return  : 一時停止中であれば真，再生中であれば偽を返す．
*
*============================================================================*/
BOOL
gsIsPauseBGM
(
	void
)
{
	/* Oggサウンドが一時停止中か？ */
	return gsIsPauseOggSound();
}

/*=============================================================================
*
* Purpose : ＢＧＭのボリュームを設定する．
*
* Return  : なし．
*
*============================================================================*/
void
gsSetVolumeBGM
(
	float			volume			/* ボリューム 0.0(無音）～1.0（デフォルト）  */
)
{
	VolumeBGM = volume;

	gsSetOggSoundVolume(VolumeBGM);
}

/*=============================================================================
*
* Purpose : ＢＧＭのボリュームを取得する．
*
* Return  : ボリュームを返す．ボリューム 0.0(無音）～1.0（デフォルト）
*
*============================================================================*/
float
gsGetVolumeBGM
(
	void
)
{
	return VolumeBGM;
}

/*=============================================================================
*
* Purpose : ＳＥの初期化．
*
* Return  : なし．
*
*============================================================================*/
void
gsInitSE
(
	int				n				/* ＳＥリソースデータ数   */
)
{
	int i;

	if ( GSound == NULL )
	{
		return;
	}
	/* WAVEのマスターボリュームを初期化 */
	MasterVolumeSE = 1.0f;

	/* 各WAVEのボリュームを初期化 */
	for (i = 0; i < DEFAULT_SE_MAX; ++i) {
		VolumeSE[i] = 1.0f;
	}

	/* ＷＡＶＥサウンドの停止 */
	GSoundStopWave( GSound );

	/* ＷＡＶＥリソースの初期化 */
	GWaveResInit( WRes, n );
}

/*=============================================================================
*
* Purpose : ＳＥデータファイルの読み込み．
*
* Return  : 読み込みに成功すれば真，失敗すれば偽を返す．
*
*============================================================================*/
BOOL
gsLoadSE
(
	GRESOURCEID		id,				/* ＳＥリソースＩＤ         */
	const char*		fname,			/* ＳＥデータファイル名     */
	int				cnt,			/* 同時再生数               */
	GWAVEFLAG		flag			/* 再生タイプフラグ         */
)
{
	GWAVE			wave;

	if ( GSound == NULL )
	{
		return	FALSE;
	}

	/* ＷＡＶＥリソースの取得 */
	if ( ( wave = GWaveResGetResource( WRes, id ) ) != NULL )
	{
		/* ＷＡＶＥリソースの解放 */
		GWaveResDelResource( WRes, id );
	}

	/* ＷＡＶＥリソースの読み込み */
	if (GWaveResLoadResource(WRes, id, fname, cnt, flag) == FALSE)
	{
		return FALSE;
	}

	/* マスターボリュームを考慮してボリュームの変更を行う */
	gsSetVolumeSE(id, 1.0f);

	return TRUE;
}

/*=============================================================================
*
* Purpose : ＳＥの解放．
*
* Return  : なし．
*
*============================================================================*/
void
gsDeleteSE
(
	GRESOURCEID		id				/* ＢＧＭリソースＩＤ       */
)
{
	GWAVE			wave;

	if ( WRes == NULL )
	{
		return;
	}

	/* ＷＡＶＥリソースの取得 */
	if ( ( wave = GWaveResGetResource( WRes, id ) ) != NULL )
	{
		/* ＷＡＶＥリソースの解放 */
		GWaveResDelResource( WRes, id );
	}
}

/*=============================================================================
*
* Purpose : ＳＥの再生．
*
* Return  : なし．
*
*============================================================================*/
void
gsPlaySE
(
	GRESOURCEID		id					/* ＳＥリソースＩＤ     */
)
{
	GWAVE			wave;

	if ( GSound == NULL )
	{
		return;
	}

	/* ＷＡＶＥリソースの取得 */
	if ( ( wave = GWaveResGetResource( WRes, id ) ) == NULL )
	{
		return;
	}

	/* ＷＡＶＥデータを再生 */
	GWavePlay( wave );
}

/*=============================================================================
*
* Purpose : ＳＥの停止．
*
* Return  : なし．
*
*============================================================================*/
void
gsStopSE
(
	GRESOURCEID		id					/* ＳＥリソースＩＤ     */
)
{
	GWAVE			wave;

	if ( GSound == NULL )
	{
		return;
	}

	/* ＷＡＶＥリソースの取得 */
	if ( ( wave = GWaveResGetResource( WRes, id ) ) == NULL )
	{
		return;
	}

	/* ＷＡＶＥデータを停止 */
	GWaveStop( wave );
}

/*=============================================================================
*
* Purpose : ＳＥが再生中か調べる．
*
* Return  : 再生中であれば真，再生中でなければ偽を返す．
*
*============================================================================*/
BOOL
gsIsPlaySE
(
	GRESOURCEID		id					/* ＳＥリソースＩＤ     */
)
{
	GWAVE			wave;

	if ( GSound == NULL )
	{
		return	FALSE;
	}

	/* ＷＡＶＥリソースの取得 */
	if ( ( wave = GWaveResGetResource( WRes, id ) ) == NULL )
	{
		return	FALSE;
	}

	return	GWaveIsPlay( wave );
}

/*=============================================================================
*
* Purpose : ＳＥのボリュームを設定する．
*
* Return  : なし．
*
*============================================================================*/
void
gsSetVolumeSE
(
	GRESOURCEID		id,					/* ＳＥリソースＩＤ     */
	float			volume				/* ボリューム 0.0(無音）～1.0（デフォルト）  */
)
{
	GWAVE			wave;

	if (GSound == NULL)
	{
		return;
	}

	/* ＷＡＶＥリソースの取得 */
	if ((wave = GWaveResGetResource(WRes, id)) == NULL)
	{
		return;
	}
	/* 現在のボリュームを保存する */
	VolumeSE[id] = volume;
	/* ＷＡＶＥデータのボリューム調整 */
	GWaveSetVolume(wave, volume_to_ds_volume(volume * MasterVolumeSE));
}

/*=============================================================================
*
* Purpose : ＳＥのマスターボリュームを設定する．
*
* Return  : なし．
*
*============================================================================*/
void
gsSetMasterVolumeSE
(
	float			volume				/* ボリューム 0.0(無音）～1.0（デフォルト）  */
)
{
	int id;

	if (GSound == NULL)
	{
		return;
	}
	/* マスターボリュームを更新 */
	MasterVolumeSE = volume;

	/* マスターボリュームが更新されたため、全SEのボリュームを再設定する */
	for (id = 0; id < DEFAULT_SE_MAX; ++id)
	{
		gsSetVolumeSE(id, VolumeSE[id]);
	}
}

/*=============================================================================
*
* Purpose : ＢＧＭとＳＥ共通のマスターボリュームを設定する．
*
* Return  : なし．
*
*============================================================================*/
void
gsSetPrimaryVolume
(
	float			volume				/* ボリューム 0.0(無音）～1.0（デフォルト）  */
)
{
	/* プライマリバッファのボリュームを設定 */
	PrimaryVolume = volume;

	/* ＷＡＶＥデータのマスターボリューム調整 */
	GSoundSetMasterVolumeWave(GSound, volume_to_ds_volume(PrimaryVolume));
}

/*=============================================================================
*
* Purpose : ＳＥのボリュームを取得する．(SEのマスターボリュームは考慮しない）
*
* Return  : ボリュームを返す．0.0(無音）～1.0（デフォルト）
*
*============================================================================*/
float
gsGetVolumeSE
(
	GRESOURCEID		id
)
{
	if (id >= DEFAULT_SE_MAX)
	{
		return 0.0f;
	}
	return VolumeSE[id];
}

/*=============================================================================
*
* Purpose : ＳＥのマスターボリュームを取得する．
*
* Return  : ボリュームを返す．0.0(無音）～1.0（デフォルト）
*
*============================================================================*/
float
gsGetMasterVolumeSE
(
	void
)
{
	return MasterVolumeSE;
}

/*=============================================================================
*
* Purpose : ＢＧＭとＳＥ共通のマスターボリュームを設定する．
*
* Return  : ボリュームを返す．0.0(無音）～1.0（デフォルト）
*
*============================================================================*/
float
gsGetPrimaryVolume
(
	void
)
{
	return PrimaryVolume;
}

/*-----------------------------------------------------------------------------
*
* Purpose : 正規化されたボリュームをDirectSoundのボリュームに変換．
*
* Return  : DirectSoundのボリュームを返す．
*
*-----------------------------------------------------------------------------*/
static int
volume_to_ds_volume
(
	float			volume	/* ボリューム 0.0(無音）～1.0（デフォルト）  */
)
{
	int wavVolume;
	/* ボリュームはデシベル単位なので非線形で指定する */
	if (volume < 0.0f) volume = 0.0f;
	if (volume > 1.0f) volume = 1.0f;
	wavVolume = DSBVOLUME_MIN;
	if (volume > 0.0f) {
		wavVolume = (int)(5000.0 * log10(volume));
	}
	if (wavVolume < DSBVOLUME_MIN) wavVolume = DSBVOLUME_MIN;
	if (wavVolume > DSBVOLUME_MAX) wavVolume = DSBVOLUME_MAX;
	return wavVolume;
}

/********** End of File ******************************************************/
