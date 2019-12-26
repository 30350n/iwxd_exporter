#pragma once

#include "math.hpp"
using namespace math;

namespace util
{
	extern std::string va(const std::string fmt, ...);
	
	extern Matrix4x4 MatrixFromCodData(const Vector3& pos, const Matrix3x3& matrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix, const Matrix4x4& parentWorldMatrix, const Matrix4x4& parentRestMatrix);

	extern void cameraMatrixToEuler(const float matrix[3][3], float euler[3]);
	extern void matrixToEuler(const float matrix[3][3], float euler[3]);
	extern Vector3 quaternionToEulerXModelBone(const Vector4& quaternion);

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

	template <typename T>
	class table
	{
	private:
		std::vector<T> data;

	public:
		size_t insert(T value)
		{
			auto iterator = std::find(this->data.begin(), this->data.end(), value);
			if (iterator != this->data.end())
			{
				return std::distance(this->data.begin(), iterator);
			}
			else
			{
				this->data.push_back(value);
				return this->data.size();
			}
		}

		T operator[](size_t index) const
		{
			return this->data[index];
		}

		T& operator[](size_t index)
		{
			return this->data[index];
		}

		size_t size()
		{
			return this->data.size();
		}

		auto begin()
		{
			return this->data.begin();
		}

		auto end()
		{
			return this->data.end();
		}
	};
}