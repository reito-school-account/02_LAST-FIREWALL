/******************************************************************************
* File Name : GSload_image.c                     Ver : 1.00  Date : 2023-06-11
*
* Description :
*
*       画像ファイルからテクスチャを作成．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include	"GSload_image.h"
#define STB_IMAGE_IMPLEMENTATION
#include	"stb_image.h"

/*=============================================================================
*
* Purpose : 画像ファイルからテクスチャイメージを作成．
*
* Return  : 作成に成功すれば真，失敗したら偽を返す．
*
*============================================================================*/
extern GSboolean
gsLoadImageFile
(
	const char*			szFlieName,		/* 読み込みファイル名			*/
	GSuint*				width,			/* -> 幅						*/
	GSuint*				height,			/* -> 高さ						*/
	GSvoid**			image			/* -> 画像データ				*/
)
{
	unsigned char* pixels;
	int bpp;
	int imageSize;

	pixels = stbi_load(szFlieName, (int*)width, (int*)height, &bpp, STBI_rgb_alpha);
	if (pixels == NULL) {
		return GS_FALSE;
	}
	/* 画像データのサイズを求める */
	imageSize = (*width) * (*height) * STBI_rgb_alpha;

	/* イメージデータ用のメモリを確保 */
	*image = malloc(imageSize);
	/* 読み込んだイメージデータをコピー */
	memcpy(*image, pixels, imageSize);

	/* メモリ上の画像データを破棄*/
	stbi_image_free(pixels);

	/* 画像ファイルの読み込み成功 */
	return GS_TRUE;
}

/********** End of File ******************************************************/
