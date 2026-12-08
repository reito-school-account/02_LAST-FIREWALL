#include "ui.h"
#include <GSgraphics_util.h>
#include <GSinput.h>
#include <GSspritefont.h>
#define UI_FONT "MS Gothic"

static void Ui_DrawTextAt(float x, float y, int size, const char* text,
	const GScolor* color, const char* fontName)
{
	GSvector2 position = { x, y };
	gsSetSpriteFontStyle(GS_FONT_BOLD, (GSuint)size, fontName);
	gsSetSpriteFontColor(color);
	gsDrawSpriteFont(&position, "%s", text);
}

void Ui_Rect(float x, float y, float width, float height, const GScolor* color)
{
	GSrect rect = { x, y, x + width, y + height };
	gsDrawRectangle2D(&rect, color);
}

void Ui_Text(float x, float y, int size, const char* text, const GScolor* color)
{
	Ui_DrawTextAt(x, y, size, text, color, UI_FONT);
}

void Ui_CenterText(float centerX, float y, int size, const char* text, const GScolor* color)
{
	Ui_CenterTextWithFont(centerX, y, size, text, color, UI_FONT);
}

void Ui_CenterTextWithFont(float centerX, float y, int size, const char* text, const GScolor* color, const char* fontName)
{
	if (fontName == NULL || fontName[0] == '\0')
	{
		fontName = UI_FONT;
	}

	GSvector2 textSize;
	gsSetSpriteFontStyle(GS_FONT_BOLD, size, fontName);
	gsGetSpriteFontSize(text, &textSize);
	Ui_DrawTextAt(centerX - textSize.x / 2.0f, y, size, text, color, fontName);
}

void Ui_Button(float y, const char* text, int selected)
{
	const float width = 480.0f;
	const float height = 60.0f;
	const float x = (SCREEN_WIDTH - width) / 2.0f;
	Ui_Rect(x, y, width, height, selected ? &COLOR_SELECT : &COLOR_PANEL);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, y + 16.0f, 28, text, &COLOR_WHITE);
}

void Ui_Guide(const char* text)
{
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 660.0f, 22, text, &COLOR_GRAY);
}

int Ui_MoveCursor(int cursor, int count, GKEYCODE prevKey, GKEYCODE nextKey)
{
	if (gsGetKeyTrigger(prevKey))
	{
		cursor--;
	}
	if (gsGetKeyTrigger(nextKey))
	{
		cursor++;
	}
	return (cursor + count) % count;
}

int Ui_IsDecide(void)
{
	return gsGetKeyTrigger(GKEY_RETURN) || gsGetKeyTrigger(GKEY_SPACE);
}

int Ui_IsBack(void)
{
	return gsGetKeyTrigger(GKEY_ESCAPE) != FALSE;
}
