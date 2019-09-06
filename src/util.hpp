#pragma once

#define PI 3.14159265359f

namespace Util
{
	extern bool pointerCompare(const void* a, const void* b);
	extern char* va(const char* fmt, ...);
	void createDirectoryRec(std::string directory);
	extern void matrixToEuler(float matrix[3][3], float* euler);

	extern void unpackPackedTexCoords(float* unpacked, uint32_t packed);
	extern void unpackPackedUnitVec_A(float* unpacked, uint32_t packed);
	extern void unpackPackedUnitVec_B(float* unpacked, uint32_t packed);
	extern void unpackPackedUnitVec_C(float* unpacked, uint32_t packed);

	template<typename T>
	static T SwapEndian(T value)
	{
		T result;
		char* src = reinterpret_cast<char*>(&value);
		char* dst = reinterpret_cast<char*>(&result);

		for (int i = 0; i < sizeof(T); i++)
			dst[i] = src[sizeof(T) - i - 1];

		return result;
	}

	template<typename T>
	static void write(std::ofstream& file, T value)
	{
		//value = SwapEndian<T>(value);
		file.write(reinterpret_cast<char*>(&value), sizeof(T));
	}

	template<>
	static void write(std::ofstream& file, std::string string)
	{
		file.write(string.c_str(), string.size() + 1);
	}
}