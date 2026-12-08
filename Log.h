#ifndef LOG_H_
#define LOG_H_

void Log_Initialize(void);
void Log_Info(const char* format, ...);
void Log_Error(const char* format, ...);

#endif
