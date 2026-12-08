#ifndef GSLIB_GS_GAME_H_
#define GSLIB_GS_GAME_H_

#include <gslib.h>
#include <GSgpu_setting.h>
#include <GSimgui.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#define GLFW_EXPOSE_NATIVE_WGL
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <functional>
#include <string>
#include <stdexcept>
#include <thread>
#include <mutex>
#include <memory>

#pragma comment(linker, "/entry:mainCRTStartup")

namespace gslib {

// GSLIBウィンドウクラス
class Window {
private:
	// コンストラクタ
	Window() = default;
	// デストラクタ
	~Window() = default;

	// コピー禁止
	Window(const Window& other) = delete;
	Window& operator = (const Window& other) = delete;

public:
	// インスタンスの取得
	static Window& instance() {
		static Window self;
		return self;
	}
	// 初期化
	void initialize(int width, int height, const std::string& name, bool full_screen, float refresh_rate) {
		// GPUを有効にする
		gsEnableAMD();
		gsEnableNVIDIA();
		// GLFWの取得		
		if (!glfwInit()) {
			throw std::runtime_error("error glfwInit");
		}
		// ウィンドウの幅
		width_ = width;
		// ウィンドウの高さ
		height_ = height;
		// フルスクリーンかどうか？
		is_full_screen_ = full_screen;
		
#ifdef GS_GAME_USE_MULTISAMPLING
		glfwWindowHint(GLFW_SAMPLES, 4);
#endif

		// サブスレッド用の非表示Windowを作成する
		glfwWindowHint(GLFW_VISIBLE, GL_FALSE);
		multi_thread_window_ = glfwCreateWindow(width, height, "LodingThiread", nullptr, NULL);
		if (!multi_thread_window_) {
			glfwTerminate();
			throw std::runtime_error("error glfwCreateWindow");
		}

		// 表示用のWindowを作成する
		glfwWindowHint(GLFW_VISIBLE, GL_TRUE);
		glfwWindowHint(GLFW_REFRESH_RATE, refresh_rate);
		glfwWindowHint(GLFW_SRGB_CAPABLE, 1);
		monitor_ = is_full_screen_ ? glfwGetPrimaryMonitor() : NULL;
		window_ = glfwCreateWindow(width, height, name.c_str(), monitor_, multi_thread_window_);
		if (!window_) {
			glfwTerminate();
			throw std::runtime_error("error glfwCreateWindow");
		}
		// 現在のモニターを取得
		monitor_ = glfwGetWindowMonitor(window_);
		if (monitor_ == NULL) {
			monitor_ = glfwGetPrimaryMonitor();
		}
		// 現在のリフレッシュレートを保存
		const  GLFWvidmode* mode = glfwGetVideoMode(monitor_);
		refresh_rate_ = mode->refreshRate;
		glfwMakeContextCurrent(window_);
		glfwSetWindowUserPointer(window_, this);
	}
	// 終了処理
	void finalize() {
		// スレッドの終了を待つ
		if (thread_ != nullptr && thread_->joinable()) {
			thread_->join();
		}
		// ウィンドウの破棄
		glfwDestroyWindow(window_);
		glfwDestroyWindow(multi_thread_window_);
		// glfwの後始末
		glfwTerminate();
	}
	// ウィンドウを閉じたか？
	bool is_close() const {
		return glfwWindowShouldClose(window_) != 0;
	}
	// ダブルバッファの交換
	void swap_buffers() {
		glfwSwapBuffers(window_);
	}
	// イベントのポーリング
	void poll_events() {
		glfwPollEvents();
	}
	// スワップインターバルの設定
	void swapInterval(int interval) {
		glfwSwapInterval(interval);
	}
	// フォーカス時のコールバックを設定
	void register_forcus_callback(std::function<void(bool)> fn) {
		forcus_callback_ = fn;
		glfwSetWindowFocusCallback(window_, &forcus_callback);
	}
	// リサイズ時のコールバックを設定
	void registerResizeCallback(std::function<void(int, int)> fn) {
		resize_callback_ = fn;
		glfwSetWindowSizeCallback(window_, &resize_callback);
	}
	// ウィンドウハンドラの取得
	HWND get_HWND() const {
		return glfwGetWin32Window(window_);
	}
	// タイマの取得
	double get_time() const {
		return glfwGetTime();
	}
	// リフレッシュレートの取得
	double get_refresh_rate() const {
		return refresh_rate_;
	}
	// 幅の取得
	int get_width() const {
		return width_;
	}
	// 高さの取得
	int get_height() const {
		return height_;
	}
	// フルスクリーンかどうか？
	bool is_full_screen() const {
		return is_full_screen_;
	}
	// スレッドの実行
	void run_thread(std::function<void(void)> thread_callback) {
		mutex_.lock();
		thread_callback_ = thread_callback;
		mutex_.unlock();
		// 前回のスレッドが存在するか？
		if (thread_ != nullptr && thread_->joinable()) {
			// スレッドの終了を待つ
			thread_->join();
		}
		// 新しいスレッドを作成する
		thread_ = std::make_shared<std::thread>(worker_thread);
	}
	// スレッドの実行
	void run_thread(std::function<void(void*)> thread_callback, void* user) {
		run_thread([=] { thread_callback(user); });
	}
	// GLFWのウィンドウを取得
	GLFWwindow* get_glfw_window() {
		return window_;
	}

private:
	// フォーカス時のコールバック
	static void forcus_callback(GLFWwindow* window, int focused) {
		Window* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		self->forcus_callback_(focused == GL_TRUE);
	}
	// リサイズ時のコールバック
	static void resize_callback(GLFWwindow* window, int width, int height) {
		Window* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		// 幅と高さを更新
		self->width_ = width;
		self->height_ = height;
		// コールバックを設定する
		self->resize_callback_(width, height);
	}
	// ワーカースレッド
	static void worker_thread() {
		Window& self{ instance() };
		self.mutex_.lock();
		glfwMakeContextCurrent(self.multi_thread_window_);
		self.thread_callback_();
		glfwMakeContextCurrent(NULL);
		self.mutex_.unlock();
	}

private:
	// ウィンドウの幅
	int width_{ 640 };
	// ウィンドウの高さ
	int height_{ 480 };
	// フルスクリーンかどうか？
	bool is_full_screen_{ false };
	// GLFWのウィンドウ
	GLFWwindow* window_{ nullptr };
	// 現在のモニター
	GLFWmonitor* monitor_{ nullptr };
	// アクティブになった時の処理
	std::function<void(bool)> forcus_callback_;
	// サイズ変更時の処理
	std::function<void(int, int)> resize_callback_;
	// クローズ時の処理
	std::function<void(void)> close_callback_;
	// 実際のリフレッシュレート
	double refresh_rate_{ 0.0 };
	// 別スレッド用のウィンドウ
	GLFWwindow* multi_thread_window_{ nullptr };
	// マルチスレッド用ユーザーデータ
	std::function<void(void)> thread_callback_;
	// 実行中のスレッド
	std::shared_ptr<std::thread> thread_;
	// 排他制御
	std::timed_mutex mutex_;
};

// GSLIBデバイスクラス
class Device {
public:
	// コンストラクタ
	Device(int width, int height, bool fullScreen, float refreshRate) {
		// ウィンドウの初期化
		window_.initialize(width, height, "Game Window", fullScreen, refreshRate);
		// １フレームの時間を計算
		frame_time_ = 1.0f / window_.get_refresh_rate();
		// 前フレームの時間を初期化
		previos_time_ = window_.get_time();
		// ウィンドウサイズ変更
		resize(window_.get_width(), window_.get_height());
		// ウィンドウサイズ変更時の関数を設定
		window_.registerResizeCallback([=](int w, int h) { resize(w, h); });
		// ウィンドウアクティブ時の関数を設定
		window_.register_forcus_callback([=](bool flag) { activate(flag); });
		// Vsyncを有効にする
		window_.swapInterval(1);
		// OpenGLの初期化
		initilaize_OpneGL();
		// 乱数の初期化
		gsRandamize();
		// サウンドシステムの初期化
		gsInitSound(window_.get_HWND());
		// 入力デバイスシステムの初期化
		input_initialized_ = (gsInitInput(window_.get_HWND()) != FALSE);
		// グラフィックスシステムの初期化
		gsInitGraphics();
	}
	// デストラクタ
	~Device() {
		// グラフィックスシステムの終了処理
		gsFinishGraphics();
		// 入力デバイスシステムの終了処理
		gsFinishInput();
		// サウンドシステムの終了処理
		gsFinishSound();
		// ウィンドウの終了処理
		window_.finalize();
	}
	// バッファをスワップ
	void swap() {
		window_.swap_buffers();
		window_.poll_events();
		if ( input_initialized_ ) {
			gsReadInput();
		}
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		// 最低時間のウェイト
		while ((window_.get_time() - previos_time_) < frame_time_);
		delta_time_ = window_.get_time() - previos_time_;
		previos_time_ = window_.get_time();
	}
	// クローズするか？
	bool is_close() const {
		return window_.is_close();
	}
	// リフレッシュレートの取得
	double get_refresh_rate() const {
		return window_.get_refresh_rate();
	}
	// デルタタイムの取得
	double get_delta_time() const {
		return delta_time_;
	}

private:
	// OpenGLの初期化
	void initilaize_OpneGL() {
		// 面カリングの処理を有効にする
		glEnable(GL_CULL_FACE);
		glCullFace(GL_BACK);
		// デプスバッファを1.0でクリアする
		glClearDepth(1.0);
		// テプステストを有効にする
		glEnable(GL_DEPTH_TEST);
		// パースペクティブ補正を行う
		glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
		// ブレンドを有効
		glEnable(GL_BLEND);
		// デフォルトのブレンド式を設定
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		// アルファテストを有効
		glEnable(GL_ALPHA_TEST);
		glAlphaFunc(GL_GREATER, 0);
		// スペキュラの計算を分離
		glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);
		// デフォルトの視点変換の変換行列を設定する
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		gluLookAt(
			0.0f, 0.0f, 40.0f,
			0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f
		);
		// デフォルトのライトの設定
		static const float lightAmbient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
		static const float lightDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
		static const float lightSpeclar[] = { 1.0f, 1.0f, 1.0f, 1.0f };
		static const float lightPosition[] = { 100.0f, 100.0f, 100.0f, 0.0f };
		glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
		glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
		glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpeclar);
		glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
		glEnable(GL_LIGHT0);
		glEnable(GL_LIGHTING);
		// 画面消去
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}
	// ウィンドウがアクティブになった
	void activate(bool state) {
		// 入力デバイスシステムにアクティブ状態を伝える
		if ( input_initialized_ ) {
			gsActivateInput(state ? GS_TRUE : GS_FALSE);
		}
		// サウンドシステムにアクティブ状態を伝える
		gsActivateSound(state ? GS_TRUE : GS_FALSE);
	}
	// ウィンドウがリサイズされた
	void resize(int width, int height) {
		// 高さが０にならないように調整
		height = (height == 0) ? 1 : height;
		// ビューポートの設定
		glViewport(0, 0, width, height);
		// 透視射影の変換行列を設定する
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		gluPerspective(
			45.0f,
			(float)width / (float)height,
			0.3f,
			1000.0f
		);
		// モデルビューモードにする
		glMatrixMode(GL_MODELVIEW);
	}

	// コピー禁止
	Device(const Device& other) = delete;
	Device& operator = (const Device& other) = delete;

