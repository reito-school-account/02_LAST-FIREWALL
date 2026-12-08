#ifndef GSLIB_GS_GAME_H_
#define GSLIB_GS_GAME_H_

// --- まず gslib / OpenGL 関連ヘッダーをインクルード ---
// (opengl_ext.h が #undef near / #undef far するため、先に処理する)
#include <gslib.h>
#include <GSgpu_setting.h>
#include <GSimgui.h>

#define GLFW_EXPOSE_NATIVE_WIN32
#define GLFW_EXPOSE_NATIVE_WGL
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

// opengl_ext.h が #undef near / #undef far するため、
// Windows SDK ヘッダー (DEFINE_GUID の FAR マクロ等) で必要な near/far を再定義する
#define near
#define far
#include <dxgi.h>
#include <dxgi1_2.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <wrl/client.h>
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "d3d11.lib")
// ユーザーコードで near/far を変数名として使えるように再度 undef する
#undef near
#undef far

// --- C++ 標準ライブラリ ---
#include <functional>
#include <string>
#include <stdexcept>
#include <thread>
#include <mutex>
#include <memory>
#include <iostream>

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
		
#ifdef GS_OPENGL_DEBUG_CONTEXT
		// OpenGLのデバッグ用のコンテキストを有効にする
		glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, true);
#endif

#ifdef GS_GAME_USE_MULTISAMPLING
		glfwWindowHint(GLFW_SAMPLES, 4);
