#include "ui.h"
#include <GSgraphics_util.h>
#include <GSinput.h>
#include <GSspritefont.h>
#include <GStext.h>
#include <windows.h>

#include <string>
#include <vector>
#include <cstddef>

#define UI_FONT "MS Gothic"

static std::string Ui_ToSystemEncoding(const char* utf8Text)
{
	if (utf8Text == NULL || utf8Text[0] == '\0')
	{
		return std::string();
	}

	const int wideLength = MultiByteToWideChar(CP_UTF8, 0, utf8Text, -1, NULL, 0);
	if (wideLength <= 0)
	{
		return std::string(utf8Text);
	}

	std::vector<wchar_t> wideText(static_cast<std::size_t>(wideLength));
	MultiByteToWideChar(CP_UTF8, 0, utf8Text, -1, wideText.data(), wideLength);

	const int encodedLength = WideCharToMultiByte(CP_ACP, 0, wideText.data(), -1, NULL, 0, NULL, NULL);
	if (encodedLength <= 0)
	{
		return std::string(utf8Text);
	}

	std::vector<char> encodedText(static_cast<std::size_t>(encodedLength));
	WideCharToMultiByte(CP_ACP, 0, wideText.data(), -1, encodedText.data(), encodedLength, NULL, NULL);
	return std::string(encodedText.data());
}

void Ui_Rect(float x, float y, float width, float height, const GScolor* color)
{
	GSrect rect = { x, y, x + width, y + height };
	gsDrawRectangle2D(&rect, color);
}

void Ui_Text(float x, float y, int size, const char* text, const GScolor* color)
{
	GSvector2 position = { x, y };
	const std::string systemText = Ui_ToSystemEncoding(text);
	gsSetSpriteFontStyle(GS_FONT_BOLD, size, UI_FONT);
	gsSetSpriteFontColor(color);
	gsDrawSpriteFont(&position, "%s", systemText.c_str());
}

void Ui_CenterText(float centerX, float y, int size, const char* text, const GScolor* color)
{
	GSvector2 textSize;
	const std::string systemText = Ui_ToSystemEncoding(text);
	gsSetSpriteFontStyle(GS_FONT_BOLD, size, UI_FONT);
	gsGetSpriteFontSize(systemText.c_str(), &textSize);
	Ui_Text(centerX - textSize.x / 2.0f, y, size, text, color);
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
