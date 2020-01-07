#pragma once

namespace memory
{
	struct pattern_t
	{
		uintptr_t guess;
		std::string patternString;
		uintptr_t offset;
		bool dereference;
	};

	struct patternByte
	{
		bool ignore;
		uint8_t value;
	};

	constexpr uintptr_t jmp_size = 1 + sizeof(void*); // 5 on x86 windows machines
	constexpr uint8_t jmp_opcode = 0xE9;
	constexpr uint8_t nop_opcode = 0x90;

	void writeJump(void* from, uintptr_t size, void* to);
	extern void findPatterns(HMODULE hModule, std::map<uintptr_t*, pattern_t> patterns);
	extern void* detourFunction(void* function, uintptr_t size, void* hook);
	extern void restoreFunction(void* function, uintptr_t size, void* hook);
}