#include <stdafx.hpp>
#include "memory.hpp"

uintptr_t memory::findPattern(HMODULE hModule, pattern_t pattern)
{
	std::vector<patternByte> bytePattern;

	std::stringstream stream(pattern.patternString);
	std::string currentByte;
	while (std::getline(stream, currentByte, ' '))
	{
		if (currentByte == "??")
		{
			bytePattern.push_back({ true, 0 });
		}
		else
		{
			bytePattern.push_back({ false, (uint8_t)std::stoi(currentByte, nullptr, 16) });
		}
	}

	PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
	PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)((uintptr_t)dosHeader + dosHeader->e_lfanew);

	uintptr_t codeBase = ntHeaders->OptionalHeader.ImageBase + ntHeaders->OptionalHeader.BaseOfCode;
	uintptr_t codeSize = ntHeaders->OptionalHeader.SizeOfCode;

	uintptr_t result = pattern.guess;

	for (size_t i = 0; i < bytePattern.size(); i++)
	{
		if (bytePattern[i].value != *(uint8_t*)(pattern.guess - pattern.offset + i) && !bytePattern[i].ignore)
		{
			result = 0;
			break;
		}
	}

	if (!result)
	{
		for (uintptr_t offset = 0; offset < codeSize - (bytePattern.size() - 1); offset++)
		{
			bool found = true;
			for (size_t i = 0; i < bytePattern.size(); i++)
			{
				if (*(uint8_t*)(codeBase + offset + i) != bytePattern[i].value && !bytePattern[i].ignore)
				{
					found = false;
					break;
				}
			}

			if (found)
			{
#ifdef _DEBUG
				printf("%s 0x%X\n", pattern.patternString.c_str(), codeBase + offset + pattern.offset);
#endif
				result = codeBase + offset + pattern.offset;
				break;
			}
		}
	}

	if (pattern.dereference && result != 0)
	{
		result = *(uintptr_t*)result;
	}

	return result;
}

void memory::writeJump(void* from, uintptr_t size, void* to)
{
	uintptr_t op1 = (uintptr_t)to - (uintptr_t)from - JMP_SIZE;
	
	DWORD oldProtect;
	VirtualProtect(from, size, PAGE_EXECUTE_READWRITE, &oldProtect);

	*(uint8_t*)from = JMP_OPCODE;
	*(uintptr_t*)((uintptr_t)from + 1) = op1;

	for (uintptr_t i = JMP_SIZE; i < size; i++)
	{
		*(uint8_t*)((uintptr_t)from + i) = NOP_OPCODE;
	}

	DWORD dummy;
	VirtualProtect(from, size, oldProtect, &dummy);
}

void* memory::detourFunction(void* function, uintptr_t size, void* hook)
{
	uintptr_t detourSize = size + JMP_SIZE;

	void* detour = VirtualAlloc(nullptr, detourSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);

	// copy the bytes which will be overwritten
	memcpy_s(detour, detourSize, function, size); 

	// jump back from the detour to the original function
	writeJump((void*)((uintptr_t)detour + size), JMP_SIZE, (void*)((uintptr_t)function + size));

	DWORD dummy;
	VirtualProtect(detour, detourSize, PAGE_EXECUTE_READ, &dummy);

	// write the jump to the hook
	writeJump(function, size, hook);

	return detour;
}

void memory::restoreFunction(void* function, uintptr_t size, void* detour)
{
	DWORD oldProtect;
	VirtualProtect(function, size, PAGE_EXECUTE_READWRITE, &oldProtect);

	memcpy_s(function, size, detour, size);

	DWORD dummy;
	VirtualProtect(function, size, oldProtect, &dummy);

	VirtualFree(detour, size + JMP_SIZE, MEM_RELEASE);
}
