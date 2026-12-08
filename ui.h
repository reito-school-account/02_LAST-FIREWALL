#ifndef UI_H_
#define UI_H_

#include <gslib.h>
#include <GSinput.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

static const GScolor COLOR_WHITE = { 1.00f, 1.00f, 1.00f, 1.0f };
static const GScolor COLOR_GRAY = { 0.45f, 0.48f, 0.55f, 1.0f };
static const GScolor COLOR_CYAN = { 0.30f, 0.90f, 1.00f, 1.0f };
static const GScolor COLOR_PANEL = { 0.14f, 0.18f, 0.30f, 1.0f };
static const GScolor COLOR_SELECT = { 0.05f, 0.45f, 0.65f, 1.0f };

void Ui_Rect(float x, float y, float width, float height, const GScolor* color);
void Ui_Text(float x, float y, int size, const char* text, const GScolor* color);
void Ui_CenterText(float centerX, float y, int size, const char* text, const GScolor* color);
void Ui_CenterTextWithFont(float centerX, float y, int size, const char* text, const GScolor* color, const char* fontName);
void Ui_Button(float y, const char* text, int selected);
void Ui_Guide(const char* text);

int Ui_MoveCursor(int cursor, int count, GKEYCODE prevKey, GKEYCODE nextKey);
int Ui_IsDecide(void);
int Ui_IsBack(void);

#endif
