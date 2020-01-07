#pragma once

namespace shared
{
	extern Vector2 unpackPackedTexCoords(const uint32_t packed);

	extern Vector3 unpackPackedUnitVec_A(const uint32_t packed);
	extern Vector3 unpackPackedUnitVec_B(const uint32_t packed);
	extern Vector3 unpackPackedUnitVec_C(const uint32_t packed);
}