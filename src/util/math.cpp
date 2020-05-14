#include <cstring>
#include <cmath>
#include <fstream>
#include "math.hpp"


namespace math
{
	float degrees(const float rad)
	{
		return rad * 180 / PI;
	}

	float radians(const float deg)
	{
		return deg * PI / 180;
	}

	Vector2::Vector2(const float* vec)
	{
		memcpy_s(this->data, sizeof(this->data), vec, sizeof(float) * 2);
	}

	float Vector2::operator[](unsigned int index) const
	{
		return this->data[index];
	}

	float& Vector2::operator[](unsigned int index)
	{
		return this->data[index];
	}

	Vector2 operator+(const Vector2& lhs, const Vector2& rhs)
	{
		Vector2 result;

		result[0] = lhs[0] + rhs[0];
		result[1] = lhs[1] + rhs[1];

		return result;
	}

	Vector2 Vector2::operator-(const Vector2& rhs) const
	{
		Vector2 result;

		result.data[0] = this->data[0] - rhs.data[0];
		result.data[1] = this->data[1] - rhs.data[1];

		return result;
	}

	bool Vector2::operator==(const Vector2& rhs) const
	{
		Vector2 diff = *this - rhs;
		float distance = std::powf(diff.data[0], 2) + std::powf(diff.data[1], 2);
		return distance < EQ_DIST_THRESHOLD;
	}

	void Vector2::write(std::ofstream& file)
	{
		file.write(reinterpret_cast<char*>(&this->data), sizeof(this->data));
	}

	Vector3::Vector3(const float* vec)
	{
		memcpy_s(this->data, sizeof(this->data), vec, sizeof(float) * 3);
	}

	Vector3 Vector3::degrees(const Vector3& rad)
	{
		Vector3 result;

		result[0] = math::degrees(rad[0]);
		result[1] = math::degrees(rad[1]);
		result[2] = math::degrees(rad[2]);

		return result;
	}

	Vector3 Vector3::radians(const Vector3& deg)
	{
		Vector3 result;

		result[0] = math::radians(deg[0]);
		result[1] = math::radians(deg[1]);
		result[2] = math::radians(deg[2]);

		return result;
	}

	float Vector3::operator[](unsigned int index) const
	{
		return this->data[index];
	}

	float& Vector3::operator[](unsigned int index)
	{
		return this->data[index];
	}

	Vector3 operator+(const Vector3& lhs, const Vector3& rhs)
	{
		Vector3 result;

		result[0] = lhs[0] + rhs[0];
		result[1] = lhs[1] + rhs[1];
		result[2] = lhs[2] + rhs[2];

		return result;
	}

	Vector3 Vector3::operator-(const Vector3& rhs) const
	{
		Vector3 result;

		result.data[0] = this->data[0] - rhs.data[0];
		result.data[1] = this->data[1] - rhs.data[1];
		result.data[2] = this->data[2] - rhs.data[2];

		return result;
	}

	bool Vector3::operator==(const Vector3& rhs) const
	{
		Vector3 diff = *this - rhs;
		float distance = std::powf(diff.data[0], 2) + std::powf(diff.data[1], 2) + std::powf(diff.data[2], 2);
		return distance < EQ_DIST_THRESHOLD;
	}

	void Vector3::write(std::ofstream& file)
	{
		file.write(reinterpret_cast<char*>(&this->data), sizeof(this->data));
	}

	Vector4::Vector4(const float* vec)
	{
		memcpy_s(this->data, sizeof(this->data), vec, sizeof(float) * 4);
	}

	float Vector4::operator[](unsigned int index) const
	{
		return this->data[index];
	}

	float& Vector4::operator[](unsigned int index)
	{
		return this->data[index];
	}

	Matrix3x3::Matrix3x3()
	{
		memset(this->data, 0, sizeof(this->data));
		(*this)[0][0] = 1.0f;
		(*this)[1][1] = 1.0f;
		(*this)[2][2] = 1.0f;
	}

	Matrix3x3::Matrix3x3(const float mat[3][3])
	{
		memcpy_s((*this)[0].data, sizeof((*this)[0].data), mat[0], sizeof(float) * 3);
		memcpy_s((*this)[1].data, sizeof((*this)[1].data), mat[1], sizeof(float) * 3);
		memcpy_s((*this)[2].data, sizeof((*this)[2].data), mat[2], sizeof(float) * 3);
	}

	Matrix4x4 Matrix3x3::to4x4() const
	{
		Matrix4x4 result = Matrix4x4();

		memcpy_s(result[0].data, sizeof(result[0]), (*this)[0].data, sizeof((*this)[0]));
		memcpy_s(result[1].data, sizeof(result[1]), (*this)[1].data, sizeof((*this)[1]));
		memcpy_s(result[2].data, sizeof(result[2]), (*this)[2].data, sizeof((*this)[2]));

		return result;
	}

