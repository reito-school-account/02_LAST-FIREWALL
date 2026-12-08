/******************************************************************************
* File Name : GSspritefont.c                     Ver : 1.00  Date : 2025-05-26
*
* Description :
*
*       スプライトフォント ヘッダファイル．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include "GSspritefont.h"
#include <gslib.h>
#include <stddef.h>
#include <stdio.h>
#include "GSshader.h"

/****** 関数プロトタイプ宣言 *************************************************/

static HBITMAP CreateBitmapFromString(HFONT, const char*, BYTE**, PSIZEL);
static void DrawSpriteFont(HFONT, const GSvector2*, const GScolor*, const char*);

/****** 変数宣言 *************************************************************/

/* スプライトフォント用のシェーダー */
static GSshaderProgram* s_SpriteFontShader = NULL;

/* シェーダーパラメータのロケーション */
static GLint s_ShaderPosition    = 0;
static GLint s_ShaderTextureSize = 0;
static GLint s_ShaderScreenSize  = 0;
static GLint s_ShaderColor       = 0;
static GLint s_ShaderTexture     = 0;

/* スプライトフォント用の頂点シェーダー */
static GLuint s_SpriteFontVertexBuffer = 0;

/* 現在のフォント用のハンドル */
static HFONT s_FontHandle = 0;

/* 現在のフォントのカラー */
static GScolor s_FontColor = { 1.0f, 1.0f, 1.0f, 1.0f };

/*=============================================================================
*
* Purpose : スプライトフォントの初期化．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsInitSpriteFont
(
	void
)
{
	/* 頂点シェーダー */
	static const char* VertexShader =
		"#version 330\n"
		"layout(location = 0) in vec4 in_Position;\n"
		"out vec2 v_TexCoord;\n"
		"uniform vec2 u_Position;\n"
		"uniform vec2 u_TextureSize;\n"
		"uniform vec2 u_ScreenSize;\n"
		"void main(void) {\n"
		"   vec2 position = in_Position.xy;\n"
		"	position *= u_TextureSize;\n"
		"	position += u_Position;\n"
		"	position = position * vec2(2.0 / u_ScreenSize.x, -2.0 / u_ScreenSize.y) + vec2(-1.0, 1.0);\n"
		"	gl_Position = vec4(position.x, position.y, 0.0, 1.0);\n"
		"	v_TexCoord = in_Position.xy * u_TextureSize;\n"
		"}\n";

	/* フラグメントシェーダー */
	static const char* FragmentShader =
		"#version 330\n"
		"in vec2 v_TexCoord;\n"
		"out vec4 out_FragColor;\n"
		"uniform vec4 u_Color;\n"
		"uniform sampler2DRect u_Texture;\n"
		"void main(void) {\n"
		"	vec4 col = texture(u_Texture, v_TexCoord);\n"
		"	float a = col.r;\n"
		"	float c = step(0.0, col.r);\n"
		"	out_FragColor = vec4(c, c, c, a) * u_Color;\n"
		"}\n";
	/* 頂点データ（頂点座標とテクスチャ座標で兼用する）*/
	static const float Vertices[] = {
		0.0f, 0.0f,  // 左上
		0.0f, 1.0f,  // 左下
		1.0f, 0.0f,  // 右上
		1.0f, 1.0f   // 右下
	};
	/* フォントのデフォルトカラー */
	static const GScolor defaultFontColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	/* 既に初期化されている場合は終了させる */
	gsFinishSpriteFont();

	/* シェーダープログラムの生成 */
	s_SpriteFontShader = gsShaderProgramNew();
	/* シェーダーのコンパイル */
	gsShaderProgramCompleShaderFromString(s_SpriteFontShader, GL_VERTEX_SHADER, VertexShader);
	gsShaderProgramCompleShaderFromString(s_SpriteFontShader, GL_FRAGMENT_SHADER, FragmentShader);
	/* シェーダーのリンク */
	gsShaderProgramLinkShader(s_SpriteFontShader);

	/* シェーダーパラメータのロケーションを取得 */
	gsShaderProgramBegin(s_SpriteFontShader);
	s_ShaderPosition    = gsShaderProgramUniform(s_SpriteFontShader, "u_Position");
	s_ShaderTextureSize = gsShaderProgramUniform(s_SpriteFontShader, "u_TextureSize");
	s_ShaderScreenSize  = gsShaderProgramUniform(s_SpriteFontShader, "u_ScreenSize");
	s_ShaderColor       = gsShaderProgramUniform(s_SpriteFontShader, "u_Color");
	s_ShaderTexture     = gsShaderProgramUniform(s_SpriteFontShader, "u_Texture");
	/* シェーダープログラムの終了 */
	gsShaderProgramEnd(s_SpriteFontShader);

	/* 頂点バッファの作成 */
	glGenBuffers(1, &s_SpriteFontVertexBuffer);
	glBindBuffer(GL_ARRAY_BUFFER, s_SpriteFontVertexBuffer);
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vertices), Vertices, GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	/* デフォルトの文字フォントのスタイルを設定 */
	gsSetSpriteFontStyle(GS_FONT_NORMAL, 10, "ＭＳ ゴシック");

	/* デフォルトのフォントカラーを設定 */
	gsSetSpriteFontColor(&defaultFontColor);
}

