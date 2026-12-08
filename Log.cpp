#include "Log.h"

#include <Windows.h>
#include <stdarg.h>
#include <stdio.h>

static void Log_Write(const char* level, const char* format, va_list args)
{
	SYSTEMTIME time;
	GetLocalTime(&time);
	printf("[%02d:%02d:%02d] [%s] ", time.wHour, time.wMinute, time.wSecond, level);
	vprintf(format, args);
	putchar('\n');
	fflush(stdout);
}

void Log_Initialize(void)
{
	SetConsoleOutputCP(932);
	setvbuf(stdout, NULL, _IONBF, 0);
	Log_Info("Console logging initialized.");
}

void Log_Info(const char* format, ...)
{
	va_list args;
	va_start(args, format);
	Log_Write("INFO", format, args);
	va_end(args);
}

void Log_Error(const char* format, ...)
{
	va_list args;
	va_start(args, format);
	Log_Write("ERROR", format, args);
	va_end(args);
}