	Matrix3x3 Matrix3x3::fromEuler(const Vector3& euler)
	{
		double c1 = cos(euler[0]);
		double s1 = sin(euler[0]);
		double c2 = cos(euler[1]);
		double s2 = sin(euler[1]);
		double c3 = cos(euler[2]);
		double s3 = sin(euler[2]);

		Matrix3x3 result;

		result[0][0] = (float)(c2 * c3);
		result[0][1] = (float)(s2 * s1 * c3 - c1 * s3);
		result[0][2] = (float)(s2 * c1 * c3 + s1 * s3);
		result[1][0] = (float)(c2 * s3);
		result[1][1] = (float)(s2 * s1 * s3 + c1 * c3);
		result[1][2] = (float)(s2 * c1 * s3 - s1 * c3);
		result[2][0] = (float)-s2;
		result[2][1] = (float)(c2 * s1);
		result[2][2] = (float)(c2 * c1);

		return result;
	}

	Matrix3x3 Matrix3x3::fromQuaternion(const Vector4& quaternion)
	{
		constexpr double sqrt2 = 1.41421356237;

		double q0 = sqrt2 * (double)quaternion[0];
		double q1 = sqrt2 * (double)quaternion[1];
		double q2 = sqrt2 * (double)quaternion[2];
		double q3 = sqrt2 * (double)quaternion[3];

		double qda = q0 * q1;
		double qdb = q0 * q2;
		double qdc = q0 * q3;
		double qaa = q1 * q1;
		double qab = q1 * q2;
		double qac = q1 * q3;
		double qbb = q2 * q2;
		double qbc = q2 * q3;
		double qcc = q3 * q3;

		Matrix3x3 result;

		result[0][0] = (float)(1.0 - qaa - qbb);
		result[1][0] = (float)(qda - qbc);
		result[2][0] = (float)(qdb + qac);

		result[0][1] = (float)(qda + qbc);
		result[1][1] = (float)(-1.0 + qaa + qcc);
		result[2][1] = (float)(-qdc + qab);

		result[0][2] = (float)(qdb - qac);
		result[1][2] = (float)(qdc + qab);
		result[2][2] = (float)(-1.0 + qbb + qcc);

		return result;
	}

	Vector3 Matrix3x3::toEuler(const Matrix3x3& matrix)
	{
		Vector3 result;

		result[0] = atan2(-matrix[2][1], -matrix[2][2]);
		result[1] = atan2(-matrix[2][0], -hypotf(matrix[0][0], matrix[1][0]));
		result[2] = atan2(-matrix[1][0], -matrix[0][0]);

		return result;
	}

	Vector3 Matrix3x3::operator[](unsigned int index) const
	{
		return this->data[index];
	}

	Vector3& Matrix3x3::operator[](unsigned int index)
	{
		return this->data[index];
	}

	Matrix3x3& Matrix3x3::operator=(Matrix3x3 other)
	{
		if (&other != this)
		{
			memcpy_s(this->data, sizeof(this->data), other.data, sizeof(other.data));
		}

		return *this;
	}

