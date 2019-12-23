#include "../stdafx.hpp"
#include "shared.hpp"

namespace shared
{
	void unpackPackedTexCoords(float unpacked[2], const uint32_t packed)
	{
		uint16_t* data = (uint16_t*)&packed;

		unpacked[0] = util::half2float(data[1]);
		unpacked[1] = 1.0f - util::half2float(data[0]);
	}

	// https://github.com/dtzxporter/WraithXArchon/blob/master/src/WraithXCOD/CoDXModelTranslator.cpp

	void unpackPackedUnitVec_A(float* unpacked, const uint32_t packed)
	{
		uint8_t* data = (uint8_t*)& packed;

		float scale = (float)(data[3] + 192.0f) / 32385.0f;

		unpacked[0] = (float)(data[0] - 127.0f) * scale;
		unpacked[1] = (float)(data[1] - 127.0f) * scale;
		unpacked[2] = (float)(data[2] - 127.0f) * scale;
	}

	void unpackPackedUnitVec_B(float* unpacked, const uint32_t packed)
	{
		uint32_t x = (((packed >> 0) & 0x3FF) - 2 * ((packed >> 0) & 0x200) + 0x40400000);
		uint32_t y = (((packed >> 10) & 0x3FF) - 2 * ((packed >> 10) & 0x200) + 0x40400000);
		uint32_t z = (((packed >> 20) & 0x3FF) - 2 * ((packed >> 20) & 0x200) + 0x40400000);

		unpacked[0] = (reinterpret_cast<float&>(x) - 3.0f) * 8208.0312f;
		unpacked[1] = (reinterpret_cast<float&>(y) - 3.0f) * 8208.0312f;
		unpacked[2] = (reinterpret_cast<float&>(z) - 3.0f) * 8208.0312f;
	}

	void unpackPackedUnitVec_C(float* unpacked, const uint32_t packed)
	{
		unpacked[0] = (float)((packed >> 0) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		unpacked[1] = (float)((packed >> 10) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		unpacked[2] = (float)((packed >> 20) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
	}
}