/*=============================================================================
*
* Purpose : スプライトフォントの終了処理．
*
* Return  : なし
*
*============================================================================*/
extern void
gsFinishSpriteFont
(
	void
)
{
	/* シェーダーの削除 */
	if (s_SpriteFontShader != NULL) {
		gsShaderProgramDelete(s_SpriteFontShader);
		s_SpriteFontShader = NULL;
	}
	/* 頂点バッファの削除 */
	if (s_SpriteFontVertexBuffer != 0) {
		glDeleteBuffers(1, &s_SpriteFontVertexBuffer);
		s_SpriteFontVertexBuffer = 0;
	}
	/* フォントの削除 */
	if (s_FontHandle != 0) {
		DeleteObject(s_FontHandle);
	}
}

/*=============================================================================
*
* Purpose : スプライトフォントの描画．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsDrawSpriteFont
(
	const GSvector2*	pPosition,	/* 表示位置						*/
	const char*			pString,	/* 文字列						*/
	...								/* オプションの引数				*/
)
{
	char		String[512];		/* 表示文字列バッファ			*/
	GSvector2	Position = { 0.0f, 0.0f };
	va_list		ArgList;

	/* 可変長引数の使用開始 */
	va_start(ArgList, pString);

	/* 文字列のフォーマット変換を行う */
	vsprintf(String, pString, ArgList);

	/* 可変数引数の使用終了 */
	va_end(ArgList);

	if (pPosition != NULL)
	{
		Position = *pPosition;
	}

	/* スプライトフォント用の描画 */
	DrawSpriteFont(s_FontHandle, &Position, &s_FontColor, String);
}

/*=============================================================================
*
* Purpose : スプライトフォント用のカラーを設定する．
*
* Return  : なし
*
*============================================================================*/
extern void
gsSetSpriteFontColor
(
	const GScolor* pColor				/* フォントカラー			*/
)
{
	if (pColor != NULL) 
	{ 
		s_FontColor = *pColor;
	}
}

/*=============================================================================
*
* Purpose : スプライトフォント用のスタイルを設定する．
*
* Return  : なし
*
*============================================================================*/
extern void
gsSetSpriteFontStyle
(
	GSuint			FontCode,			/* フォントコード			*/
	GSuint			FontPoint,			/* フォントのポイント数		*/
	const char*		pFontName			/* フォント名				*/
)
{
	gsSetSpriteFontStyleEx(FontCode, FontPoint, pFontName, SHIFTJIS_CHARSET);
}

/*=============================================================================
*
* Purpose : スプライトフォント用のスタイルを設定する．
*
* Return  : なし
*
*============================================================================*/
extern void
gsSetSpriteFontStyleEx
(
	GSuint			FontCode,			/* フォントコード			*/
	GSuint			FontPoint,			/* フォントのポイント数		*/
	const char*		pFontName,			/* フォント名				*/
	GSuint			CharSet				/* 文字セット               */
)
{
	DWORD		Bold;
	BOOL		bItalic;
	BOOL		bUline;
	BOOL		bSout;

	/* 現在のフォントハンドルを削除 */
	if (s_FontHandle != 0)
	{
		DeleteObject(s_FontHandle);
	}
	/* フォントの属性を設定する */
	Bold    = ((FontCode & GS_FONT_BOLD)      != 0) ? FW_BOLD : FW_NORMAL;
	bItalic = ((FontCode & GS_FONT_ITALIC)    != 0) ? TRUE : FALSE;
	bUline  = ((FontCode & GS_FONT_UNDERLINE) != 0) ? TRUE : FALSE;
	bSout   = ((FontCode & GS_FONT_STRIKEOUT) != 0) ? TRUE : FALSE;

	/* フォントを作成する */
	s_FontHandle = CreateFont
	(
		FontPoint, 0, 0, 0,
		Bold, bItalic, bUline, bSout,
		CharSet,
		OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS,
		ANTIALIASED_QUALITY,
		DEFAULT_PITCH,
		pFontName
	);
}

