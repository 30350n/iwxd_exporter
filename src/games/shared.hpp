#pragma once

namespace shared
{
	extern void unpackPackedTexCoords(float unpacked[2], const uint32_t packed);

	extern void unpackPackedUnitVec_A(float unpacked[3], const uint32_t packed);
	extern void unpackPackedUnitVec_B(float unpacked[3], const uint32_t packed);
	extern void unpackPackedUnitVec_C(float unpacked[3], const uint32_t packed);
}