#ifndef GS_IM_GUI_H_
#define GS_IM_GUI_H_

/* GLFWウィンドウハンドラ */
struct GLFWwindow;

#ifdef __cplusplus
extern "C" {
#endif

/* ImGuiの初期化 */
extern void gsInitImGui(GLFWwindow* glfw_window);

/* ImGuiの終了処理 */
extern void gsFinishImGui();

/* ImGuiの更新 */
extern void gsUpdateImGui();

/* ImGuiの更新(マウスカーソルの位置のスケーリング対応）*/
extern void gsUpdateImGuiEx(int logical_w, int logical_h, int actual_w, int actual_h);

/* ImGuiの描画 */
extern void gsDrawImGui();

#ifdef __cplusplus
}
#endif

#if	defined(NDEBUG) || !defined(_DEBUG)
# ifdef _MT
#  ifdef _DLL
#   pragma comment( lib, "gsimgui_md.lib" )
#  else
#   pragma comment( lib, "gsimgui_mt.lib" )
#  endif
# endif
#else
# ifdef _MT
#  ifdef _DLL
#   pragma comment( lib, "gsimgui_mdd.lib" )
#  else
#   pragma comment( lib, "gsimgui_mtd.lib" )
#  endif
# endif
#endif

#endif