#endif

		// サブスレッド用の非表示Windowを作成する
		glfwWindowHint(GLFW_VISIBLE, GL_FALSE);
		multi_thread_window_ = glfwCreateWindow(width, height, "LoadingThread", nullptr, NULL);
		if (!multi_thread_window_) {
			glfwTerminate();
			throw std::runtime_error("error glfwCreateWindow");
		}

		// 表示用のWindowを作成する
		glfwWindowHint(GLFW_VISIBLE, GL_TRUE);
		glfwWindowHint(GLFW_REFRESH_RATE, refresh_rate);
		glfwWindowHint(GLFW_SRGB_CAPABLE, 1);
		monitor_ = NULL; // 排他フルスクリーンは廃止し、ウィンドウモードで作成
		logical_width_ = width;
		logical_height_ = height;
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
		const GLFWvidmode* mode = glfwGetVideoMode(monitor_);
		refresh_rate_ = mode->refreshRate;
		glfwMakeContextCurrent(window_);
		glfwSetWindowUserPointer(window_, this);
		initialize_opengl_ext();
		// DXGI の初期化（疑似フルスクリーン用）
		initialize_dxgi();

		// 初期化時に full_screen = true が指定された場合は疑似フルスクリーンにする
		if (is_full_screen_) {
			toggle_borderless_fullscreen();
		}
	}
	// 終了処理
	void finalize() {
		// スレッドの終了を待つ
		join_thread();
		// DXGI の解放
		finalize_dxgi();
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
		// レターボックス計算（アスペクト比を維持してスケーリング）
		float targetAspect = (float)logical_width_ / logical_height_;
		int v_w = width_;
		int v_h = (int)(width_ / targetAspect);
		if (v_h > height_) {
			v_h = height_;
			v_w = (int)(height_ * targetAspect);
		}
		int v_x = (width_ - v_w) / 2;
		int v_y = (height_ - v_h) / 2;

		if (swap_chain_ && hInteropResource_) {
			wglDXLockObjectsNV(hInteropDevice_, 1, &hInteropResource_);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, interop_fbo_);
			// DXGIバックバッファ用のテクスチャを黒でクリア
			glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT);
			
			// 固定解像度である内部描画用FBOから、DXGIの出力用テクスチャへスケーリング&反転転送
			glBindFramebuffer(GL_READ_FRAMEBUFFER, internal_fbo_);
			glBlitFramebuffer(
				0, 0, logical_width_, logical_height_,
				v_x, v_y + v_h, v_x + v_w, v_y,
				GL_COLOR_BUFFER_BIT, GL_LINEAR);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			wglDXUnlockObjectsNV(hInteropDevice_, 1, &hInteropResource_);
			d3d11_context_->CopyResource(back_buffer_.Get(), interop_texture_.Get());
		} else {
			// DXGI無効/失敗時のフォールバック: 内部FBOから直接OS画面バッファへスケーリング転送
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
			glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT);
			
			glBindFramebuffer(GL_READ_FRAMEBUFFER, internal_fbo_);
			glBlitFramebuffer(
				0, 0, logical_width_, logical_height_,
				v_x, v_y, v_x + v_w, v_y + v_h,
				GL_COLOR_BUFFER_BIT, GL_LINEAR);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			// ここでglfwSwapBuffersはせず、呼び出し元でPresentする
		}
	}

	// 実際の画面反転 (Present / SwapBuffers)
	void present_buffers() {
		if (swap_chain_ && hInteropResource_) {
			swap_chain_->Present(1, 0);
		} else {
			glfwSwapBuffers(window_);
		}
	}
	// 内部描画用FBOの取得
	GLuint get_internal_fbo() const {
		return internal_fbo_;
	}
	GLuint get_interop_fbo() const {
		return interop_fbo_;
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
	void register_focus_callback(std::function<void(bool)> fn) {
		focus_callback_ = fn;
		glfwSetWindowFocusCallback(window_, &focus_callback);
	}
	// リサイズ時のコールバックを設定
	void registerResizeCallback(std::function<void(int, int)> fn) {
		resize_callback_ = fn;
		glfwSetFramebufferSizeCallback(window_, &resize_callback);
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
	// 論理幅の取得
	int get_logical_width() const {
		return logical_width_;
	}
	// 論理高さの取得
	int get_logical_height() const {
		return logical_height_;
	}
	// スレッドの実行
	void run_thread(std::function<void(void)> thread_callback) {
		mutex_.lock();
		thread_callback_ = thread_callback;
		mutex_.unlock();
		// 前回のスレッドが動作していれば終了待ちを行う
		join_thread();
		// 新しいスレッドを作成する
		thread_ = std::make_shared<std::thread>(worker_thread);
	}
	// スレッドの実行
	void run_thread(std::function<void(void*)> thread_callback, void* user) {
		run_thread([=] { thread_callback(user); });
	}
	// スレッドの終了待ち
	void join_thread() {
		if (thread_ != nullptr && thread_->joinable()) {
			// スレッドの終了を待つ
			thread_->join();
		}
	}
	// GLFWのウィンドウを取得
	GLFWwindow* get_glfw_window() {
		return window_;
	}
	// 疑似フルスクリーンの切り替え
	void toggle_borderless_fullscreen() {
		HWND hwnd = glfwGetWin32Window(window_);
		// DWM 遷移アニメーションを無効化
		BOOL disable_transitions = TRUE;
		DwmSetWindowAttribute(hwnd, DWMWA_TRANSITIONS_FORCEDISABLED,
			&disable_transitions, sizeof(disable_transitions));
		if (!is_borderless_fullscreen_) {
			// ウィンドウ → フルスクリーン
			saved_style_    = GetWindowLongPtr(hwnd, GWL_STYLE);
			saved_ex_style_ = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
			GetWindowRect(hwnd, &saved_rect_);
			SetWindowLongPtr(hwnd, GWL_STYLE,
				saved_style_ & ~(WS_CAPTION | WS_THICKFRAME));
			SetWindowLongPtr(hwnd, GWL_EXSTYLE,
				saved_ex_style_ & ~(WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE
				                  | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
			MONITORINFO mi = { sizeof(mi) };
			GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
			SetWindowPos(hwnd, HWND_TOP,
				mi.rcMonitor.left, mi.rcMonitor.top,
				mi.rcMonitor.right  - mi.rcMonitor.left,
				mi.rcMonitor.bottom - mi.rcMonitor.top,
				SWP_NOZORDER | SWP_FRAMECHANGED);
		} else {
			// フルスクリーン → ウィンドウ
			SetWindowLongPtr(hwnd, GWL_STYLE, saved_style_);
			SetWindowLongPtr(hwnd, GWL_EXSTYLE, saved_ex_style_);
			SetWindowPos(hwnd, NULL,
				saved_rect_.left, saved_rect_.top,
				saved_rect_.right  - saved_rect_.left,
				saved_rect_.bottom - saved_rect_.top,
				SWP_NOZORDER | SWP_FRAMECHANGED);
		}
		is_borderless_fullscreen_ = !is_borderless_fullscreen_;
		// DWM をフラッシュしてコンポジションを即時反映
		DwmFlush();
		// DWM 遷移アニメーションを再度有効化
		disable_transitions = FALSE;
		DwmSetWindowAttribute(hwnd, DWMWA_TRANSITIONS_FORCEDISABLED,
			&disable_transitions, sizeof(disable_transitions));
		// 新しいクライアント領域サイズを取得して明示的にリサイズ
		RECT rc;
		GetClientRect(hwnd, &rc);
		int new_w = rc.right - rc.left;
		int new_h = rc.bottom - rc.top;
		width_ = new_w;
		height_ = new_h;
		resize_dxgi(new_w, new_h);
		if (resize_callback_) {
			resize_callback_(new_w, new_h);
		}
	}
	// 疑似フルスクリーンかどうか？
	bool is_borderless_fullscreen() const {
		return is_borderless_fullscreen_;
	}


private:
	// フォーカス時のコールバック
	static void focus_callback(GLFWwindow* window, int focused) {
		Window* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		if (self->focus_callback_) self->focus_callback_(focused == GL_TRUE);
	}
	// リサイズ時のコールバック
	static void resize_callback(GLFWwindow* window, int width, int height) {
		Window* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		// 幅と高さを更新
		self->width_ = width;
		self->height_ = height;
		// コールバックを設定する
		self->resize_dxgi(width, height);
		if (self->resize_callback_) self->resize_callback_(width, height);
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
	int logical_width_{ 640 };
	int logical_height_{ 480 };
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
	std::function<void(bool)> focus_callback_;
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

	// DXGI の初期化（疑似フルスクリーン用）

	void initialize_dxgi() {
		if (glGenFramebuffers) {
			// --- 内部描画用の固定解像度(640x480等) FBO ---
			glGenFramebuffers(1, &internal_fbo_);
			glGenTextures(1, &internal_color_);
			glBindTexture(GL_TEXTURE_2D, internal_color_);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, logical_width_, logical_height_, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glBindTexture(GL_TEXTURE_2D, 0);
			glBindFramebuffer(GL_FRAMEBUFFER, internal_fbo_);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, internal_color_, 0);
			// --- internal_fbo_ にデプス+ステンシル共用レンダーバッファを添付 ---
			glGenRenderbuffers(1, &internal_depth_);
			glBindRenderbuffer(GL_RENDERBUFFER, internal_depth_);
			glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, logical_width_, logical_height_);
			glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, internal_depth_);
			glBindRenderbuffer(GL_RENDERBUFFER, 0);

			// --- DXGIへのスケーリング転送・受け渡し用の FBO ---
			glGenFramebuffers(1, &interop_fbo_);
			glGenTextures(1, &interop_color_);
			glBindTexture(GL_TEXTURE_2D, interop_color_);
			// DXGI側のリソースサイズが変化するため、初期テクスチャを作っておく
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glBindTexture(GL_TEXTURE_2D, 0);
			glBindFramebuffer(GL_FRAMEBUFFER, interop_fbo_);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, interop_color_, 0);

			glBindFramebuffer(GL_FRAMEBUFFER, 0);
		}

		// D3D11 Device
		D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
		UINT createFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
		if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createFlags, &featureLevel, 1, D3D11_SDK_VERSION, &d3d11_device_, nullptr, &d3d11_context_))) return;

		// WGL functions
		wglDXOpenDeviceNV = (PFNWGLDXOPENDEVICENVPROC)wglGetProcAddress("wglDXOpenDeviceNV");
		wglDXCloseDeviceNV = (PFNWGLDXCLOSEDEVICENVPROC)wglGetProcAddress("wglDXCloseDeviceNV");
		wglDXRegisterObjectNV = (PFNWGLDXREGISTEROBJECTNVPROC)wglGetProcAddress("wglDXRegisterObjectNV");
		wglDXUnregisterObjectNV = (PFNWGLDXUNREGISTEROBJECTNVPROC)wglGetProcAddress("wglDXUnregisterObjectNV");
		wglDXLockObjectsNV = (PFNWGLDXLOCKOBJECTSNVPROC)wglGetProcAddress("wglDXLockObjectsNV");
		wglDXUnlockObjectsNV = (PFNWGLDXUNLOCKOBJECTSNVPROC)wglGetProcAddress("wglDXUnlockObjectsNV");

		if (!wglDXOpenDeviceNV || !glGenFramebuffers) return;

		hInteropDevice_ = wglDXOpenDeviceNV(d3d11_device_.Get());
		if (!hInteropDevice_) return;

		// Create SwapChain
		Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
		if (FAILED(d3d11_device_.As(&dxgiDevice))) return;
		
		Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
		if (FAILED(dxgiDevice->GetAdapter(&adapter))) return;
		
		Microsoft::WRL::ComPtr<IDXGIFactory2> factory;
		if (FAILED(adapter->GetParent(__uuidof(IDXGIFactory2), &factory))) return;

		DXGI_SWAP_CHAIN_DESC1 scd = {};
		scd.Width = width_;
		scd.Height = height_;
		scd.Format = DXGI_FORMAT_B8G8R8A8_UNORM; // WGL Interop と最も相性がよいフォーマット
		scd.Stereo = FALSE;
		scd.SampleDesc.Count = 1;                // Flipモデルでは必ず 1
		scd.SampleDesc.Quality = 0;
		scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		scd.BufferCount = 2;                     // Flipモデルでは最低 2 つのバッファが必要
		scd.Scaling = DXGI_SCALING_STRETCH;      // DPIスケーリングによるピクセル数とHWNDの差異を吸収してクリッピングを防ぐ
		scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; // ティアリング防止・低遅延の最適解
		scd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;  // ★Flipモデルでは IGNORE の明示が必須になることが多い
		scd.Flags = 0;
		HWND hwnd = glfwGetWin32Window(window_);
		if (!hwnd) return;

		// WS_CLIPCHILDREN を追加して、親ウィンドウ(GLFW)が子ウィンドウ(DXGI)を塗りつぶしてチラつくのを防ぐ
		LONG style = GetWindowLongPtr(hwnd, GWL_STYLE);
		SetWindowLongPtr(hwnd, GWL_STYLE, style | WS_CLIPCHILDREN);

		// GLFW が Pixel Format を設定済みの HWND では Flip モデルの SwapChain が作れないため、描画用の子ウィンドウを作成する
		WNDCLASSA wc = {};
		wc.lpfnWndProc = DefWindowProc;
		wc.hInstance = GetModuleHandle(nullptr);
		wc.lpszClassName = "GsDXGIChildWindow";
		RegisterClassA(&wc);

		dxgi_hwnd_ = CreateWindowExA(
			0, "GsDXGIChildWindow", nullptr,
			WS_CHILD | WS_VISIBLE | WS_DISABLED, // WS_DISABLED によりマウス入力等は背面の GLFW ウィンドウに貫通する
			0, 0, width_, height_, hwnd, nullptr, wc.hInstance, nullptr);

		HRESULT hr = factory->CreateSwapChainForHwnd(d3d11_device_.Get(), dxgi_hwnd_, &scd, nullptr, nullptr, &swap_chain_);
		if (FAILED(hr)) {
			// それでも失敗する場合の最終フォールバック（ここは残しておいて安全を確保）
			scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
			scd.BufferCount = 1;
			scd.Scaling = DXGI_SCALING_STRETCH; // 旧モデルはStretchが基本
			scd.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
			if (FAILED(factory->CreateSwapChainForHwnd(d3d11_device_.Get(), hwnd, &scd, nullptr, nullptr, &swap_chain_))) {
				return; 
			}
		}

		resize_dxgi(width_, height_);
	}

	void resize_dxgi(int width, int height) {
		if (dxgi_hwnd_) {
			// 子ウィンドウ (DXGI用) はピクセル座標ではなく論理(クライアント)座標でリサイズする必要があるため、
			// 親ウィンドウのクライアント領域サイズを直接取得して適用する
			RECT parent_rc;
			GetClientRect(glfwGetWin32Window(window_), &parent_rc);
			int client_w = parent_rc.right - parent_rc.left;
			int client_h = parent_rc.bottom - parent_rc.top;
			SetWindowPos(dxgi_hwnd_, HWND_TOP, 0, 0, client_w, client_h, SWP_NOACTIVATE | SWP_NOZORDER);
		}

		if (!swap_chain_ || !hInteropDevice_) return;

		if (hInteropResource_) {
			wglDXUnregisterObjectNV(hInteropDevice_, hInteropResource_);
			hInteropResource_ = nullptr;
		}
		back_buffer_.Reset();
		interop_texture_.Reset();

		swap_chain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
		if (FAILED(swap_chain_->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer_))) return;

		// Flip フレームモデルはバックバッファの実体が毎フレーム回転するため、
		// WGL にバインドするための固定のインターロップ用テクスチャを作成する
		D3D11_TEXTURE2D_DESC td = {};
		back_buffer_->GetDesc(&td);
		if (FAILED(d3d11_device_->CreateTexture2D(&td, nullptr, &interop_texture_))) return;

		hInteropResource_ = wglDXRegisterObjectNV(hInteropDevice_, interop_texture_.Get(), interop_color_, GL_TEXTURE_2D, WGL_ACCESS_READ_WRITE_NV);

		// interop_color_ が D3D11 テクスチャとして有効な期間中のみ FBO に再アタッチする
		if (hInteropResource_) {
			wglDXLockObjectsNV(hInteropDevice_, 1, &hInteropResource_);
			glBindFramebuffer(GL_FRAMEBUFFER, interop_fbo_);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, interop_color_, 0);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			wglDXUnlockObjectsNV(hInteropDevice_, 1, &hInteropResource_);
		}

	}

	void finalize_dxgi() {
		if (hInteropResource_) wglDXUnregisterObjectNV(hInteropDevice_, hInteropResource_);
		if (hInteropDevice_) wglDXCloseDeviceNV(hInteropDevice_);
		if (internal_fbo_) glDeleteFramebuffers(1, &internal_fbo_);
		if (internal_color_) glDeleteTextures(1, &internal_color_);
		if (internal_depth_) glDeleteRenderbuffers(1, &internal_depth_);
		if (interop_fbo_) glDeleteFramebuffers(1, &interop_fbo_);
		if (interop_color_) glDeleteTextures(1, &interop_color_);
		interop_texture_.Reset();
		back_buffer_.Reset();
		swap_chain_.Reset();
		d3d11_context_.Reset();
		d3d11_device_.Reset();
		if (dxgi_hwnd_) {
			DestroyWindow(dxgi_hwnd_);
			dxgi_hwnd_ = nullptr;
		}
	}

	// D3D11 & Interop members
	Microsoft::WRL::ComPtr<ID3D11Device> d3d11_device_;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3d11_context_;
	Microsoft::WRL::ComPtr<IDXGISwapChain1> swap_chain_;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> back_buffer_;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> interop_texture_;

	HWND dxgi_hwnd_{ nullptr };

	HANDLE hInteropDevice_{ nullptr };
	HANDLE hInteropResource_{ nullptr };
	GLuint internal_fbo_{ 0 };
	GLuint internal_color_{ 0 };
	GLuint internal_depth_{ 0 };
	GLuint interop_fbo_{ 0 };
	GLuint interop_color_{ 0 };

	PFNWGLDXOPENDEVICENVPROC wglDXOpenDeviceNV = nullptr;
	PFNWGLDXCLOSEDEVICENVPROC wglDXCloseDeviceNV = nullptr;
	PFNWGLDXREGISTEROBJECTNVPROC wglDXRegisterObjectNV = nullptr;
	PFNWGLDXUNREGISTEROBJECTNVPROC wglDXUnregisterObjectNV = nullptr;
	PFNWGLDXLOCKOBJECTSNVPROC wglDXLockObjectsNV = nullptr;
	PFNWGLDXUNLOCKOBJECTSNVPROC wglDXUnlockObjectsNV = nullptr;

	// 疑似フルスクリーンの状態
	bool is_borderless_fullscreen_{ false };
	// 復元用のウィンドウスタイル
	LONG saved_style_{ 0 };
	LONG saved_ex_style_{ 0 };
	// 復元用のウィンドウ位置・サイズ
	RECT saved_rect_{};
};

