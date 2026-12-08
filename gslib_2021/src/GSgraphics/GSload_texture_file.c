/******************************************************************************
* File Name : GSload_texture_file.c              Ver : 1.00  Date : 2016-03-17
*
* Description :
*
*       画像ファイルからテクスチャを作成する．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include "GSload_texture_file.h"
#include "GSload_png.h"
#include "GSload_bmp.h"
#include "GSload_dds.h"
#include "GSload_image.h"
#include "GSfile_path.h"
#include <stdlib.h>
#include <gl/glext.h>

/****** 関数プロトタイプ宣言 *************************************************/

static GStexture* create_texture_from_bmp(const char* szFlieName);
static GStexture* create_texture_from_png(const char* szFlieName);
static GStexture* create_texture_from_dds(const char* szFlieName);
static GStexture* create_texture_from_image(const char* szFlieName);

/* RGBA32ピクセルフォーマット */
static const GSpixelFormat RGBA32 = { GL_RGBA, GL_RGBA, GL_UNSIGNED_BYTE, 4, GL_FALSE };

/* SRGBA32ピクセルフォーマット */
static const GSpixelFormat SRGBA32 = { GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, GL_FALSE };

/* テクスチャ読み込み時のフォーマット */
static GSenum s_LoadTextureColorMode = GS_LOAD_TEXTURE_DEFAULT;

/*=============================================================================
*
* Purpose : 画像ファイルからテクスチャを生成する．
*
* Return  : 生成に成功すれば真，失敗したら偽を返す．
*
*============================================================================*/
extern GStexture*
gsLoadTextureFile
(
	const char*	szFlieName		/* 読み込みファイル名			*/
)
{
	GStexture* pTexture = NULL;
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char texture_file[_MAX_PATH];
	gsSplitPath(szFlieName, drive, dir, fname, NULL);

	/* DDS -> bmp -> その他画像ファイルの優先順位で読み込みをする */

	/* DDSファイルの読み込み */
	gsMakePath(texture_file, drive, dir, fname, ".dds");
	if ((pTexture = create_texture_from_dds(texture_file)) != NULL) {
		return pTexture;
	}
	/* BMPファイルの読み込み */
	gsMakePath(texture_file, drive, dir, fname, ".bmp");
	if ((pTexture = create_texture_from_bmp(texture_file)) != NULL) {
		return pTexture;
	}
	/* 画像ファイルの読み込み */
	if ((pTexture = create_texture_from_image(szFlieName)) != NULL) {
		return pTexture;
	}
	return NULL;
}

/*=============================================================================
*
* Purpose : テクスチャの読み込み時のカラーモードを設定．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsSetLoadTextureColorMode
(
	GSenum		ColorMode			/* カラーモード (GS_LOAD_TEXTURE_DEFAULTまたはGS_LOAD_TEXTURE_SRGB) */
)
{
	s_LoadTextureColorMode = ColorMode;
}

/*=============================================================================
*
* Purpose : テクスチャの読み込み時のカラーモードを取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSenum
gsGetLoadTextureColorMode
(
	void
)
{
	return s_LoadTextureColorMode;
}

/*-----------------------------------------------------------------------------
*
* Purpose : BMPファイルからテクスチャを作成．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static GStexture*
create_texture_from_bmp
(
	const char*	szFlieName		/* 読み込みファイル名			*/
)
{
	GSuint	width;
	GSuint	height;
	const GSpixelFormat* pixelFormat;
	GSvoid*	image;
	GStexture* texture;

	/* BMPファイルの読み込み */
	if (gsLoadBmpFile(szFlieName, &width, &height, &image) == GS_FALSE)
	{
		return NULL;
	}
	if (s_LoadTextureColorMode == GS_LOAD_TEXTURE_DEFAULT) {
		pixelFormat = &RGBA32;
	} else {
		pixelFormat = &SRGBA32;
	}
	/* テクスチャの作成 */
	texture = gsTextureNew(GL_TEXTURE_2D, width, height, 1, 1, pixelFormat, image);
	/* イメージデータの解放 */
	free(image);
	return texture;
}

