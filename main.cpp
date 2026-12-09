#include <stdlib.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <GL/glut.h>
#include <gslib.h>
#include <GSgraphics.h>
#include <GSinput.h>
#include <GSframetimer.h>
#include "scene.h"
#include "GamePlay.h"
#include "ui.h"
#include "Log.h"
#include "font.h"
#include "HWID.h"
#include "MenuBgm.h"

static GameData gameData;
static int gslibInitialized = 0;
static constexpr double GAME_FPS = 60.0;
static int clientWidth = SCREEN_WIDTH;
static int clientHeight = SCREEN_HEIGHT;

static BgmTrack BgmForScene(SceneId scene)
{
	switch (scene)
	{
	case SCENE_TITLE:
	case SCENE_LOBBY:
		return BgmTrack::MenuLobby;
	case SCENE_STAGE_SELECT:
		return BgmTrack::StageSelect;
	default:
		return BgmTrack::None;
	}
}

//ウィンドウを画面中央に配置する
static void CenterWindow(HWND window)
{
	RECT rect;
	if (window == NULL || GetWindowRect(window, &rect) == 0)
	{
		Log_Error("Could not read the game window bounds.");
		return;
	}

	const int windowWidth = rect.right - rect.left;
	const int windowHeight = rect.bottom - rect.top;
	const int screenWidth = GetSystemMetrics(SM_CXSCREEN);
	const int screenHeight = GetSystemMetrics(SM_CYSCREEN);
	const int x = (screenWidth - windowWidth) / 2;
	const int y = (screenHeight - windowHeight) / 2;

	if (SetWindowPos(window, NULL, x, y, 0, 0,
		SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE) == 0)
	{
		Log_Error("Could not center the game window (error %lu).", GetLastError());
		return;
	}

	Log_Info("Game window centered at (%d, %d), size %d x %d.",
		x, y, windowWidth, windowHeight);
}

// ウィンドウのクライアント領域のサイズ
static void Display(void)
{
	if (gameData.scene == SCENE_GAME_PLAY || gameData.scene == SCENE_STAGE_SELECT)
	{
		glViewport(0, 0, clientWidth, clientHeight);
	}
	else
	{
		glViewport((clientWidth - SCREEN_WIDTH) / 2, (clientHeight - SCREEN_HEIGHT) / 2,
			SCREEN_WIDTH, SCREEN_HEIGHT);
	}
	glClearColor(0.04f, 0.06f, 0.12f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	Scene_Draw(&gameData, clientWidth, clientHeight);
	glutSwapBuffers();
}

// ウィンドウのクライアント領域のサイズ
static void Shutdown(void)
{
	if (!gslibInitialized)
	{
		return;
	}

	Log_Info("Shutting down GSLib.");
	gslibInitialized = 0;
	MenuBgm_Shutdown();
	gsFinishInput();
	gsFinishGraphics();
	Font_Shutdown();
}

// ウィンドウのクライアント領域のサイズ
static void Update(void)
{
	gsReadInput();
	gsFrameTimerUpdate();

	const float deltaSeconds = static_cast<float>(gsFrameTimerGetTime() / GAME_FPS);
	Scene_Update(&gameData, deltaSeconds);
	MenuBgm_Update(BgmForScene(gameData.scene), deltaSeconds);
	if (gameData.scene == SCENE_QUIT)
	{
		Log_Info("Quit requested.");
		Shutdown();
		exit(0);
	}

	glutPostRedisplay();
	gsFrameTimerWait();
}

// ウィンドウのクライアント領域のサイズ
static void Resize(int width, int height)
{
	if (width <= 0 || height <= 0) return;
	clientWidth = width;
	clientHeight = height;
	GamePlay_Resize(width, height);
}

// ウィンドウのクライアント領域のサイズ
static void Activate(int active)
{
	gsActivateInput(active != 0);
}

// ウィンドウのクライアント領域のサイズ
int main(void)
{
	int argc = 1;
	char appName[] = "LastFirewall.exe";
	char* argv[] = { appName, 0 };
	char windowTitle[] = "LAST FIREWALL";
	char hardwareId[HWID_HEX_LENGTH + 1];
	Log_Initialize();
	if (HWID_Get(hardwareId, sizeof(hardwareId)))
	{
		Log_Info("HWID: %s", hardwareId);
	}
	else
	{
		Log_Error("HWID: retrieval failed.");
	}
	Log_Info("Starting Last Firewall.");

	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
	glutInitWindowSize(SCREEN_WIDTH, SCREEN_HEIGHT);
	glutCreateWindow(windowTitle);
	CenterWindow((HWND)_glutGetHWND());

	gsInitGraphics();
	if (gsInitInput((HWND)_glutGetHWND()) == FALSE)
	{
		Log_Error("GSLib input initialization failed.");
		gsFinishGraphics();
		return 1;
	}

	gslibInitialized = 1;
	Font_Initialize();
	gsFrameTimerSetFPS(GAME_FPS);
	gsFrameTimerSetWaitTime(1.0);
	gsFrameTimerReset();
	Scene_Initialize(&gameData);
	Log_Info("Initialization complete; entering the title scene.");

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glutDisplayFunc(Display);
	glutIdleFunc(Update);
	glutReshapeFunc(Resize);
	_glutDestroyFunc(Shutdown);
	_glutActivateFunc(Activate);
	glutMainLoop();

	Shutdown();
	return 0;
}
