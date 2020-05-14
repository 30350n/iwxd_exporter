#pragma once

namespace math
{
	constexpr float PI = 3.14159265359f;
	constexpr float EQ_DIST_THRESHOLD = 0.001f;

	extern float degrees(const float rad);
	extern float radians(const float deg);

	struct Vector2;
	struct Vector3;
	struct Vector4;
	struct Matrix3x3;
	struct Matrix4x4;

	struct Vector2
	{
		float data[2];

		Vector2() = default;
		Vector2(const float* vec);

		float operator[](unsigned int index) const;
		float& operator[](unsigned int index);
		friend Vector2 operator+(const Vector2& lhs, const Vector2& rhs);
		Vector2 operator-(const Vector2& rhs) const;
		bool operator==(const Vector2& rhs) const;

		void write(std::ofstream& file);
	};

	struct Vector3
	{
		float data[3];

		Vector3() = default;
		Vector3(const float* vec);
		static Vector3 degrees(const Vector3& rad);
		static Vector3 radians(const Vector3& deg);

		float operator[](unsigned int index) const;
		float& operator[](unsigned int index);
		friend Vector3 operator+(const Vector3& lhs, const Vector3& rhs);
		Vector3 operator-(const Vector3& rhs) const;
		bool operator==(const Vector3& rhs) const;

		void write(std::ofstream& file);
	};

	struct Vector4
	{
		float data[4];

		Vector4() = default;
		Vector4(const float* vec);

		float operator[](unsigned int index) const;
		float& operator[](unsigned int index);
	};

	struct Matrix3x3
	{
		Vector3 data[3];

		Matrix3x3();
		Matrix3x3(const float mat[3][3]);

		Matrix4x4 to4x4() const;
		static Matrix3x3 fromEuler(const Vector3& euler);
		static Matrix3x3 fromQuaternion(const Vector4& quaternion);
		static Vector3 toEuler(const Matrix3x3& matrix);

		Vector3 operator[](unsigned int index) const;
		Vector3& operator[](unsigned int index);
		Matrix3x3& operator=(Matrix3x3 other);
		friend Matrix3x3 operator*(const Matrix3x3& lhs, const Matrix3x3& rhs);

		void transpose();
		Matrix3x3 transposed() const;
	};

	struct Matrix4x4
	{
		Vector4 data[4];

		Matrix4x4();;
		Matrix4x4(const Vector3& pos, const Vector3& euler);
		Matrix4x4(const Vector3& pos, const Vector4& quaternion);

		Matrix3x3 to3x3() const;
		void deconstruct(Vector3& pos, Vector3& euler) const;
		void setTranslation(const Vector3& pos);

		Vector4 operator[](unsigned int index) const;
		Vector4& operator[](unsigned int index);
		Matrix4x4& operator=(const Matrix4x4& other);
		friend Matrix4x4 operator*(const Matrix4x4& lhs, const Matrix4x4& rhs);

		void invert();
		Matrix4x4 inverted() const;

		void transpose();
		Matrix4x4 transposed() const;
	};
}