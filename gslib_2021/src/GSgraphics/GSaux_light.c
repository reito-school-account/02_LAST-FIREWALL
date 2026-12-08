/******************************************************************************
* File Name : GSaux_light.c                      Ver : 1.00  Date : 2022-05-11
*
* Description :
*
*       補助ライト．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include    "GSaux_light.h"
#include	"heap.h"
#include	"gfile.h"

/****** データ型宣言 *********************************************************/

/* 補助ライト配列の最大数　*/
#define GS_AUX_LIGHT_ARRAY_MAX	256

/* 補助ライトの最大数 */
#define GS_AUX_LIGHT_MAX	    1024

typedef struct                      /* 補助ライト構造体              */
{
    /* ライトのタイプ */
    GSenum          type;
    /* ライトのカラー  */
    GScolor         color;
    /* ライトの位置   */
    GSvector3       position;
    /* ライトの影響範囲 */
    GSfloat         range;
    /* ライトの視野台カリング範囲（この範囲を超えると描画されない */
    GSfloat         culling;
    /* スポットライトの方向   */
    GSvector3       direction;
    /* スポットライトの外側の角度 */
    GSfloat         outerAngle;
    /* スポットライトの内側の角度 */
    GSfloat         innerAngle;

} GSauxLight;

typedef	struct						/* 補助ライト配列		       */
{
    /* 補助ライト数 */
    GSuint          numAuxLights;
    /* 補助ライト  */
    GSauxLight*     pAuxLights;

} GSauxLightArray;

/* 補助ライトデータ */
static GSauxLightArray*     s_pAuxLightArrays[GS_AUX_LIGHT_ARRAY_MAX];

/* バインド中の補助ライト */
static GSuint			    s_BindAuxLight = 0;

/* アクティブな補助ライトの最大数 */
#define GS_ACTIVE_AUX_LIGHT_MAX	    16

/* 補助ライト数 */
static GSuint		s_AuxLightCount;
/* 補助ライトのカラー */
static GScolor		s_AuxLightDiffuse[GS_ACTIVE_AUX_LIGHT_MAX];
/* 補助ライトの座標 */
static GSvector4	s_AuxLightPosition[GS_ACTIVE_AUX_LIGHT_MAX];
/* 補助スポットライトの方向 */
static GSvector3	s_AuxLightSpotDirection[GS_ACTIVE_AUX_LIGHT_MAX];
/* 補助スポットライトの角度 */
static GSvector4    s_AuxLightSpotCutoff[GS_ACTIVE_AUX_LIGHT_MAX];
/* 現在アクティブな補助ライトの最大数 */
static GSuint       s_ActiveAuxLightMax = GS_ACTIVE_AUX_LIGHT_MAX;

/*=============================================================================
*
* Purpose : 補助ライトの読み込み．
*
* Return  : 読み込みが成功すれば真、失敗すれば偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadAuxLight
(
    GSuint      id,			/* 補助ライトID            */
    const char* pszFileName	/* 補助ライトファイル名    */
) 
{
    GFILE			    file;
    GSauxLightArray*    pAuxLightArray;
    GSuint              i;

    /* 古い補助ライトを削除 */
    gsDeleteAuxLight(id);

    /* 補助ライトファイルをオープンする */
    if ((file = GFileOpen(pszFileName, "r")) == NULL)
    {
        /* ファイルがオープンできなかった */
        return	GS_FALSE;
    }
    pAuxLightArray = new_object(sizeof(GSauxLightArray));

    /* 補助ライト数を読み込む */
    GFileReadDword(file, &pAuxLightArray->numAuxLights);
    /* 補助ライト配列を作成 */
    pAuxLightArray->pAuxLights = new_object(sizeof(GSauxLight) * pAuxLightArray->numAuxLights);

    /* 補助ライトを読み込む */
    for (i = 0; i < pAuxLightArray->numAuxLights; ++i)
    {
        GSauxLight* pAuxLight = &pAuxLightArray->pAuxLights[i];
        GFileReadDword(file, &pAuxLight->type);
        GFileReadColor(file, &pAuxLight->color);
        GFileReadVector3(file, &pAuxLight->position);
        GFileReadFloat(file, &pAuxLight->range);
        GFileReadFloat(file, &pAuxLight->culling);
        memset(&pAuxLight->direction, 0, sizeof(GSvector3));
        pAuxLight->outerAngle = 180.0f;
        pAuxLight->innerAngle = 180.0f;
        /* スポットライトか？ */
        if (pAuxLight->type == GS_AUX_LIGHT_TYPE_SPOT)
        {
            /* スポットライトの方向 */
            GFileReadVector3(file, &pAuxLight->direction);
            /* スポットライトの外側の角度 */
            GFileReadFloat(file, &pAuxLight->outerAngle);
            /* スポットライトの内側の角度 */
            GFileReadFloat(file, &pAuxLight->innerAngle);
        }
    }
    GFileClose(file);

    /* 読み込んだ補助ライトを保存 */
    s_pAuxLightArrays[id] = pAuxLightArray;

    return GS_TRUE;
}

