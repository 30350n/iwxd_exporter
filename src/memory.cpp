#include "stdafx.hpp"
#include "memory.hpp"

bool memory::findPatterns(HMODULE hModule, std::map<uintptr_t*, pattern_t> patterns)
{
	size_t size = patterns.size();

	std::vector<std::vector<patternByte>> bytePatterns;
	bytePatterns.resize(size);

	size_t i = 0;
	for (auto pattern : patterns)
	{
		std::stringstream stream(pattern.second.patternString);
		std::string current;
		while (std::getline(stream, current, ' '))
		{
			if (current == "??")
			{
				bytePatterns[i].push_back({ true, 0 });
			}
			else
			{
				bytePatterns[i].push_back({ false, (uint8_t)std::stoi(current, nullptr, 16) });
			}
		}

		i++;
	}

	PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
	PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)((uintptr_t)dosHeader + dosHeader->e_lfanew);
	
	uintptr_t codeBase = ntHeaders->OptionalHeader.ImageBase + ntHeaders->OptionalHeader.BaseOfCode;
	uintptr_t codeSize = ntHeaders->OptionalHeader.SizeOfCode;

	std::vector<size_t> counts;
	counts.resize(size);

	for (uintptr_t offset = 0; offset < codeSize; offset++)
	{
		size_t i = 0;
		for (auto pattern : patterns)
		{
			uintptr_t& count = counts[i];
			std::vector<patternByte>& bytePattern = bytePatterns[i];

			if (count < bytePattern.size())
			{
				if (bytePattern[count].ignore || bytePattern[count].value == *(uint8_t*)(codeBase + offset))
				{
					count++;

					if (count == bytePattern.size())
					{
						*pattern.first = codeBase + offset - count + pattern.second.offset;
					}
				}
				else
				{
					count = 0;
				}
			}

			i++;
		}
	}

	for (size_t i = 0; i < size; i++)
	{
		if (counts[i] < bytePatterns[i].size())
		{
			return false;
		}
	}

	return true;
}

void memory::writeJump(void* from, uintptr_t size, void* to)
{
	uintptr_t op1 = (uintptr_t)to - (uintptr_t)from - jmp_size;
	
	DWORD oldProtect;
	VirtualProtect(from, size, PAGE_EXECUTE_READWRITE, &oldProtect);

	*(uint8_t*)from = jmp_opcode;
	*(uintptr_t*)((uintptr_t)from + 1) = op1;

	for (uintptr_t i = jmp_size; i < size; i++)
	{
		*(uint8_t*)((uintptr_t)from + i) = nop_opcode;
	}

	DWORD dummy;
	VirtualProtect(from, size, oldProtect, &dummy);
}

void* memory::detourFunction(void* function, uintptr_t size, void* hook)
{
	uintptr_t detourSize = size + jmp_size;

	void* detour = VirtualAlloc(nullptr, detourSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);

	// copy the bytes which will be overwritten
	memcpy_s(detour, detourSize, function, size); 

	// jump back from the detour to the original function
	writeJump((void*)((uintptr_t)detour + size), jmp_size, (void*)((uintptr_t)function + size));

	DWORD dummy;
	VirtualProtect(detour, detourSize, PAGE_EXECUTE_READ, &dummy);

	// write the jump to the hook
	writeJump(function, size, hook);

	return detour;
}

void memory::restoreFunction(void* function, uintptr_t size, void* detour)
{
	memcpy_s(function, size, detour, size);
	VirtualFree(detour, size + jmp_size, MEM_RELEASE);
}
