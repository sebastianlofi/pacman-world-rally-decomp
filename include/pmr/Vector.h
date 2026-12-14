#ifndef PMR_VECTOR_H
#define PMR_VECTOR_H

class Vector;
class Vector2;
class ProfileContainer;
class Vector3;
class Quaternion;
class Matrix;
class Plane;

class Vector2
{
public:
    float x, y;

    Vector2() {}
    Vector2(const float x_, const float y_) : x(x_), y(y_) {}

    void Add(const Vector2& a, const Vector2& b);
    void Sub(const Vector2& a, const Vector2& b);
    void Mul(const Vector2& a, const Vector2& b);
    void operator+=(const Vector2& o);
    void operator*=(const Vector2& o);
    void operator*=(const float s);

    static Vector2 m_zero;
    static ProfileContainer m_stats;
    struct _Prof;
};
int operator!=(const Vector2& a, const Vector2& b);

class Vector3
{
public:
    float x, y, z;

    void Transform(const Vector3& v, const Matrix& m);

    static Vector3 m_zero;
    static ProfileContainer m_stats;
    struct _Prof;
};

class Rotator
{
public:
    float x, y, z;

    static Rotator m_zero;
};

class __declspec(align(16)) Vector_Base
{
public:
    float x, y, z, w;

    void Negate();
    void Negate(const Vector& v);
    void Normalize();
    void Normalize(const Vector& v);
    void operator+=(const Vector& o);
    void Add(const Vector& a, const Vector& b);
    void operator-=(const Vector& o);
    void Sub(const Vector& a, const Vector& b);
    void operator*=(const float s);
    void Scale(const Vector& v, const float s);
    void operator*=(const Vector& o);
    void operator*=(const Matrix& m);
    void Mul(const Vector& a, const Vector& b);
    void operator%=(const Vector& o);
    void Cross(const Vector& a, const Vector& b);
    void Min(const Vector& o);
    void Min(const Vector& a, const Vector& b);
    void Max(const Vector& o);
    void Max(const Vector& a, const Vector& b);
    float Magnitude() const;
    float MagnitudeSquared() const;
    void Flatten(const Vector& n);
    void Flatten(const Vector& v, const Vector& n);
    void Project(const Plane& p);
    void Align(const Vector& n);
    void GetMatrix(Matrix& m, const Vector& up);
    Vector_Base& operator=(const Vector& o);
    Vector_Base& operator=(const Vector3& o);
    Vector_Base& operator=(const Quaternion& q);
    Vector_Base& operator()(const float x, const float y, const float z, const float w);
    Vector& Zero();

    static Vector m_zero;
    static ProfileContainer m_stats;
    struct _Prof;
};

class __declspec(align(16)) Vector : public Vector_Base
{
public:
    Vector() {}
    Vector(const Vector& o);
    Vector(const float x, const float y, const float z, const float w);
    Vector(const Vector& v, const float w);
    Vector& operator=(const Vector& o) { Vector_Base::operator=(o); return *this; }

    void ScaleAdd(const Vector& v, const float s);
    void ScaleAdd(const Vector& a, const Vector& b, const float s);
    void ScaleSub(const Vector& v, const float s);
    void ScaleSub(const Vector& a, const Vector& b, const float s);
    void Transform(const Vector& v, const Matrix& m);
    void InvTransform(const Vector& v, const Matrix& m);
    void TransformOrientation(const Matrix& m);
    void TransformOrientation(const Vector& v, const Matrix& m);
    void InvTransformOrientation(const Matrix& m);
    void InvTransformOrientation(const Vector& v, const Matrix& m);
    float Distance(const Vector& o) const;
    float DistanceSquared(const Vector& o) const;
    int CompareDistances(const Vector& c, float r) const;
    float Distance(const Plane& p) const;
};

bool operator==(const Vector& a, const Vector& b);
bool operator!=(const Vector& a, const Vector& b);
float DotProduct(const Vector& a, const Vector& b);
void MinMax(Vector& mn, Vector& mx, const Vector& v);
bool SphereVsSphere(const Vector& c1, float r1, const Vector& c2, const float r2);
bool SegmentVsSphere(const Vector& center, float radius, const Vector& a, const Vector& b);
void SinCos(float degrees, float* s, float* c);

class __declspec(align(16)) Quaternion_Base
{
public:
    float x, y, z, w;

    Quaternion& Identity();
    void Negate();
    void Normalize();
    void operator*=(const float s);
    void operator*=(const Quaternion& q);
    void Multiply(const Quaternion& a, const Quaternion& b);
    Quaternion_Base& operator=(const Matrix& m);

    static Quaternion m_identity;
    static ProfileContainer m_stats;
    struct _Prof;
};

class __declspec(align(16)) Quaternion : public Quaternion_Base
{
public:
    Quaternion() {}
    Quaternion(const float x, const float y, const float z, const float w)
    { this->x = x; this->y = y; this->z = z; this->w = w; }        // its result in place)
    explicit Quaternion(const Vector& euler) { *this = euler; }
    Quaternion& operator=(const Quaternion& q);
    Quaternion& operator=(const Matrix& m) { Quaternion_Base::operator=(m); return *this; }
    Quaternion& operator()(const Vector& axis, const float angle);
    Quaternion& operator=(const Vector& euler);
};
float operator*(const Quaternion_Base& a, const Quaternion_Base& b);

#if defined(__LP64__) || defined(_WIN64)
template <class T> static inline T PmrLoadAs(const void* p) { T v; __builtin_memcpy((void*)&v, p, sizeof v); return v; }
#define PMR_LOAD_AS(T, p) PmrLoadAs<T>(p)
#else
#define PMR_LOAD_AS(T, p) (*(const T*)(p))
#endif
#define PMR_LOAD_VEC(p) PMR_LOAD_AS(Vector, p)

#endif
