#pragma once

namespace memory
{
	struct pattern_t
	{
		uintptr_t guess;
		std::string patternString;
		uintptr_t offset;
		bool dereference;
		bool essential;
	};

	struct patternByte
	{
		bool ignore;
		uint8_t value;
	};

	constexpr uintptr_t JMP_SIZE = 1 + sizeof(void*); // 5 on x86 windows machines
	constexpr uint8_t JMP_OPCODE = 0xE9;
	extern constexpr uint8_t NOP_OPCODE = 0x90;
	extern constexpr uint8_t RETURN_OPCODE = 0xC3;

	void writeJump(void* from, uintptr_t size, void* to);
	extern uintptr_t findPattern(HMODULE hModule, pattern_t pattern);
	extern void* detourFunction(void* function, uintptr_t size, void* hook);
	extern void restoreFunction(void* function, uintptr_t size, void* hook);
}