	Matrix3x3 operator*(const Matrix3x3& lhs, const Matrix3x3& rhs)
	{
		Matrix3x3 result;

		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				result[i][j] = 0;

				for (int k = 0; k < 3; k++)
				{
					result[i][j] += lhs[i][k] * rhs[k][j];
				}
			}
		}

		return result;
	}

	void Matrix3x3::transpose()
	{
		*this = this->transposed();
	}

	Matrix3x3 Matrix3x3::transposed() const
	{
		Matrix3x3 result;

		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				result[i][j] = (*this)[j][i];
			}
		}

		return result;
	}

	Matrix4x4::Matrix4x4()
	{
		memset(this->data, 0, sizeof(this->data));
		(*this)[0][0] = 1.0f;
		(*this)[1][1] = 1.0f;
		(*this)[2][2] = 1.0f;
		(*this)[3][3] = 1.0f;
	}

	Matrix4x4::Matrix4x4(const Vector3& pos, const Vector3& euler)
	{
		*this = Matrix3x3::fromEuler(euler).to4x4();
		this->setTranslation(pos);
		memset((*this)[3].data, 0, sizeof((*this)[3]));
		(*this)[3][3] = 1.0f;
	}

	Matrix4x4::Matrix4x4(const Vector3& pos, const Vector4& quaternion)
	{
		*this = Matrix3x3::fromQuaternion(quaternion).to4x4();
		this->setTranslation(pos);
		memset((*this)[3].data, 0, sizeof((*this)[3]));
		(*this)[3][3] = 1.0f;
	}

	Matrix3x3 Matrix4x4::to3x3() const
	{
		Matrix3x3 result;

		memcpy_s(result[0].data, sizeof(result[0]), (*this)[0].data, sizeof(float) * 3);
		memcpy_s(result[1].data, sizeof(result[1]), (*this)[1].data, sizeof(float) * 3);
		memcpy_s(result[2].data, sizeof(result[2]), (*this)[2].data, sizeof(float) * 3);

		return result;
	}

	void Matrix4x4::deconstruct(Vector3& pos, Vector3& euler) const
	{
		pos[0] = (*this)[0][3];
		pos[1] = (*this)[1][3];
		pos[2] = (*this)[2][3];

		euler = Matrix3x3::toEuler(this->to3x3());
	}

	void Matrix4x4::setTranslation(const Vector3& pos)
	{
		(*this)[0][3] = pos[0];
		(*this)[1][3] = pos[1];
		(*this)[2][3] = pos[2];
	}

	Vector4 Matrix4x4::operator[](unsigned int index) const
	{
		return this->data[index];
	}

	Vector4& Matrix4x4::operator[](unsigned int index)
	{
		return this->data[index];
	}

	Matrix4x4& Matrix4x4::operator=(const Matrix4x4& other)
	{
		if (&other != this)
		{
			memcpy_s(this->data, sizeof(this->data), other.data, sizeof(other.data));
		}

		return *this;
	}

	Matrix4x4 operator*(const Matrix4x4& lhs, const Matrix4x4& rhs)
	{
		Matrix4x4 result;

		for (int i = 0; i < 4; i++)
		{
			for (int j = 0; j < 4; j++)
			{
				result[i][j] = 0;

				for (int k = 0; k < 4; k++)
				{
					result[i][j] += lhs[i][k] * rhs[k][j];
				}
			}
		}

		return result;
	}

	void Matrix4x4::invert()
	{
		*this = this->inverted();
	}

	Matrix4x4 Matrix4x4::inverted() const // https://stackoverflow.com/questions/1148309/inverting-a-4x4-matrix
	{
		Matrix4x4 result;

		float* inv = (float*)result.data;
		float* m = (float*)this->data;

		inv[0]  =  m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
		inv[4]  = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
		inv[8]  =  m[4] * m[9]  * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
		inv[12] = -m[4] * m[9]  * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
		inv[1]  = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
		inv[5]  =  m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
		inv[9]  = -m[0] * m[9]  * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
		inv[13] =  m[0] * m[9]  * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
		inv[2]  =  m[1] * m[6]  * m[15] - m[1] * m[7]  * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7]  - m[13] * m[3] * m[6];
		inv[6]  = -m[0] * m[6]  * m[15] + m[0] * m[7]  * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7]  + m[12] * m[3] * m[6];
		inv[10] =  m[0] * m[5]  * m[15] - m[0] * m[7]  * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7]  - m[12] * m[3] * m[5];
		inv[14] = -m[0] * m[5]  * m[14] + m[0] * m[6]  * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6]  + m[12] * m[2] * m[5];
		inv[3]  = -m[1] * m[6]  * m[11] + m[1] * m[7]  * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9]  * m[2] * m[7]  + m[9]  * m[3] * m[6];
		inv[7]  =  m[0] * m[6]  * m[11] - m[0] * m[7]  * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8]  * m[2] * m[7]  - m[8]  * m[3] * m[6];
		inv[11] = -m[0] * m[5]  * m[11] + m[0] * m[7]  * m[9]  + m[4] * m[1] * m[11] - m[4] * m[3] * m[9]  - m[8]  * m[1] * m[7]  + m[8]  * m[3] * m[5];
		inv[15] =  m[0] * m[5]  * m[10] - m[0] * m[6]  * m[9]  - m[4] * m[1] * m[10] + m[4] * m[2] * m[9]  + m[8]  * m[1] * m[6]  - m[8]  * m[2] * m[5];

		float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];

		det = 1.0f / det;

		for (int i = 0; i < 16; i++)
			inv[i] = inv[i] * det;

		return result;
	}

	void Matrix4x4::transpose()
	{
		*this = this->transposed();
	}

	Matrix4x4 Matrix4x4::transposed() const
	{
		Matrix4x4 result;

		for (int i = 0; i < 4; i++)
		{
			for (int j = 0; j < 4; j++)
			{
				result[i][j] = (*this)[j][i];
			}
		}

		return result;
	}
}