/*=============================================================================
*
* Purpose : 補助ライトの削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDeleteAuxLight
(
    GSuint      id			/* 補助ライトID          */
)
{

    if (id >= GS_AUX_LIGHT_ARRAY_MAX)
    {
        return;
    }
    if (id == s_BindAuxLight) {
        gsUnbindAuxLight();
    }
    if (s_pAuxLightArrays[id] != NULL)
    {
        del_object(s_pAuxLightArrays[id]->pAuxLights);
        del_object(s_pAuxLightArrays[id]);
        s_pAuxLightArrays[id] = NULL;
    }
}

/*=============================================================================
*
* Purpose : 全補助ライトを初期化．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInitAuxLight
(
    void
)
{
    /* 古い補助ライトを削除する */
    gsCleanupAuxLight();
}

/*=============================================================================
*
* Purpose : 全補助ライトを削除．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsCleanupAuxLight
(
    void
)
{
    GSuint id;

    /* 補助ライトのバインド解除 */
    gsUnbindAuxLight();

    /* 現在の補助ライトを削除 */
    for (id = 0; id < GS_AUX_LIGHT_ARRAY_MAX; ++id) {
        gsDeleteAuxLight(id);
    }
}

/*=============================================================================
*
* Purpose : 補助ライトのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsBindAuxLight
(
    GSuint      id			/* 補助ライトID          */
)
{
    GSauxLightArray*    pAuxLightArray;
    GSuint              numAuxLight;
    GSmatrix4           viewMatrix;
    GSvector3           viewPosition;
    GSuint              i, j;
    static GSauxLight*  pAuxLights[GS_AUX_LIGHT_MAX];

    /* バインド中のIDを保存 */
    s_BindAuxLight = id;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[s_BindAuxLight];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    /* 視野錐台の更新 */
    gsUpdateFrustum();

    /* 視野変換行列を取得 */
    gsMatrix4GetModelViewProjectionFromOpenGL(NULL, &viewMatrix, NULL, NULL);
    /* 視点の位置を取得 */
    gsMatrix4GetLookAtParamRH(&viewMatrix, &viewPosition, NULL, NULL);

    /* 視野錐台に入っているライトの設定を取得する */
    numAuxLight = 0;
    for (i = 0; i < pAuxLightArray->numAuxLights && i < GS_AUX_LIGHT_MAX; ++i)
    {
        GSauxLight* pAuxLight = &pAuxLightArray->pAuxLights[i];
        /* 視野錐台に入っているかつ影響範囲が０ではないライトを設定　*/
        if (gsIsSphereInsideFrustum(&pAuxLight->position, pAuxLight->culling) && pAuxLight->range > 0.0f)
        {
            pAuxLights[numAuxLight] = pAuxLight;
            ++numAuxLight;
        }
    }

    /* 視点に近い順番にソートする */
    for (i = 0; i < numAuxLight; ++i)
    {
        for (j = i + 1; j < numAuxLight; ++j)
        {
            GSfloat distance1 = gsVector3DistanceSq(&viewPosition, &pAuxLights[i]->position);
            GSfloat distance2 = gsVector3DistanceSq(&viewPosition, &pAuxLights[j]->position);
            if (distance1 > distance2)
            {
                GSauxLight* w = pAuxLights[i];
                pAuxLights[i] = pAuxLights[j];
                pAuxLights[j] = w;
            }
        }
    }

    /* 先頭からActiveAuxLightMaxまでのライトを設定をする */
    s_AuxLightCount = MIN(numAuxLight, s_ActiveAuxLightMax);
    for (i = 0; i < s_AuxLightCount; ++i)
    {
        GSauxLight* pAuxLight = pAuxLights[i];
        /* ライトの座標・w成分を影響範囲に使用 */
        s_AuxLightPosition[i].x = pAuxLight->position.x;
        s_AuxLightPosition[i].y = pAuxLight->position.y;
        s_AuxLightPosition[i].z = pAuxLight->position.z;
        s_AuxLightPosition[i].w = pAuxLight->range;
        /* ライトのカラー */
        s_AuxLightDiffuse[i] = pAuxLight->color;
        /* ライトの方向 */
        s_AuxLightSpotDirection[i] = pAuxLight->direction;
        /* スポットライトの外側の角度 */
        s_AuxLightSpotCutoff[i].x = pAuxLight->outerAngle;
        /* スポットライトの内側の角度 */
        s_AuxLightSpotCutoff[i].y = pAuxLight->innerAngle;
        /* スポットライトの外側の角度をコサイン値に変換 */
        s_AuxLightSpotCutoff[i].z = gsCos(pAuxLight->outerAngle);
        /* スポットライトの内側の角度（Exponentを利用）をコサイン値に変換 */
        s_AuxLightSpotCutoff[i].w = gsCos(pAuxLight->innerAngle);
    }
}

