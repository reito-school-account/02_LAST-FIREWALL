#include <Windows.h>

#ifdef __cplusplus
extern "C" {
#endif
	/* NVIDIA‚ÌGPU‚ğ—Dæ‚·‚é */
	__declspec(dllexport) DWORD NvOptimusEnablement = 1;
	/* AMD‚ÌGPU‚ğ—Dæ‚·‚é */
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
#ifdef __cplusplus
}
#endif

/* NVIDIA‚ÌGPU‚ğ—LŒø‚É‚·‚é */
void gsEnableNVIDIA(void) {
	NvOptimusEnablement = 1;
}

/* AMD‚ÌGPU‚ğ—LŒø‚É‚·‚é */
void gsEnableAMD(void) {
	AmdPowerXpressRequestHighPerformance = 1;
}