/*=============================================================================
*
* Purpose : スプライトフォント用の画像サイズを取得する．
*
* Return  : なし
*
*============================================================================*/
extern void
gsGetSpriteFontSize
(
	const char* pString,		/* 表示する文字列					*/
	GSvector2*  pSize			/*-> 文字列全体が使用する画像サイズ	*/
)
{
	HDC				hDC;
	HFONT			hFontOld;
	int				len;
	SIZEL			size;

	/* 文字列の長さを求める */
	if (pString == NULL || (len = lstrlen(pString)) == 0)
	{
		/* 文字列の長さが0の場合はサイズ(0, 0)を返す */
		pSize->x = 0.0;
		pSize->y = 0.0;
		return;
	}
	/* デバイスコンテキストを取得 */
	hDC = wglGetCurrentDC();
	/* 現在のデバイスコンテキストのフォントハンドラを取得 */
	hFontOld = (HFONT)SelectObject(hDC, s_FontHandle);
	/* ビットマップ文字列のサイズを取得する */
	GetTextExtentPoint32(hDC, pString, len, &size);
	/* フォントハンドラを復帰する */
	SelectObject(hDC, hFontOld);
	/* 文字列が使用する画像サイズを返す */
	pSize->x = (GSfloat)size.cx;
	pSize->y = (GSfloat)size.cy;
}

/*-----------------------------------------------------------------------------
*
* Purpose : 文字フォント用ビットマップの作成．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static HBITMAP
CreateBitmapFromString
(
	HFONT			hFont,			/* フォント							*/
	const char*		pString,		/* 文字列							*/
	BYTE**			ppBitmap,		/*-> 文字列用ビットマップ			*/
	PSIZEL			pBitmapSize		/*-> 文字列用ビットマップのサイズ	*/
)
{
	HDC				hDC;
	HBITMAP			hbmp;
	HFONT			hFontOld;
	HBITMAP			hPrevBmp;
	HFONT			hPrevFont;
	HDC				hMemDC;
	int				len;
	BITMAPINFO		bmpInfo;
	void* pBitmap;

	/* 文字列の長さを求める */
	if ((len = lstrlen(pString)) == 0)
	{
		return	GS_FALSE;
	}

	/* デバイスコンテキストを取得 */
	hDC = wglGetCurrentDC();

	/* 現在のデバイスコンテキストのフォントハンドラを取得 */
	hFontOld = (HFONT)SelectObject(hDC, hFont);

	/* ビットマップ文字列のサイズを取得する */
	GetTextExtentPoint32(hDC, pString, len, pBitmapSize);

	/* ビットマップを作成する */
	bmpInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmpInfo.bmiHeader.biWidth = pBitmapSize->cx;
	bmpInfo.bmiHeader.biHeight = -pBitmapSize->cy;
	bmpInfo.bmiHeader.biPlanes = 1;
	bmpInfo.bmiHeader.biBitCount = 32;
	bmpInfo.bmiHeader.biCompression = BI_RGB;
	hbmp = CreateDIBSection(hDC, &bmpInfo, DIB_RGB_COLORS, &pBitmap, NULL, 0);

	/* ビットマップが作成できたか？ */
	if (hbmp == 0)
	{
		/* フォントハンドラを復帰する */
		SelectObject(hDC, hFontOld);

		return 0;
	}

	/* メモリデバイスコンテキストを作成する */
	if ((hMemDC = CreateCompatibleDC(hDC)) == 0)
	{
		/* フォントハンドラを復帰する */
		SelectObject(hDC, hFontOld);

		/* ビットマップを解放する */
		DeleteObject(hbmp);

		return 0;
	}

	/* 現在のメモリデバイスコンテストのビットマップハンドラを取得 */
	hPrevBmp = (HBITMAP)SelectObject(hMemDC, hbmp);

	/* 文字列の背景色を黒に設定 */
	SetBkColor(hMemDC, RGB(0, 0, 0));

	/* 背景色で塗りつぶす */
	SetBkMode(hMemDC, OPAQUE);

	/* 文字列のカラーの設定 */
	SetTextColor(hMemDC, RGB(255, 255, 255));

	/* 現在のメモリデバイスコンテストのフォントハンドラを取得 */
	hPrevFont = (HFONT)SelectObject(hMemDC, hFont);

	/* テキストを描画する */
	TextOut(hMemDC, 0, 0, pString, len);

	/* メモリデバイスコンテストのフォントハンドラを復帰 */
	SelectObject(hMemDC, hPrevFont);

	/* メモリデバイスコンテストのビットマップハンドラを復帰 */
	SelectObject(hMemDC, hPrevBmp);

	/* メモリデバイステキストを削除 */
	DeleteDC(hMemDC);

	/* フォントハンドラを復帰する */
	SelectObject(hDC, hFontOld);

	*ppBitmap = (BYTE*)pBitmap;

	return	hbmp;
}

