#ifndef UI_H_
#define UI_H_

#include <gslib.h>
#include <GSinput.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

//よく使う色（赤、緑、青、不透明度）
static const GScolor COLOR_WHITE = { 1.00f, 1.00f, 1.00f, 1.0f };
static const GScolor COLOR_GRAY = { 0.45f, 0.48f, 0.55f, 1.0f };
static const GScolor COLOR_CYAN = { 0.30f, 0.90f, 1.00f, 1.0f };
static const GScolor COLOR_PANEL = { 0.14f, 0.18f, 0.30f, 1.0f };
static const GScolor COLOR_SELECT = { 0.05f, 0.45f, 0.65f, 1.0f };

//四角を描く。(x, y) は左上。
void Ui_Rect(float x, float y, float width, float height, const GScolor* color);
//文字を描く。(x, y) は左上。
void Ui_Text(float x, float y, int size, const char* text, const GScolor* color);
//centerX を中心にして文字を描く。
void Ui_CenterText(float centerX, float y, int size, const char* text, const GScolor* color);
//画面中央の横長ボタンを描く。
void Ui_Button(float y, const char* text, int selected);
//画面下の操作説明を描く。
void Ui_Guide(const char* text);

//prevKey と nextKey でカーソルを動かす。端まで行くと反対側へ回る。
int Ui_MoveCursor(int cursor, int count, GKEYCODE prevKey, GKEYCODE nextKey);
//決定キー（Enter かスペース）が押された瞬間なら1
int Ui_IsDecide(void);
//戻るキー（ESC）が押された瞬間なら1
int Ui_IsBack(void);

#endif