/*=============================================================================
*
* Purpose : 補助ライトのアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsUnbindAuxLight
(
    void
)
{
    /* デフォルトに戻す */
    s_BindAuxLight = 0;

    /* 補助ライト数の初期化 */
    s_AuxLightCount = 0;
}

/*=============================================================================
*
* Purpose : アクティブになる補助ライトの最大数を設定．(最大16個まで）
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetActiveAuxLightMax
(
    GSuint      activeAuxLightMax       /* アクティブにする補助ライトの最大数 */
)
{
    s_ActiveAuxLightMax = CLAMP(activeAuxLightMax, 0, GS_ACTIVE_AUX_LIGHT_MAX);
}

/*=============================================================================
*
* Purpose : 補助ライトをシェーダーに設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxLightShaderParam
(
    void
)
{
    /* 補助ライトの設定 */
    gsSetShaderParam1i("gs_AuxLightCount", s_AuxLightCount);
    if (s_AuxLightCount > 0) {
        gsSetShaderParamArray4f("gs_AuxLightDiffuse", s_AuxLightCount, s_AuxLightDiffuse);
        gsSetShaderParamArray4f("gs_AuxLightPosition", s_AuxLightCount, s_AuxLightPosition);
        gsSetShaderParamArray3f("gs_AuxLightSpotDirection", s_AuxLightCount, s_AuxLightSpotDirection);
        gsSetShaderParamArray4f("gs_AuxLightSpotCutoff", s_AuxLightCount, s_AuxLightSpotCutoff);
    }
}

/*=============================================================================
*
* Purpose : 補助ライト数の取得．
*
* Return  : 補助ライト数を返す．
*
*============================================================================*/
extern GSuint
gsGetNumAuxLights
(
    GSuint      id			        /* 補助ライトID          */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return 0;
    }
    return pAuxLightArray->numAuxLights;
}

/*=============================================================================
*
* Purpose : 補助ライトのタイプを取得．
*
* Return  : 補助ライトのタイプを返す．
*
*============================================================================*/
extern GSenum
gsGetAuxLightType
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no                  /* ライトNO              */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return  0;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return  0;
    }
    return pAuxLightArray->pAuxLights[no].type;
}

/*=============================================================================
*
* Purpose : 補助ライトのカラーを取得．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetAuxLightColor
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    GScolor*    pLightColor         /*-> ライトのカラー      */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    *pLightColor = pAuxLightArray->pAuxLights[no].color;
}

/*=============================================================================
*
* Purpose : 補助ライトの座標を取得．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetAuxLightPosition
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    GSvector3*  pLightPosition      /*-> ライトの座標        */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    *pLightPosition = pAuxLightArray->pAuxLights[no].position;
}

