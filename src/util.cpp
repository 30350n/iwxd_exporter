#include "stdafx.hpp"

#define VA_BUFFER_COUNT		4
#define VA_BUFFER_SIZE		4096

static char g_vaBuffer[VA_BUFFER_COUNT][VA_BUFFER_SIZE];
static int g_vaNextBufferIndex = 0;

namespace Util
{
	bool pointerCompare(const void* a, const void* b)
	{
		return (uintptr_t)a < (uintptr_t)b;
	}

	char* va(const char* fmt, ...)
	{
		va_list ap;
		char* dest = &g_vaBuffer[g_vaNextBufferIndex][0];
		g_vaNextBufferIndex = (g_vaNextBufferIndex + 1) % VA_BUFFER_COUNT;
		va_start(ap, fmt);
		vsprintf_s(dest, VA_BUFFER_SIZE, fmt, ap);
		va_end(ap);
		return dest;
	}

	void createDirectoryRec(std::string directory)
	{
		size_t seperator = directory.find_last_of("\\");

		if (seperator != std::string::npos)
		{
			std::string subDirectory = directory.substr(0, seperator);
			createDirectoryRec(subDirectory);
		}

		CreateDirectoryA(directory.c_str(), NULL);
	}

	void matrixToEuler(float matrix[3][3], float* euler)
	{
		euler[0] = atan2(matrix[1][2], matrix[2][2]);
		euler[1] = atan2(-matrix[0][2], sqrt(pow(matrix[1][2], 2) + pow(matrix[2][2], 2)));
		euler[2] = atan2(matrix[0][1], matrix[0][0]);
	}

	// from stackoverflow

	float half2float(const uint16_t s)
	{
		uint32_t t1;
		uint32_t t2;
		uint32_t t3;

		t1 = s & 0x7fff;						// Non-sign bits
		t2 = s & 0x8000;						// Sign bit
		t3 = s & 0x7c00;						// Exponent

		t1 <<= 13;                              // Align mantissa on MSB
		t2 <<= 16;                              // Shift sign bit into position

		t1 += 0x38000000;                       // Adjust bias

		t1 = (t3 == 0 ? 0 : t1);                // Denormals-as-zero

		t1 |= t2;                               // Re-insert sign bit

		return reinterpret_cast<float&>(t1);
	};

	void unpackPackedTexCoords(float* unpacked, uint32_t packed)
	{
		uint16_t* data = (uint16_t*)&packed;

		unpacked[0] = half2float(data[1]);
		unpacked[1] = 1.0f - half2float(data[0]);
	}

	// taken from wraith

	void unpackPackedUnitVec_A(float* unpacked, uint32_t packed)
	{
		uint8_t* data = (uint8_t*)&packed;

		float scale = (float)(data[3] + 192.0f) / 32385.0f;

		unpacked[0] = (float)(data[0] - 127.0f) * scale;
		unpacked[1] = (float)(data[1] - 127.0f) * scale;
		unpacked[2] = (float)(data[2] - 127.0f) * scale;

		//printf("A: scale: %g, vector: %g %g %g\n", scale, unpacked[0], unpacked[1], unpacked[2]);
	}

	void unpackPackedUnitVec_B(float* unpacked, uint32_t packed)
	{
		uint32_t x = (((packed >>  0) & 0x3FF) - 2 * ((packed >>  0) & 0x200) + 0x40400000);
		uint32_t y = (((packed >> 10) & 0x3FF) - 2 * ((packed >> 10) & 0x200) + 0x40400000);
		uint32_t z = (((packed >> 20) & 0x3FF) - 2 * ((packed >> 20) & 0x200) + 0x40400000);

		unpacked[0] = (reinterpret_cast<float&>(x) - 3.0f) * 8208.0312f;
		unpacked[1] = (reinterpret_cast<float&>(y) - 3.0f) * 8208.0312f;
		unpacked[2] = (reinterpret_cast<float&>(z) - 3.0f) * 8208.0312f;

		//printf("B: vector: %g %g %g\n", unpacked[0], unpacked[1], unpacked[2]);
	}

	void unpackPackedUnitVec_C(float* unpacked, uint32_t packed)
	{
		unpacked[0] = (float)((packed >>  0) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		unpacked[1] = (float)((packed >> 10) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		unpacked[2] = (float)((packed >> 20) & 0x3FF) / 1023.0f * 2.0f - 1.0f;

		//printf("B: vector: %g %g %g\n", unpacked[0], unpacked[1], unpacked[2]);
	}
}