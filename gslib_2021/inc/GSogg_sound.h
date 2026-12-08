#ifndef GS_OGG_SOUND_H_
#define GS_OGG_SOUND_H_

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/* OggSoundの初期化 */
extern void gsInitOggSound(HWND hnd);

/* OggSoundの終了処理 */
extern void gsFinishOggSound();

/* OggSoundの読み込み */
extern BOOL gsLoadOggSound(unsigned int id, const char* file_name, BOOL loop);

/* OggSoundの削除 */
extern void gsDeleteOggSound(unsigned int id);

/* OggSoundの再生 */
extern void gsPlayOggSound(unsigned int id);

/* OggSoundの停止 */
extern void gsStopOggSound();

/* OggSoundの一時停止 */
extern void gsPauseOggSound();

/* OggSoundの一時停止解除 */
extern void gsRestartOggSound();

/* OggSoundのボリューム設定 (0.0:無音～1.0:デフォルト) */
extern void gsSetOggSoundVolume(float value);

/* OggSoundのボリューム取得 */
extern float gsGetOggSoundVolume();

/* OggSoundが再生中か？ */
extern BOOL gsIsPlayOggSound();

/* OggSoundが一時停止中か？ */
extern BOOL gsIsPauseOggSound();

#ifdef __cplusplus
}
#endif

// ライブラリファイルの指定
#pragma comment ( lib, "dxguid.lib" )
#pragma comment ( lib, "dsound.lib" )

#if	defined(NDEBUG) || !defined(_DEBUG)
# ifdef _MT
#  ifdef _DLL
#   pragma comment( lib, "gsogg_md.lib" )
#   pragma comment( lib, "libogg_md.lib" )
#   pragma comment( lib, "libvorbis_static_md.lib" )
#   pragma comment( lib, "libvorbisfile_static_md.lib" )
#  else
#   pragma comment( lib, "gsogg_mt.lib" )
#   pragma comment( lib, "libogg_mt.lib" )
#   pragma comment( lib, "libvorbis_static_mt.lib" )
#   pragma comment( lib, "libvorbisfile_static_mt.lib" )
#  endif
# endif
#else
# ifdef _MT
#  ifdef _DLL
#   pragma comment( lib, "gsogg_mdd.lib" )
#   pragma comment( lib, "libogg_mdd.lib" )
#   pragma comment( lib, "libvorbis_static_mdd.lib" )
#   pragma comment( lib, "libvorbisfile_static_mdd.lib" )
#  else
#   pragma comment( lib, "gsogg_mtd.lib" )
#   pragma comment( lib, "libogg_mtd.lib" )
#   pragma comment( lib, "libvorbis_static_mtd.lib" )
#   pragma comment( lib, "libvorbisfile_static_mtd.lib" )
#  endif
# endif
#endif

#endif