#pragma once

#include "math.hpp"
using namespace math;

namespace util
{
	extern std::string va(const std::string fmt, ...);
	void createDirectoryRec(const std::string directory);
	
	extern Matrix4x4 MatrixFromCodData(const Vector3& pos, const Matrix3x3& matrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix, const Matrix4x4& parentWorldMatrix, const Matrix4x4& parentRestMatrix);

	extern void cameraMatrixToEuler(const float matrix[3][3], float euler[3]);
	extern void matrixToEuler(const float matrix[3][3], float euler[3]);
	extern void quaternionToEulerXModelBone(const Vector4& quaternion, Vector3& euler);

	extern bool pointerCompare(const void* a, const void* b);
	extern float half2float(const uint16_t s);

	template<typename T>
	static void write(std::ofstream& file, T value)
	{
		file.write(reinterpret_cast<char*>(&value), sizeof(T));
	}

	template<>
	static void write(std::ofstream& file, std::string string)
	{
		file.write(string.c_str(), (std::streamsize)string.size() + 1);
	}
}