/*-----------------------------------------------------------------------------
*
* Purpose : 文字列の描画．
*
* Return  : なし．
*
*----------------------------------------------------------------------------*/
static void
DrawSpriteFont
(
	HFONT				hFont,			/* フォント						*/
	const GSvector2*	pPosition,		/* 表示位置						*/
	const GScolor*		pColor,			/* 文字色						*/
	const char*			pString			/* 文字列						*/
)
{
	BYTE*				pBitmap;
	SIZEL				BitmapSize;
	HBITMAP				hbmp;
	GLint				viewport[4];

	/* ビットマップフォントの作成 */
	hbmp = CreateBitmapFromString(hFont, pString, &pBitmap, &BitmapSize);
	if (hbmp == 0)
	{
		return;
	}

	/* 各種レンダリングステートの退避 */
	glPushAttrib(GL_ENABLE_BIT);

	/* デプステストを無効にする */
	glDisable(GL_DEPTH_TEST);
	/* カリングを無効にする */
	glDisable(GL_CULL_FACE);

	/* バインドを解除しておく */
	glBindTexture(GL_TEXTURE_RECTANGLE, 0);
	/* テクスチャ画像はバイト単位に詰め込まれている */
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	/* テクスチャイメージの設定 */
	glTexImage2D(GL_TEXTURE_RECTANGLE,
		0, GL_RGBA, BitmapSize.cx, BitmapSize.cy, 0, GL_RGBA, GL_UNSIGNED_BYTE, pBitmap);
	/* テクスチャフィルタの設定 */
	glTexParameteri(GL_TEXTURE_RECTANGLE, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_RECTANGLE, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	/* テクスチャレクタングルを有効にする */
	glEnable(GL_TEXTURE_RECTANGLE);

	/* ビューポートの取得 */
	glGetIntegerv(GL_VIEWPORT, viewport);

	/* シェーダープログラムの開始 */
	gsShaderProgramBegin(s_SpriteFontShader);

	/* 表示座標の設定 */
	glUniform2f(s_ShaderPosition, pPosition->x, pPosition->y);
	/* テクスチャサイズサイズの設定 */
	glUniform2f(s_ShaderTextureSize, BitmapSize.cx, BitmapSize.cy);
	/* スクリーンサイズの設定 */
	glUniform2f(s_ShaderScreenSize, viewport[2], viewport[3]);
	/* カラーの設定 */
	glUniform4f(s_ShaderColor, pColor->r, pColor->g, pColor->b, pColor->a);
	/* テクスチャの設定 */
	glUniform1i(s_ShaderTexture, 0);

	/* フォント用ポリゴン描画 */
	glBindBuffer(GL_ARRAY_BUFFER, s_SpriteFontVertexBuffer);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
	glEnableVertexAttribArray(0);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glDisableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	/* シェーダープログラムの終了 */
	gsShaderProgramEnd(s_SpriteFontShader);

	/* ビットマップを削除する */
	DeleteObject(hbmp);

	/* 各種レンダリングステートの復帰 */
	glPopAttrib();
}

/********** End of File ******************************************************/
