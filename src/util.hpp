#pragma once

#include "math.hpp"
using namespace math;

namespace util
{
	const uint32_t MIB_IN_BYTES = 1048576;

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

	class table
	{
		private:
			std::vector<std::string> data;

		public:
			size_t insert(std::string key)
			{
				auto it = std::find(data.begin(), data.end(), key);
				if (it == this->data.end())
				{
					this->data.push_back(key);
					return this->data.size() - 1;
				}
				else
				{
					return it - data.begin();
				}
			}

			std::string& operator[](size_t index)
			{
				return data[index];
			}

			std::string operator[](size_t index) const
			{
				return data[index];
			}

			auto begin() { return this->data.begin(); }
			auto begin() const { return this->data.begin(); }
			auto end() { return this->data.end(); }
			auto end() const { return this->data.end(); }

			auto size() const { return this->data.size(); }

			void clear()
			{
				this->data.clear();
			}
	};

	const size_t progress_bar_length = 40;
	const size_t progress_bar_name_length = 24;

	class progress_bar
	{
		private:
			size_t progress;
			size_t goal;
			size_t updateStep;

			std::string name;
			bool isHidden;

		public:
			progress_bar(size_t goal, std::string name)
			{
				this->progress = 0;
				this->goal = goal;
				this->updateStep = max(this->goal / 100, 1);

				this->name = name;
				this->name.insert(this->name.end(), progress_bar_name_length - this->name.size(), ' ');
				this->isHidden = false;
			}

			void update()
			{
				float t = (float)progress / (float)goal;
				std::string bar = "";
				for (size_t i = 0; i < progress_bar_length; i++)
				{
					if ((float)i / (float)progress_bar_length < t)
					{
						bar += '#';
					}
					else
					{
						bar += ' ';
					}
				}

				printf("\r    %s [%s] (%3d%%)  ", this->name.c_str(), bar.c_str(), min((int)(t * 100), 100));
			}

			void hide()
			{
				this->isHidden = true;
			}

			void end()
			{
				if (!this->isHidden)
				{
					printf("\r                                                                               ");
					printf("\r");
				}
			}

			progress_bar operator++(int)
			{
				if (this->progress++ % this->updateStep == 0 && !this->isHidden)
				{
					this->update();
				}

				return *this;
			}
	};
}