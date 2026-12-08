#include "font.h"
#include "Log.h"

#include <Windows.h>
#include <wchar.h>

static const wchar_t TITLE_FONT_FILE[] = L"assets\\font\\x12y16pxLineLinker.ttf";
static const char TITLE_FONT_FAMILY[] = "x12y16pxLineLinker";
static const char FALLBACK_FONT_FAMILY[] = "MS Gothic";

static wchar_t s_titleFontPath[MAX_PATH];
static int s_titleFontLoaded = 0;

static int Font_FindInParents(wchar_t* directory, const wchar_t* relativePath)
{
	for (;;)
	{
		wchar_t candidate[MAX_PATH];
		const size_t directoryLength = wcslen(directory);
		const wchar_t* separatorText = directoryLength > 0 &&
			(directory[directoryLength - 1] == L'\\' || directory[directoryLength - 1] == L'/')
			? L"" : L"\\";
		const int length = swprintf_s(candidate, MAX_PATH, L"%ls%ls%ls",
			directory, separatorText, relativePath);
		const DWORD attributes = length >= 0 && length < MAX_PATH
			? GetFileAttributesW(candidate) : INVALID_FILE_ATTRIBUTES;

		if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
		{
			return wcscpy_s(s_titleFontPath, MAX_PATH, candidate) == 0;
		}

		wchar_t* separator = wcsrchr(directory, L'\\');
		wchar_t* forwardSlash = wcsrchr(directory, L'/');
		if (separator == NULL || (forwardSlash != NULL && forwardSlash > separator))
		{
			separator = forwardSlash;
		}
		if (separator == NULL)
		{
			return 0;
		}
		if (separator == directory || (separator == directory + 2 && directory[1] == L':'))
		{
			if (separator[1] == L'\0')
			{
				return 0;
			}
			separator[1] = L'\0';
		}
		else
		{
			*separator = L'\0';
		}
	}
}

static int Font_BuildPath(void)
{
	wchar_t directory[MAX_PATH];
	const DWORD pathLength = GetModuleFileNameW(NULL, directory, MAX_PATH);
	wchar_t* separator;
	wchar_t* forwardSlash;
	if (pathLength == 0 || pathLength >= MAX_PATH)
	{
		return 0;
	}

	separator = wcsrchr(directory, L'\\');
	forwardSlash = wcsrchr(directory, L'/');
	if (separator == NULL || (forwardSlash != NULL && forwardSlash > separator))
	{
		separator = forwardSlash;
	}
	if (separator == NULL)
	{
		return 0;
	}
	*separator = L'\0';

	return Font_FindInParents(directory, TITLE_FONT_FILE);
}

int Font_Initialize(void)
{
	if (s_titleFontLoaded)
	{
		return 1;
	}

	if (!Font_BuildPath())
	{
		Log_Error("Could not build the title font path.");
		return 0;
	}

	if (GetFileAttributesW(s_titleFontPath) == INVALID_FILE_ATTRIBUTES)
	{
		Log_Error("Title font file was not found beside the executable or in its parent folders (error %lu).", GetLastError());
		return 0;
	}

	if (AddFontResourceExW(s_titleFontPath, FR_PRIVATE, NULL) == 0)
	{
		Log_Error("Windows could not load the title TTF font (error %lu).", GetLastError());
		return 0;
	}

	s_titleFontLoaded = 1;
	Log_Info("Loaded title font family: %s.", TITLE_FONT_FAMILY);
	return 1;
}

void Font_Shutdown(void)
{
	if (!s_titleFontLoaded)
	{
		return;
	}

	if (RemoveFontResourceExW(s_titleFontPath, FR_PRIVATE, NULL) == 0)
	{
		Log_Error("Could not unload the title TTF font (error %lu).", GetLastError());
	}
	else
	{
		Log_Info("Unloaded title font.");
	}

	s_titleFontLoaded = 0;
}

const char* Font_GetTitleFamily(void)
{
	return s_titleFontLoaded ? TITLE_FONT_FAMILY : FALLBACK_FONT_FAMILY;
}
