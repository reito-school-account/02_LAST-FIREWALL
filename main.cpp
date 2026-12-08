#include <stdlib.h>
#include <GL/glut.h>
#include <gslib.h>
#include <GSgraphics.h>
#include <GSinput.h>
#include <GSframetimer.h>
#include "scene.h"
#include "ui.h"

static GameData gameData;
static int gslibInitialized = 0;

//描画関数
static void Display(void)
{
	glClearColor(0.04f, 0.06f, 0.12f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	Scene_Draw(&gameData);
	glutSwapBuffers();
}

//終了処理は一度だけ行う。
static void Shutdown(void)
{
	if (!gslibInitialized)
	{
		return;
	}

	gslibInitialized = 0;
	gsFinishInput();
	gsFinishGraphics();
}

//更新関数
static void Update(void)
{
	//入力と経過時間を更新する。
	gsReadInput();
	gsFrameTimerUpdate();

	Scene_Update(&gameData);
	if (gameData.scene == SCENE_QUIT)
	{
		Shutdown();
		exit(0);
	}

	glutPostRedisplay();
	gsFrameTimerWait();
}

//ウィンドウを大きくしても、1280x720の画面を中央に表示する。
static void Resize(int width, int height)
{
	glViewport((width - SCREEN_WIDTH) / 2, (height - SCREEN_HEIGHT) / 2,
		SCREEN_WIDTH, SCREEN_HEIGHT);
}

//ウィンドウが非アクティブな間は入力を受け付けない。
static void Activate(int active)
{
	gsActivateInput(active != 0);
}

//エントリーポイント
int main(void)
{
	int argc = 1;
	char appName[] = "LastFirewall.exe";
	char* argv[] = { appName, 0 };
	char windowTitle[] = "LAST FIREWALL";

	//ウィンドウを作る。
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
	glutInitWindowSize(SCREEN_WIDTH, SCREEN_HEIGHT);
	glutCreateWindow(windowTitle);

	gsInitGraphics();
	if (gsInitInput((HWND)_glutGetHWND()) == FALSE)
	{
		gsFinishGraphics();
		return 1;
	}

	gslibInitialized = 1;
	gsFrameTimerSetFPS(60.0);
	gsFrameTimerSetWaitTime(1.0);
	gsFrameTimerReset();
	Scene_Initialize(&gameData);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//イベントに処理を登録する。
	glutDisplayFunc(Display);
	glutIdleFunc(Update);
	glutReshapeFunc(Resize);
	_glutDestroyFunc(Shutdown);
	_glutActivateFunc(Activate);
	glutMainLoop();

	Shutdown();
	return 0;
}