/*=============================================================================
*
* Purpose : 補助ライトの影響範囲を取得．
*
* Return  : 影響範囲を返す．
*
*============================================================================*/
extern GSfloat
gsGetAuxLightRange
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no                  /* ライトNO              */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return  0.0f;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return  0.0f;
    }
    return pAuxLightArray->pAuxLights[no].range;
}

/*=============================================================================
*
* Purpose : 補助ライトの視錐台カリング用範囲を取得．
*
* Return  : カリング用範囲を返す．
*
*============================================================================*/
extern GSfloat
gsGetAuxLightCullingRange
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no                  /* ライトNO              */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return  0.0f;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return  0.0f;
    }
    return pAuxLightArray->pAuxLights[no].culling;
}

/*=============================================================================
*
* Purpose : 補助スポットライトの方向を取得．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsGetAuxSpotLightDirection
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    GSvector3*  pLightDirection     /*-> ライトの方向        */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    *pLightDirection = pAuxLightArray->pAuxLights[no].direction;
}

/*=============================================================================
*
* Purpose : 補助スポットライトの外側の角度の取得．
*
* Return  : 外側の角度を返す．
*
*============================================================================*/
extern GSfloat
gsGetAuxSpotLightCutoff
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no                  /* ライトNO              */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return 180.0f;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return 180.0f;
    }
    return pAuxLightArray->pAuxLights[no].outerAngle;
}

/*=============================================================================
*
* Purpose : 補助スポットライトの内側の角度の取得．
*
* Return  : 内側の角度を返す．
*
*============================================================================*/
extern GSfloat
gsGetAuxSpotLightInnerCutoff
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no                  /* ライトNO              */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return 180.0f;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return 180.0f;
    }
    return pAuxLightArray->pAuxLights[no].innerAngle;
}

/*=============================================================================
*
* Purpose : アクティブになる補助ライトの最大数を取得．
*
* Return  : なし．
*
*============================================================================*/
extern GLuint
gsGetActiveAuxLightMax
(
    void
) 
{
    return s_ActiveAuxLightMax;
}

/*=============================================================================
*
* Purpose : 補助ライトのタイプを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxLightType
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    GSenum      type                /* ライトタイプ          */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].type = type;
}

/*=============================================================================
*
* Purpose : 補助ライトのカラーを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxLightColor
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    const GScolor* pLightColor      /* ライトのカラー        */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].color = *pLightColor;
}

/*=============================================================================
*
* Purpose : 補助ライトの座標を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxLightPosition
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    const GSvector3* pLightPosition /*-> ライトの座標        */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].position = *pLightPosition;
}

/*=============================================================================
*
* Purpose : 補助ライトの影響範囲を設定
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxLightRange
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    GSfloat     range               /* ライトの影響範囲      */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].range = range;
}

/*=============================================================================
*
* Purpose : 補助ライトの視錐台カリング用範囲を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxLightCullingRange
(
    GSuint      id,			        /* 補助ライトID            */
    GSuint      no,                 /* ライトNO                */
    GSfloat     range               /* カリング用範囲          */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].culling = range;
}

/*=============================================================================
*
* Purpose : 補助ライトの方向を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxSpotLightDirection
(
    GSuint      id,			            /* 補助ライトID          */
    GSuint      no,                     /* ライトNO              */
    const GSvector3* pLightDirection    /* ライトの方向          */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].direction = *pLightDirection;
}

/*=============================================================================
*
* Purpose : 補助スポットライトの外側の角度を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxSpotLightCutoff
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    GSfloat     angle               /* 補助スポットライトの外側の角度  */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].outerAngle = angle;
}

/*=============================================================================
*
* Purpose : 補助スポットライトの内側の角度を設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetAuxSpotLightInnerCutoff
(
    GSuint      id,			        /* 補助ライトID          */
    GSuint      no,                 /* ライトNO              */
    GSfloat     angle               /* 補助スポットライトの内側の角度  */
)
{
    GSauxLightArray* pAuxLightArray;
    /* バインド中の補助ライトを取得*/
    pAuxLightArray = s_pAuxLightArrays[id];
    /* 補助ライトが読み込まれてなければ終了 */
    if (pAuxLightArray == NULL)
    {
        return;
    }
    if (no >= pAuxLightArray->numAuxLights)
    {
        return;
    }
    pAuxLightArray->pAuxLights[no].innerAngle = angle;
}

/********** End of File ******************************************************/
