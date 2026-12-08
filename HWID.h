#ifndef HWID_H_
#define HWID_H_

#include <stddef.h>

#define HWID_HEX_LENGTH 64

// Returns 1 and writes a 64-character, game-specific SHA-256 device ID on success.
// Returns 0 if neither the SMBIOS UUID nor the Windows MachineGuid is available.
int HWID_Get(char* output, size_t outputSize);

#endif
