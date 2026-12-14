#ifndef PMR_MATRIX_H
#define PMR_MATRIX_H

#include "pmr/Vector.h"

class __declspec(align(16)) Matrix_Base
{
public:
    float m[4][4];

    Matrix_Base() {}
    Matrix_Base(const Quaternion& q);
    Matrix_Base(const Quaternion& q, const float scale);

    void FromQuaternion_(const Quaternion& q, const float scale);
    void operator()(const float rx, const float ry, const float rz);
    void operator=(const Matrix& o);
    void Clear();
    void Identity();
    void Transpose4x4(const Matrix& o);
    bool Invert(const Matrix& o);
    void Multiply(const Matrix& a, const Matrix& b);
    void operator()(const Vector& r0, const Vector& r1, const Vector& r2, const Vector& pos);
    void operator*=(const Matrix& o);
    void operator*=(const Vector& s);

    static Matrix m_identity;
    static ProfileContainer m_stats;
    struct _Prof;
};

class __declspec(align(16)) Matrix : public Matrix_Base
{
public:
    Matrix() {}
    Matrix(const Quaternion& q) : Matrix_Base(q) {}
    Matrix(const Quaternion& q, const float scale) : Matrix_Base(q, scale) {}
    Matrix(const float rx, const float ry, const float rz) { ((Vector_Base*)m[3])->Zero(); (*this)(rx, ry, rz); }
    Matrix& operator=(const Matrix& o) { Matrix_Base::operator=(o); return *this; }
    void Transpose3x3(const Matrix& o);
    void Scale(const Matrix& o, const Vector& s);
    void Multiply3x3(const Matrix& o);
    void Multiply3x3(const Matrix& a, const Matrix& b);
};

#if defined(__LP64__) || defined(_WIN64)
struct PmrRecordMatrix
{
    float m[4][4];
    operator Matrix() const { Matrix r; __builtin_memcpy((void*)r.m, m, sizeof m); return r; }
};
#else
typedef Matrix PmrRecordMatrix;
#endif

#endif
