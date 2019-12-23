#include "stdafx.hpp"

namespace util
{
	std::string va(const std::string format, ...)
	{
		constexpr int VA_BUFFER_SIZE = 4096;
		static char buffer[VA_BUFFER_SIZE];

		va_list args;
		va_start(args, format);
		vsprintf_s(buffer, VA_BUFFER_SIZE, format.c_str(), args);
		va_end(args);

		return buffer;
	}

	void createDirectoryRec(const std::string directory)
	{
		size_t seperator = max(max(directory.find_last_of("\\"), directory.find_last_of("//")), directory.find_last_of("/"));

		if (seperator != std::string::npos)
		{
			std::string subDirectory = directory.substr(0, seperator);
			createDirectoryRec(subDirectory);
		}

		CreateDirectoryA(directory.c_str(), NULL);
	}

	Matrix4x4 MatrixFromCodData(const Vector3& pos, const Matrix3x3& matrix)
	{
		Matrix4x4 result;

		result = matrix.transposed().to4x4();

		result.data[0][3] = pos.data[0];
		result.data[1][3] = pos.data[1];
		result.data[2][3] = pos.data[2];

		return result;
	}

	Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix)
	{
		Matrix4x4 boneLocalMatrix = objWorldMatrix.inverted() * boneWorldMatrix;
		return boneRestMatrix.inverted()* boneLocalMatrix;
	}

	Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix, const Matrix4x4& parentWorldMatrix, const Matrix4x4& parentRestMatrix)
	{
		const Matrix4x4 parentSpaceRestMatrix = parentRestMatrix.inverted() * boneRestMatrix;
		const Matrix4x4 currentLocalRestMatrix = parentWorldMatrix * parentSpaceRestMatrix;
		const Matrix4x4 bonePoseMatrix = currentLocalRestMatrix.inverted() * boneWorldMatrix;
		return bonePoseMatrix;
	}

	void cameraMatrixToEuler(const float matrix[3][3], float euler[3])
	{
		euler[0] = -atan2(-matrix[0][2], hypotf(matrix[1][2], matrix[2][2]));
		euler[1] = atan2(matrix[1][2], matrix[2][2]);
		euler[2] = atan2(matrix[0][0], -matrix[0][1]);
	}

	void matrixToEuler(const float matrix[3][3], float euler[3])
	{
		euler[0] = atan2(matrix[1][2], matrix[2][2]);
		euler[1] = atan2(-matrix[0][2], hypotf(matrix[1][2], matrix[2][2]));
		euler[2] = atan2(matrix[0][1], matrix[0][0]);
	}

	void quaternionToEulerXModelBone(const Vector4& quaternion, Vector3& euler) // https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles
	{
		double x = -quaternion.data[0];
		double y = -quaternion.data[1];
		double z = -quaternion.data[2];
		double w = quaternion.data[3];

		// roll (x-axis rotation)
		double sinr_cosp = 2.0 * (w * x + y * z);
		double cosr_cosp = 1.0 - 2.0 * (x * x + y * y);
		euler.data[0] = (float)atan2(sinr_cosp, cosr_cosp);

		// pitch (y-axis rotation)
		double sinp = 2.0 * (w * y - z * x);
		if (fabs(sinp) >= 1)
			euler.data[1] = (float)copysign(3.1415926 / 2, sinp); // use 90 degrees if out of range
		else
			euler.data[1] = (float)asin(sinp);

		// yaw (z-axis rotation)
		double siny_cosp = 2.0 * (w * z + x * y);
		double cosy_cosp = 1.0 - 2.0 * (y * y + z * z);
		euler.data[2] = (float)atan2(siny_cosp, cosy_cosp);
	}

	bool pointerCompare(const void* a, const void* b)
	{
		return (uintptr_t)a < (uintptr_t)b;
	}

	float half2float(const uint16_t s) // stackoverflow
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
	}
}