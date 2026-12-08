#include "HWID.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <bcrypt.h>
#include <winreg.h>

#include <cstring>
#include <limits>
#include <string>
#include <vector>

#pragma comment(lib, "Bcrypt.lib")
#pragma comment(lib, "Advapi32.lib")

namespace
{
	constexpr DWORD kRawSmbiosProvider = 0x52534D42u; // "RSMB"
	constexpr size_t kSmbiosHeaderSize = 8;
	constexpr size_t kSmbiosUuidOffset = 8;
	constexpr size_t kSmbiosUuidSize = 16;
	constexpr size_t kSha256Size = 32;

	bool GetSmbiosSystemUuid(std::vector<BYTE>& uuid)
	{
		const DWORD requiredSize = GetSystemFirmwareTable(kRawSmbiosProvider, 0, NULL, 0);
		if (requiredSize < kSmbiosHeaderSize)
		{
			return false;
		}

		std::vector<BYTE> firmware(requiredSize);
		const DWORD bytesWritten = GetSystemFirmwareTable(kRawSmbiosProvider, 0,
			firmware.data(), requiredSize);
		if (bytesWritten < kSmbiosHeaderSize || bytesWritten > firmware.size())
		{
			return false;
		}

		DWORD reportedTableSize = 0;
		memcpy(&reportedTableSize, firmware.data() + 4, sizeof(reportedTableSize));
		const size_t availableTableSize = bytesWritten - kSmbiosHeaderSize;
		const size_t tableSize = reportedTableSize < availableTableSize
			? reportedTableSize : availableTableSize;
		const size_t tableEnd = kSmbiosHeaderSize + tableSize;

		for (size_t offset = kSmbiosHeaderSize; offset + 4 <= tableEnd;)
		{
			const BYTE type = firmware[offset];
			const BYTE structureLength = firmware[offset + 1];
			if (structureLength < 4 || offset + structureLength > tableEnd)
			{
				return false;
			}

			if (type == 1 && structureLength >= kSmbiosUuidOffset + kSmbiosUuidSize)
			{
				const BYTE* rawUuid = firmware.data() + offset + kSmbiosUuidOffset;
				bool allZero = true;
				bool allOnes = true;
				for (size_t i = 0; i < kSmbiosUuidSize; ++i)
				{
					allZero = allZero && rawUuid[i] == 0;
					allOnes = allOnes && rawUuid[i] == 0xFF;
				}
				if (allZero || allOnes)
				{
					return false;
				}

				uuid.assign(rawUuid, rawUuid + kSmbiosUuidSize);
				return true;
			}

			size_t next = offset + structureLength;
			while (next + 1 < tableEnd && (firmware[next] != 0 || firmware[next + 1] != 0))
			{
				++next;
			}
			if (next + 1 >= tableEnd)
			{
				return false;
			}
			offset = next + 2;
		}

		return false;
	}

	bool GetWindowsMachineGuid(std::wstring& machineGuid)
	{
		wchar_t value[128] = {};
		DWORD valueSize = sizeof(value);
		const LSTATUS status = RegGetValueW(HKEY_LOCAL_MACHINE,
			L"SOFTWARE\\Microsoft\\Cryptography", L"MachineGuid",
			RRF_RT_REG_SZ, NULL, value, &valueSize);
		if (status != ERROR_SUCCESS || value[0] == L'\0')
		{
			return false;
		}

		machineGuid.assign(value);
		return true;
	}

	bool Sha256(const std::vector<BYTE>& input, BYTE* digest)
	{
		BCRYPT_ALG_HANDLE algorithm = NULL;
		BCRYPT_HASH_HANDLE hash = NULL;
		ULONG objectSize = 0;
		ULONG digestSize = 0;
		ULONG bytesRead = 0;
		std::vector<BYTE> hashObject;
		NTSTATUS status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
			NULL, 0);
		if (status < 0)
		{
			return false;
		}

		status = BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
			reinterpret_cast<PUCHAR>(&objectSize), sizeof(objectSize), &bytesRead, 0);
		if (status >= 0)
		{
			status = BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH,
				reinterpret_cast<PUCHAR>(&digestSize), sizeof(digestSize), &bytesRead, 0);
		}
		if (status >= 0 && digestSize == kSha256Size &&
			input.size() <= static_cast<size_t>((std::numeric_limits<ULONG>::max)()))
		{
			hashObject.resize(objectSize);
			status = BCryptCreateHash(algorithm, &hash, hashObject.data(), objectSize,
				NULL, 0, 0);
		}
		if (status >= 0)
		{
			status = BCryptHashData(hash, const_cast<PUCHAR>(input.data()),
				static_cast<ULONG>(input.size()), 0);
		}
		if (status >= 0)
		{
			status = BCryptFinishHash(hash, digest, static_cast<ULONG>(kSha256Size), 0);
		}

		if (hash != NULL)
		{
			BCryptDestroyHash(hash);
		}
		BCryptCloseAlgorithmProvider(algorithm, 0);
		return status >= 0;
	}

	void AppendBytes(std::vector<BYTE>& destination, const void* data, size_t size)
	{
		const BYTE* first = static_cast<const BYTE*>(data);
		destination.insert(destination.end(), first, first + size);
	}
}

int HWID_Get(char* output, size_t outputSize)
{
	static const char kHardwareUuidTag[] = "LAST-FIREWALL-HWID-V1|SMBIOS-UUID|";
	static const char kMachineGuidTag[] = "LAST-FIREWALL-HWID-V1|WINDOWS-MACHINE-GUID|";
	static const char hexDigits[] = "0123456789ABCDEF";
	std::vector<BYTE> source;
	std::vector<BYTE> uuid;
	BYTE digest[kSha256Size] = {};

	if (output == NULL || outputSize < HWID_HEX_LENGTH + 1)
	{
		return 0;
	}
	output[0] = '\0';

	if (GetSmbiosSystemUuid(uuid))
	{
		AppendBytes(source, kHardwareUuidTag, sizeof(kHardwareUuidTag) - 1);
		AppendBytes(source, uuid.data(), uuid.size());
	}
	else
	{
		std::wstring machineGuid;
		if (!GetWindowsMachineGuid(machineGuid))
		{
			return 0;
		}
		AppendBytes(source, kMachineGuidTag, sizeof(kMachineGuidTag) - 1);
		AppendBytes(source, machineGuid.data(), machineGuid.size() * sizeof(wchar_t));
	}

	if (!Sha256(source, digest))
	{
		return 0;
	}

	for (size_t i = 0; i < kSha256Size; ++i)
	{
		output[i * 2] = hexDigits[digest[i] >> 4];
		output[i * 2 + 1] = hexDigits[digest[i] & 0x0F];
	}
	output[HWID_HEX_LENGTH] = '\0';
	return 1;
}
