#pragma once

#include "math.hpp"
using namespace math;

namespace util
{
	extern std::string va(const char* fmt, ...);
	extern std::string sanitized(const std::string& string);
	
	extern Matrix4x4 MatrixFromCodData(const Vector3& pos, const Matrix3x3& matrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix);
	extern Matrix4x4 WorldToPose(const Matrix4x4& objWorldMatrix, const Matrix4x4& boneWorldMatrix, const Matrix4x4& boneRestMatrix, const Matrix4x4& parentWorldMatrix, const Matrix4x4& parentRestMatrix);

	extern Vector3 cameraMatrixToEuler(const Matrix3x3& matrix);
	extern Vector3 matrixToEuler(const Matrix3x3& matrix);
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
		string = sanitized(string);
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

	class table
	{
		private:
			std::map<std::string, size_t> data;
			size_t size = 0;

		public:
			size_t insert(std::string key)
			{
				auto iter = this->data.find(key);

				if (iter == this->data.end())
				{
					this->data.insert(std::make_pair(key, size));
					size++;

					return size - 1;
				}
				else
				{
					return iter->second;
				}
			}

			std::vector<std::string> getKeys()
			{
				typedef std::pair<std::string, size_t> map_element_t;

				std::vector<map_element_t> sortedData;
				sortedData.reserve(this->data.size());
				std::copy(this->data.begin(), this->data.end(), std::back_inserter(sortedData));
				std::sort(sortedData.begin(), sortedData.end(), [](map_element_t & a, map_element_t & b) { return a.second < b.second; });

				std::vector<std::string> result;
				for (auto element : sortedData)
				{
					result.push_back(element.first);
				}

				return result;
			}

			void clear()
			{
				this->data.clear();
				this->size = 0;
			}
	};
}