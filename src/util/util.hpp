#pragma once

#include "math.hpp"
using namespace math;

namespace util
{
	const uint32_t MIB_IN_BYTES = 1048576;

	extern std::string sanitized(const std::string& string);
	
	extern Matrix4x4 MatrixFromCodData(const Vector3& pos, const Matrix3x3& matrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix, const Matrix4x4& parentWorldMatrix, const Matrix4x4& parentRestMatrix);

	// TODO: (re)move this?
	extern Vector3 cameraMatrixToEuler(const Matrix3x3& matrix);
	extern Vector3 quaternionToEulerXModelBone(const Vector4& quaternion);

	extern float half2float(const uint16_t s);

	extern inline uint64_t getHWID();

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

	template<typename T>
	static T read(std::ifstream& file)
	{
		T result;
		file.read((char*)&result, sizeof(T));
		return result;
	}

	template<>
	static std::string read(std::ifstream& file)
	{
		std::string result;
		while (true)
		{
			char c;
			file.read(&c, 1);

			if (c == 0 || file.eof())
			{
				break;
			}

			result += c;
		}
		
		return result;
	}
}