// GSLIBデバイスクラス
class Device {
public:
	// コンストラクタ
	Device(int width, int height, bool fullScreen, float refreshRate) {
		// ウィンドウの初期化
		window_.initialize(width, height, "Game Window", fullScreen, refreshRate);
		// 前フレームの時間を初期化
		previous_time_ = window_.get_time();
		// ウィンドウサイズ変更
		resize(window_.get_width(), window_.get_height());
		// ウィンドウサイズ変更時の関数を設定
		window_.registerResizeCallback([=](int w, int h) { resize(w, h); });
		// ウィンドウアクティブ時の関数を設定
		window_.register_focus_callback([=](bool flag) { activate(flag); });
		// Vsyncを有効にする
		window_.swapInterval(1);
		// OpenGLの初期化
		initialize_OpenGL();
		// 乱数の初期化
		gsRandamize();
		// サウンドシステムの初期化
		gsInitSound(window_.get_HWND());
		// 入力デバイスシステムの初期化
		gsInitInput(window_.get_HWND());
		// グラフィックスシステムの初期化
		gsInitGraphics();

#ifdef GS_OPENGL_DEBUG_CONTEXT
		// OpenGLのデバッグ出力を設定する
		int flags;
		glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
		if (flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
			glEnable(GL_DEBUG_OUTPUT);
			glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
			glDebugMessageCallback(glDebugOutput, nullptr);
			glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
		}
#endif
	}
	// デストラクタ
	~Device() {
		// スレッドの終了を待つ
		window_.join_thread();
		// グラフィックスシステムの終了処理
		gsFinishGraphics();
		// 入力デバイスシステムの終了処理
		gsFinishInput();
		// サウンドシステムの終了処理
		gsFinishSound();
		// ウィンドウの終了処理
		window_.finalize();
	}
	// ウィンドウへの直接描画準備（スケーリング後の出力バッファへの描画）
	void begin_ui_draw() {
		// --- 内部描画(640x480)からOS画面(またはDXGI)へスケール出力（スワップはまだしない） ---
		reset_render_target();
	}
	// バッファをスワップ
	void swap() {
		// UIなどの最終描画が終わったので実際に画面を更新する
		window_.swap_buffers();
		window_.present_buffers();

		// イベントの処理
		window_.poll_events();
		// 入力デバイスの更新
		gsReadInput();

		// 次のフレーム描画のために再度描画ターゲットを internal_fbo_ に戻し、バッファをクリアする
		reset_render_target();

		// 内部キャンバスのクリア
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

		// デルタタイムを計算
		double current_time = window_.get_time();
		delta_time_ = current_time - previous_time_;
		previous_time_ = current_time;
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
	// 内部描画用FBOとビューポートの設定（冗長なステート変更を回避）
	void reset_render_target() {
		// ビューポートを論理解像度に設定
		glViewport(0, 0, window_.get_logical_width(), window_.get_logical_height());
		
		// 描画ターゲットを internal_fbo_ に設定
		GLuint target_fbo = window_.get_internal_fbo();
		if (target_fbo != 0) {
			GLint current_fbo = 0;
			glGetIntegerv(GL_FRAMEBUFFER_BINDING, &current_fbo);
			if ((GLuint)current_fbo != target_fbo) {
				glBindFramebuffer(GL_FRAMEBUFFER, target_fbo);
			}
		}
	}

	// OpenGLの初期化
	void initialize_OpenGL() {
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
		gsActivateInput(state ? GS_TRUE : GS_FALSE);
		// サウンドシステムにアクティブ状態を伝える
		gsActivateSound(state ? GS_TRUE : GS_FALSE);
	}
	// ウィンドウがリサイズされた
	void resize(int width, int height) {
		// 内部処理と描画空間は常に論理サイズ（初期ウィンドウサイズ = 640x480等）に厳密に固定する
		int lw = window_.get_logical_width();
		int lh = window_.get_logical_height();
		float targetAspect = (float)lw / lh;
		
		// 描画ターゲットを必ず内部の固定FBOにし、その領域全体を使う
		if (window_.get_internal_fbo() != 0) {
			glBindFramebuffer(GL_FRAMEBUFFER, window_.get_internal_fbo());
		}
		glViewport(0, 0, lw, lh);
		
		// 透視射影の変換行列を設定する
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		gluPerspective(
			45.0f,
			targetAspect,
			0.3f,
			1000.0f
		);
		// モデルビューモードにする
		glMatrixMode(GL_MODELVIEW);
	}

#ifdef GS_OPENGL_DEBUG_CONTEXT
	// OpenGLのデバッグ出力用の関数
	static void APIENTRY glDebugOutput(
		GLenum source,
		GLenum type,
		unsigned int id,
		GLenum severity,
		GLsizei length,
		const char* message,
		const void* userParam) {
		// ignore non-significant error/warning codes
		if (id == 131169 || id == 131185 || id == 131218 || id == 131204 || id == 131168) return;

		std::cout << "---------------" << std::endl;
		std::cout << "Debug message (" << id << "): " << message << std::endl;

		switch (source) {
		case GL_DEBUG_SOURCE_API:             std::cout << "Source: API"; break;
		case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   std::cout << "Source: Window System"; break;
		case GL_DEBUG_SOURCE_SHADER_COMPILER: std::cout << "Source: Shader Compiler"; break;
		case GL_DEBUG_SOURCE_THIRD_PARTY:     std::cout << "Source: Third Party"; break;
		case GL_DEBUG_SOURCE_APPLICATION:     std::cout << "Source: Application"; break;
		case GL_DEBUG_SOURCE_OTHER:           std::cout << "Source: Other"; break;
		}
		std::cout << std::endl;

		switch (type) {
		case GL_DEBUG_TYPE_ERROR:               std::cout << "Type: Error"; break;
		case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: std::cout << "Type: Deprecated Behaviour"; break;
		case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  std::cout << "Type: Undefined Behaviour"; break;
		case GL_DEBUG_TYPE_PORTABILITY:         std::cout << "Type: Portability"; break;
		case GL_DEBUG_TYPE_PERFORMANCE:         std::cout << "Type: Performance"; break;
		case GL_DEBUG_TYPE_MARKER:              std::cout << "Type: Marker"; break;
		case GL_DEBUG_TYPE_PUSH_GROUP:          std::cout << "Type: Push Group"; break;
		case GL_DEBUG_TYPE_POP_GROUP:           std::cout << "Type: Pop Group"; break;
		case GL_DEBUG_TYPE_OTHER:               std::cout << "Type: Other"; break;
		}
		std::cout << std::endl;

		switch (severity)
		{
		case GL_DEBUG_SEVERITY_HIGH:         std::cout << "Severity: high"; break;
		case GL_DEBUG_SEVERITY_MEDIUM:       std::cout << "Severity: medium"; break;
		case GL_DEBUG_SEVERITY_LOW:          std::cout << "Severity: low"; break;
		case GL_DEBUG_SEVERITY_NOTIFICATION: std::cout << "Severity: notification"; break;
		}
		std::cout << std::endl;

		std::cout << std::endl;
	}
#endif

	// コピー禁止
	Device(const Device& other) = delete;
	Device& operator = (const Device& other) = delete;

private:
	// ウィンドウクラス
	Window& window_{ Window::instance() };
	// フレームタイマ

	// 前フレームの時間
	double previous_time_{ 0.0f };
	// デルタタイム
	double delta_time_{ 0.0f };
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
			double delta_time = device_.get_delta_time() * 60.0;
			// デルタタイムの上限チェック
			delta_time = (delta_time > max_delta_time_) ? max_delta_time_ : delta_time;
			// ImGuiの更新
			gsUpdateImGuiEx(gslib::Window::instance().get_logical_width(), gslib::Window::instance().get_logical_height(), gslib::Window::instance().get_width(), gslib::Window::instance().get_height());
			// 更新
			update((float)delta_time);
			// 描画
			draw();
			// ImGuiの描画
			device_.begin_ui_draw();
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
	// 疑似フルスクリーンの切り替え
	void toggle_borderless_fullscreen() {
		Window::instance().toggle_borderless_fullscreen();
	}
	// 疑似フルスクリーンかどうか？
	bool is_borderless_fullscreen() const {
		return Window::instance().is_borderless_fullscreen();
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
};

} // namespace gslib

#endif

