#include "../stdafx.hpp"
#include "shared.hpp"

namespace shared
{
	Vector2 unpackPackedTexCoords(const uint32_t packed)
	{
		Vector2 result;

		uint16_t* data = (uint16_t*)&packed;

		result[0] = util::half2float(data[1]);
		result[1] = 1.0f - util::half2float(data[0]);

		return result;
	}

	// https://github.com/dtzxporter/WraithXArchon/blob/master/src/WraithXCOD/CoDXModelTranslator.cpp

	Vector3 unpackPackedUnitVec_A(const uint32_t packed)
	{
		Vector3 result;

		uint8_t* data = (uint8_t*)& packed;
		float scale = (float)(data[3] + 192.0f) / 32385.0f;

		result[0] = (float)(data[0] - 127.0f) * scale;
		result[1] = (float)(data[1] - 127.0f) * scale;
		result[2] = (float)(data[2] - 127.0f) * scale;

		return result;
	}

	Vector3 unpackPackedUnitVec_B(const uint32_t packed)
	{
		Vector3 result;

		uint32_t x = (((packed >> 0) & 0x3FF) - 2 * ((packed >> 0) & 0x200) + 0x40400000);
		uint32_t y = (((packed >> 10) & 0x3FF) - 2 * ((packed >> 10) & 0x200) + 0x40400000);
		uint32_t z = (((packed >> 20) & 0x3FF) - 2 * ((packed >> 20) & 0x200) + 0x40400000);

		result[0] = (reinterpret_cast<float&>(x) - 3.0f) * 8208.0312f;
		result[1] = (reinterpret_cast<float&>(y) - 3.0f) * 8208.0312f;
		result[2] = (reinterpret_cast<float&>(z) - 3.0f) * 8208.0312f;

		return result;
	}

	Vector3 unpackPackedUnitVec_C(const uint32_t packed)
	{
		Vector3 result;

		result[0] = (float)((packed >> 0) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		result[1] = (float)((packed >> 10) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		result[2] = (float)((packed >> 20) & 0x3FF) / 1023.0f * 2.0f - 1.0f;

		return result;
	}
}