private:
	// ウィンドウクラス
	Window& window_{ Window::instance() };
	// フレームタイマ
	double frame_time_{ 0.0f };
	// 前フレームの時間
	double previos_time_{ 0.0f };
	// デルタタイム
	double delta_time_{ 0.0f };
	// 入力デバイスの初期化状態
	bool input_initialized_{ false };
};

// ゲームクラス
class Game {
protected:
	// コンストラクタ
	Game(int width = 640, int height = 480, bool fullScreen = false, float refreshRate = 60.0f) :
		device_(width, height, fullScreen, refreshRate) {
		// メモリリーク検出
		_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	}

public:
	// 実行
	int run() {
		// ImGuiの初期化
		gsInitImGui(gslib::Window::instance().get_glfw_window());
		// 開始
		start();
		// ウィンドウが閉じていない
		while (!device_.is_close() && is_running()) {
			// デルタタイムの取得
			double delta_time = device_.get_delta_time() * 60.0 + delta_time_diffcounter;
			// デルタタイムの上限チェック
			delta_time = (delta_time > max_delta_time_) ? max_delta_time_ : delta_time;

			//60フレームの1フレーム(0.0166)より早かったらウエイト
			if (delta_time < min_delta_time_)
			{
				delta_time_diffcounter = min_delta_time_ - delta_time;
				continue;
			}
			delta_time_diffcounter = 0;

			// ImGuiの更新
			gsUpdateImGui();
			// 更新
			update((float)delta_time);
			// 描画
			draw();
			// ImGuiの描画
			gsDrawImGui();
			// バッファのスワップ
			device_.swap();
		}
		// 終了
		end();
		// ImGuiの終了処理
		gsFinishImGui();
		return 0;
	}
	// スレッドの実行
	static void run_thread(std::function<void(void)> thread_callback) {
		Window::instance().run_thread(thread_callback);
	}
	// スレッドの実行
	static void run_thread(std::function<void(void*) > thread_callback, void* user) {
		Window::instance().run_thread(thread_callback, user);
	}
	// コピー禁止
	Game(const Game& other) = delete;
	Game& operator = (const Game& other) = delete;

private:
	// 開始
	virtual void start() {}
	// 更新
	virtual void update(float delta_time) { (void)delta_time; }
	// 描画
	virtual void draw() {}
	// 終了
	virtual void end() {}
	// 実行中か
	virtual bool is_running() { return GetAsyncKeyState(VK_ESCAPE) == 0; }

protected:
	// GSLIBデバイスクラス
	Device device_;
	// デルタタイムの最大値
	double max_delta_time_{ 2.0 };
	// デルタタイムの最小値
	double min_delta_time_{ 0.166 };
	// デルタタイムカウンター
	double delta_time_diffcounter{ 0.0 };
};
} // namespace gslib

//スプライト描画簡易版
inline void DrawSprite2D(
	GSuint	textureID,			// テクスチャＩＤ
	float x,					// X座標
	float y						// Y座標		
) {
	GSvector2 pos{ x, y };
	gsDrawSprite2D(textureID, &pos, NULL, NULL, NULL, NULL, 0.0f);
}

//文字列描画
inline void DrawString(const char* str, int x, int y)
{
	gsTextPos(x, y);	// 表示位置 (x, y)
	gsDrawText(str);	// 整数を表示
}

#endif