/*-----------------------------------------------------------------------------
*
* Purpose : PNGファイルからテクスチャを作成．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static GStexture*
create_texture_from_png
(
	const char*	szFlieName		/* 読み込みファイル名			*/
)
{
	GSuint  width;
	GSuint  height;
	const GSpixelFormat* pixelFormat;
	GSvoid*	image;
	GStexture* texture;

	// PNGファイルの読み込み
	if (gsLoadPngFile(szFlieName, &width, &height, &image) == GS_FALSE)
	{
		return NULL;
	}
	if (s_LoadTextureColorMode == GS_LOAD_TEXTURE_DEFAULT) {
		pixelFormat = &RGBA32;
	} else {
		pixelFormat = &SRGBA32;
	}
	// テクスチャの作成
	texture = gsTextureNew(GL_TEXTURE_2D, width, height, 1, 1, pixelFormat, image);
	// イメージデータの解放
	free(image);
	return texture;
}

/*-----------------------------------------------------------------------------
*
* Purpose : 画像ファイルからテクスチャを作成．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static GStexture*
create_texture_from_image
(
	const char* szFlieName		/* 読み込みファイル名			*/
)
{
	GSuint  width;
	GSuint  height;
	const GSpixelFormat* pixelFormat;
	GSvoid* image;
	GStexture* texture;

	/* 画像ファイルの読み込み */
	if (gsLoadImageFile(szFlieName, &width, &height, &image) == GS_FALSE)
	{
		return NULL;
	}
	if (s_LoadTextureColorMode == GS_LOAD_TEXTURE_DEFAULT) {
		pixelFormat = &RGBA32;
	}
	else {
		pixelFormat = &SRGBA32;
	}
	// テクスチャの作成
	texture = gsTextureNew(GL_TEXTURE_2D, width, height, 1, 1, pixelFormat, image);
	// イメージデータの解放
	free(image);
	return texture;
}

/*-----------------------------------------------------------------------------
*
* Purpose : DDSファイルからテクスチャを作成．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static GStexture*
create_texture_from_dds
(
	const char*	szFlieName		/* 読み込みファイル名			*/
)
{
	GLenum			type;
	GLsizei			width;
	GLsizei			height;
	GLsizei			depth;
	GLint			mipmap;
	GSpixelFormat	format;
	GLvoid*			image;
	GStexture*		texture;
	// DDSファイルの読み込み
	if (gsLoadDDSFile(szFlieName, &type, &width, &height, &depth, &mipmap, &format, &image) == GS_FALSE)
	{
		return NULL;
	}
	// イメージの作成ができない場合はリターン
	if (image == NULL)
	{
		return NULL;
	}
	if (s_LoadTextureColorMode == GS_LOAD_TEXTURE_SRGB) {
		// SRGBフォーマットに変換する
		if (format.Format == GL_RGBA8) {
			format.Format = GL_SRGB8_ALPHA8;
		} else if (format.Format == GL_COMPRESSED_RGB_S3TC_DXT1_EXT) {
			format.Format = GL_COMPRESSED_SRGB_S3TC_DXT1_EXT;
		} else if (format.Format == GL_COMPRESSED_RGBA_S3TC_DXT3_EXT) {
			format.Format = GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT;
		} else if (format.Format == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT) {
			format.Format = GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT;
		} else if (format.Format == GL_COMPRESSED_RGBA_BPTC_UNORM_ARB) {
			format.Format = GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM_ARB;
		}
	}
	// テクスチャの作成
	texture = gsTextureNew(type, width, height, depth, mipmap, &format, image);
	// イメージデータの解放
	free(image);
	return texture;
}

/********** End of File ******************************************************/
