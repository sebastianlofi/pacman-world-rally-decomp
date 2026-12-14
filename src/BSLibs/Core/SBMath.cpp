#include "pmr/types.h"
#include "pmr/Vector.h"
#include "pmr/Matrix.h"
#include "pmr/Plane.h"
#include "pmr/Sphere.h"
#include <string.h>
#include <math.h>
#include <stdio.h>

class Profile { public: Profile() {} ~Profile() {} };
class ProfileContainer { public: ProfileContainer() {} ~ProfileContainer() {} };

void SinCosRad(float angle, float* s, float* c);
int FloatToInt(float f, int* frac, int digits);
float SafeAcos(float x);

inline float LengthSqInline(const Vector_Base& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
inline float QuatLengthSq(const Quaternion_Base& q) { return q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w; }

class C479C20
{
public:
    u32 m_0;
    u32 m_4;
    C479C20(const C479C20& o);
};

class AABB;

class AABB_Base
{
public:
    Vector a;
    Vector b;
    void operator=(const AABB& o);
    void Scale(const Vector& s);
    int IntersectsPlane(const Plane& p) const;
    static ProfileContainer m_stats;
    struct _Prof { static Profile opVector, transform, intRay, intPlane, intSphere, intBox; };
};

class AABB : public AABB_Base
{
};

struct MatrixBasis
{
    Vector side;
    Vector up;
    Vector forward;
};

struct MatrixRows
{
    Vector r[4];
};

struct __declspec(align(16)) Vec3A47A0D0
{
    float x, y, z;
};

struct Plane_Base::_Prof { static Profile opVector, opTriangle, opFastVector, reverse, normalize, findx, findy, findz; };

struct CVec4 { float x, y, z, w; };
struct CRow4
{
    float x, y, z, w;
    float X() const { return x; }
    float Y() const { return y; }
    float Z() const { return z; }
    float Get(int k) const { return (&x)[k]; }
};

class CMatrix44
{
public:
    union
    {
        float m[16];
        struct { CVec4 m_r[3]; CVec4 m_pos; };
        CRow4 m_rows[4];
    };
    float E(int k) const { return m[k]; }
    float G(int i, int k) const { return m[4 * i + k]; }
    const float* Row(int i) const { return &m[4 * i]; }
    void SetProduct(const CMatrix44& a, const CMatrix44& b);
    void Rotate(const CMatrix44* m);
};

#define BITS u.i

// FUNCTION: PMR 0x00479610 // PSP: FloatToStr(char*, const char*, const float)
int FloatToStr(char* out, const char* fmt, float v)
{
    char* p = out;
    union { float f; int i; } u;
    u.f = v;
    int frac;
    u32 e = (u.i >> 23) & 0xFF;
    if (e < 0x60 || e >= 0x9E) {
        frac = (u.i >> 31) - ~(u.i >> 31);
        if (e == 0) {
            if (BITS > 0)
                return sprintf(out, "0.DEN");
            if (BITS & 0x7FFFFFFF)
                return sprintf(out, "-0.DEN");
        } else if (e < 0x60) {
            return sprintf(out, "%i.UF", frac);
        } else if (e >= 0x9E) {
            return sprintf(out, "%i.OF", frac);
        } else if (e == 0xFF) {
            if (BITS & 0x7FFFFF) {
                if (BITS & 0x400000) {
                    if (BITS & 0x3FFFFF)
                        sprintf(out, "%i.QNaN#%i", frac, BITS & 0x3FFFFF);
                    else
                        sprintf(out, "%i.IND", frac);
                } else
                    sprintf(out, "%i.SNaN#%i", frac, BITS & 0x3FFFFF);
            } else
                return sprintf(out, "%i.INF", frac);
        }
    }
    *out = 0;
    bool left = false;
    char sign = 0;
    char alt = 0;
    bool zero = false;
    int len = 0;
    u32 width = 0;
    int prec = 6;
    if (*fmt++ != '%')
        return 0;
    while (*fmt) {
        switch (*fmt++) {
        case '-':
            left = true;
            break;
        case ' ':
        case '+':
            if (!sign && v >= 0.0f) {
                sign = fmt[-1];
                len++;
            }
            break;
        case '#':
            alt = true;
            break;
        default:
            fmt--;
            goto spec;
        }
    }
    return 0;
spec:
    while (*fmt) {
        switch (*fmt++) {
        case '.':
            prec = 0;
            if (*fmt >= '0' && *fmt <= '9')
                while (*fmt >= '0' && *fmt <= '9')
                    prec = prec * 10 + (*fmt++ & 0xF);
            break;
        case '0':
            zero = true;
            break;
        case 'f': {
            char ibuf[12];
            char fbuf[12];
            int ip = FloatToInt(v, &frac, prec);
            sprintf(ibuf, "%i", ip);
            len += strlen(ibuf);
            fbuf[0] = 0;
            if (frac) {
                if (!prec)
                    goto out;
                sprintf(fbuf, ".%0*i", prec, frac);
                len += strlen(fbuf);
            } else {
                if (!alt)
                    goto out;
                if (prec)
                    sprintf(fbuf, ".%0*i", prec, 0);
                else {
                    fbuf[0] = '.';
                    fbuf[1] = 0;
                }
                len += strlen(fbuf);
            }
        out:
            if (sign)
                *p++ = sign;
            if (len >= width || !width) {
                strcpy(p, ibuf);
                strcat(p, fbuf);
                return len;
            }
            if (left) {
                strcpy(p, ibuf);
                strcat(p, fbuf);
                p += strlen(p);
                memset(p, zero ? '0' : ' ', width - len);
                p[width - len] = 0;
                return width;
            }
            if (sign) {
                if (zero) {
                    memset(p, '0', width - 1);
                    strcpy(p + width - len + 1, ibuf);
                } else {
                    p--;
                    memset(p, ' ', width);
                    p[width - len] = sign;
                    strcpy(p + width - len + 1, ibuf);
                }
            } else {
                memset(p, zero ? '0' : ' ', width);
                strcpy(p + width - len, ibuf);
            }
            strcat(p, fbuf);
            return width;
        }
        default:
            fmt--;
            if (*fmt < '1' || *fmt > '9')
                return 0;
            while (*fmt >= '0' && *fmt <= '9')
                width = width * 10 + (*fmt++ & 0xF);
            break;
        }
    }
    return 0;
}

// FUNCTION: PMR 0x00479C00 sym=??0Vector@@QAE@ABV0@@Z // PSP: (inline there, calls) sceVfpuVector3Copy
Vector::Vector(const Vector& o)
{
    x = o.x;
    y = o.y;
    z = o.z;
}

// FUNCTION: PMR 0x00479C20
C479C20::C479C20(const C479C20& o)
{
    m_0 = o.m_0;
    m_4 = o.m_4;
}

// FUNCTION: PMR 0x00479C40 sym=??4Vector_Base@@QAEAAV0@ABVVector@@@Z // PSP: Vector_Base::operator=(const Vector&); COMDAT-folded with Quaternion::operator=
Vector_Base& Vector_Base::operator=(const Vector& o)
{
    x = o.x;
    y = o.y;
    z = o.z;
    w = o.w;
    return *this;
}

// FUNCTION: PMR 0x00479C60 sym=?Identity@Quaternion_Base@@QAEAAVQuaternion@@XZ // PSP: Quaternion_Base::Identity() (sceVfpuVector4PositiveZero)
Quaternion& Quaternion_Base::Identity()
{
    x = y = z = 0.0f;
    w = 1.0f;
    return static_cast<Quaternion&>(*this);
}

Vector& Vector_Base::Zero()
{
    x = y = z = 0.0f;
    w = 1.0f;
    return static_cast<Vector&>(*this);
}

// FUNCTION: PMR 0x00479C80 // PSP: Vector_Base::Negate() (inline there, calls sceVfpuVector3Neg)
void Vector_Base::Negate()
{
    x = -x;
    y = -y;
    z = -z;
}

// FUNCTION: PMR 0x00479CA0 sym=?Negate@Vector_Base@@QAEXABVVector@@@Z // PSP: Vector_Base::Negate(const Vector&)
void Vector_Base::Negate(const Vector& o)
{
    x = -o.x;
    y = -o.y;
    z = -o.z;
}

// FUNCTION: PMR 0x00479CC0 // PSP: (inline there, calls) sceVfpuVector3Normalize
void Vector_Base::Normalize()
{
    float lenSq = LengthSqInline(*this);
    if (lenSq == 0.0f)
    {
        x = 0.0f;
        y = 1.0f;
        z = 0.0f;
        return;
    }
    float inv = 1.0f / sqrtf(lenSq);
    x *= inv;
    y *= inv;
    z *= inv;
}

// FUNCTION: PMR 0x00479D30 // PSP: Vector_Base::Normalize(const Vector&)
void Vector_Base::Normalize(const Vector& v)
{
    *this = v;
    Normalize();
}

// FUNCTION: PMR 0x00479D50 sym=??YVector_Base@@QAEXABVVector@@@Z // PSP: Vector_Base::operator+=(const Vector&) (inline there, calls sceVfpuVector3Add)
void Vector_Base::operator+=(const Vector& o)
{
    x += o.x;
    y += o.y;
    z += o.z;
}

// FUNCTION: PMR 0x00479D70 // PSP: Vector_Base::Add(const Vector&, const Vector&)
void Vector_Base::Add(const Vector& a, const Vector& b)
{
    x = a.x + b.x;
    y = a.y + b.y;
    z = a.z + b.z;
}

// FUNCTION: PMR 0x00479DA0 sym=??ZVector_Base@@QAEXABVVector@@@Z // PSP: Vector_Base::operator-=(const Vector&) // PSP: ? inline Vector -= (sceVfpuVector3Sub there; auto pair Vector::operator=(const Plane&) wrong)
void Vector_Base::operator-=(const Vector& o)
{
    x -= o.x;
    y -= o.y;
    z -= o.z;
}

// FUNCTION: PMR 0x00479DC0 sym=?Sub@Vector_Base@@QAEXABVVector@@0@Z // PSP: Vector_Base::Sub(const Vector&, const Vector&) (inline there, calls sceVfpuVector3Sub)
void Vector_Base::Sub(const Vector& a, const Vector& b)
{
    x = a.x - b.x;
    y = a.y - b.y;
    z = a.z - b.z;
}

// FUNCTION: PMR 0x00479DF0 sym=??XVector_Base@@QAEXM@Z // PSP: Vector_Base::operator*=(const float) (inline there, calls sceVfpuVector3Scale)
void Vector_Base::operator*=(const float s)
{
    x *= s;
    y *= s;
    z *= s;
}

// FUNCTION: PMR 0x00479E10 sym=?Scale@Vector_Base@@QAEXABVVector@@M@Z // PSP: Vector_Base::Scale(const Vector&, const float)
void Vector_Base::Scale(const Vector& v, const float s)
{
    x = s * v.x;
    y = s * v.y;
    z = s * v.z;
}

// FUNCTION: PMR 0x00479E40 // PSP: Vector::ScaleAdd(const Vector&, const float)
void Vector::ScaleAdd(const Vector& v, const float s)
{
    x += s * v.x;
    y += s * v.y;
    z += s * v.z;
}

// FUNCTION: PMR 0x00479E70 // PSP: Vector::ScaleAdd(const Vector&, const Vector&, const float)
void Vector::ScaleAdd(const Vector& a, const Vector& b, const float s)
{
    x = a.x + s * b.x;
    y = a.y + s * b.y;
    z = a.z + s * b.z;
}

// FUNCTION: PMR 0x00479EA0 sym=?ScaleSub@Vector@@QAEXABV1@M@Z // PSP: Vector::ScaleSub(const Vector&, const float)
void Vector::ScaleSub(const Vector& v, const float s)
{
    x -= s * v.x;
    y -= s * v.y;
    z -= s * v.z;
}

// FUNCTION: PMR 0x00479ED0 sym=?ScaleSub@Vector@@QAEXABV1@0M@Z // PSP: Vector::ScaleSub(const Vector&, const Vector&, const float)
void Vector::ScaleSub(const Vector& a, const Vector& b, const float s)
{
    x = a.x - s * b.x;
    y = a.y - s * b.y;
    z = a.z - s * b.z;
}

// FUNCTION: PMR 0x00479F00 sym=??XVector_Base@@QAEXABVVector@@@Z // PSP: Vector_Base::operator*=(const Vector&) (inline there, calls sceVfpuVector3Mul)
void Vector_Base::operator*=(const Vector& o)
{
    x *= o.x;
    y *= o.y;
    z *= o.z;
}

// FUNCTION: PMR 0x00479F20 // PSP: Vector_Base::Mul(const Vector&, const Vector&)
void Vector_Base::Mul(const Vector& a, const Vector& b)
{
    x = a.x * b.x;
    y = a.y * b.y;
    z = a.z * b.z;
}

// FUNCTION: PMR 0x00479F50 sym=??_1Vector_Base@@QAEXABVVector@@@Z // PSP: Vector_Base::operator%=(const Vector&)
void Vector_Base::operator%=(const Vector& o)
{
    float nx = (y * o.z) - (o.y * z);
    float ny = (z * o.x) - (o.z * x);
    float nz = (x * o.y) - (o.x * y);
    z = nz;
    y = ny;
    x = nx;
}

// FUNCTION: PMR 0x00479F90 // PSP: Vector_Base::Cross(const Vector&, const Vector&) (inline there, calls sceVfpuVector3OuterProduct)
void Vector_Base::Cross(const Vector& a, const Vector& b)
{
    x = (a.y * b.z) - (b.y * a.z);
    y = (a.z * b.x) - (b.z * a.x);
    z = (a.x * b.y) - (b.x * a.y);
}

// FUNCTION: PMR 0x00479FD0 sym=??XVector_Base@@QAEXABVMatrix@@@Z // PSP: Vector_Base::operator*=(const Matrix&)
void Vector_Base::operator*=(const Matrix& m)
{
    float tx = (((y * m.m[1][0]) + z * m.m[2][0]) + (x * m.m[0][0])) + m.m[3][0];
    float ty = (((y * m.m[1][1]) + (x * m.m[0][1])) + (z * m.m[2][1])) + m.m[3][1];
    float c0 = m.m[0][2];
    float c1 = m.m[1][2];
    float c2 = m.m[2][2];
    float c3 = m.m[3][2];
    w = (((y * m.m[1][3]) + (x * m.m[0][3])) + (z * m.m[2][3])) + m.m[3][3];
    z = (((y * c1) + (x * c0)) + (z * c2)) + c3;
    y = ty;
    x = tx;
}

// FUNCTION: PMR 0x0047A050 // PSP: Vector::Transform(const Vector&, const Matrix&)
void Vector::Transform(const Vector& v, const Matrix& m)
{
    x = (((v.y * m.m[1][0]) + v.z * m.m[2][0]) + (v.x * m.m[0][0])) + m.m[3][0];
    y = (((v.x * m.m[0][1]) + (v.y * m.m[1][1])) + (v.z * m.m[2][1])) + m.m[3][1];
    z = (((v.x * m.m[0][2]) + (v.y * m.m[1][2])) + (v.z * m.m[2][2])) + m.m[3][2];
    w = (((v.x * m.m[0][3]) + (v.y * m.m[1][3])) + (v.z * m.m[2][3])) + m.m[3][3];
}

// FUNCTION: PMR 0x0047A0D0 // PSP: Vector::InvTransform(const Vector&, const Matrix&)
void Vector::InvTransform(const Vector& v, const Matrix& m)
{
    Vec3A47A0D0 d;
    d.x = v.x - m.m[3][0];
    d.y = v.y - m.m[3][1];
    d.z = v.z - m.m[3][2];
    x = ((d.z * m.m[0][2]) + d.y * m.m[0][1]) + (d.x * m.m[0][0]);
    y = ((d.z * m.m[1][2]) + d.y * m.m[1][1]) + (d.x * m.m[1][0]);
    z = ((d.z * m.m[2][2]) + d.y * m.m[2][1]) + (d.x * m.m[2][0]);
}

// FUNCTION: PMR 0x0047A140 // PSP: Vector::TransformOrientation(const Matrix&)
void Vector::TransformOrientation(const Matrix& m)
{
    float nx = ((y * m.m[1][0]) + z * m.m[2][0]) + (x * m.m[0][0]);
    float ny = ((y * m.m[1][1]) + (x * m.m[0][1])) + (z * m.m[2][1]);
    float nz = ((y * m.m[1][2]) + (x * m.m[0][2])) + (z * m.m[2][2]);
    z = nz;
    y = ny;
    x = nx;
}

// FUNCTION: PMR 0x0047A190 // PSP: Vector::TransformOrientation(const Vector&, const Matrix&)
void Vector::TransformOrientation(const Vector& v, const Matrix& m)
{
    x = ((v.y * m.m[1][0]) + v.z * m.m[2][0]) + (v.x * m.m[0][0]);
    y = ((v.x * m.m[0][1]) + (v.y * m.m[1][1])) + (v.z * m.m[2][1]);
    z = ((v.x * m.m[0][2]) + (v.y * m.m[1][2])) + (v.z * m.m[2][2]);
}

// FUNCTION: PMR 0x0047A1F0 // PSP: Vector::InvTransformOrientation(const Matrix&)
void Vector::InvTransformOrientation(const Matrix& m)
{
    float nx = ((y * m.m[0][1]) + z * m.m[0][2]) + (x * m.m[0][0]);
    float ny = ((y * m.m[1][1]) + (x * m.m[1][0])) + (z * m.m[1][2]);
    float nz = ((y * m.m[2][1]) + (x * m.m[2][0])) + (z * m.m[2][2]);
    z = nz;
    x = nx;
    y = ny;
}

// FUNCTION: PMR 0x0047A240 // PSP: Vector::InvTransformOrientation(const Vector&, const Matrix&)
void Vector::InvTransformOrientation(const Vector& v, const Matrix& m)
{
    x = ((v.y * m.m[0][1]) + v.z * m.m[0][2]) + (v.x * m.m[0][0]);
    y = ((v.x * m.m[1][0]) + (v.y * m.m[1][1])) + (v.z * m.m[1][2]);
    z = ((v.x * m.m[2][0]) + (v.y * m.m[2][1])) + (v.z * m.m[2][2]);
}

// FUNCTION: PMR 0x0047A2A0 // PSP: Vector_Base::Min(const Vector&)
void Vector_Base::Min(const Vector& o)
{
    x = x < o.x ? x : o.x;
    y = y < o.y ? y : o.y;
    z = z < o.z ? z : o.z;
}

// FUNCTION: PMR 0x0047A2F0 // PSP: Vector_Base::Min(const Vector&, const Vector&)
void Vector_Base::Min(const Vector& a, const Vector& b)
{
    x = a.x < b.x ? a.x : b.x;
    y = a.y < b.y ? a.y : b.y;
    z = a.z < b.z ? a.z : b.z;
}

// FUNCTION: PMR 0x0047A350 // PSP: Vector_Base::Max(const Vector&)
void Vector_Base::Max(const Vector& o)
{
    x = x > o.x ? x : o.x;
    y = y > o.y ? y : o.y;
    z = z > o.z ? z : o.z;
}

// FUNCTION: PMR 0x0047A3A0 // PSP: Vector_Base::Max(const Vector&, const Vector&)
void Vector_Base::Max(const Vector& a, const Vector& b)
{
    x = a.x > b.x ? a.x : b.x;
    y = a.y > b.y ? a.y : b.y;
    z = a.z > b.z ? a.z : b.z;
}

// FUNCTION: PMR 0x0047A400 // PSP: Vector_Base::Magnitude() const (inline there, calls sceVfpuScalarSqrt)
float Vector_Base::Magnitude() const
{
    return (float)sqrt(x * x + y * y + z * z);
}

// FUNCTION: PMR 0x0047A430 sym=?MagnitudeSquared@Vector_Base@@QBEMXZ // PSP: Vector_Base::MagnitudeSquared() const
float Vector_Base::MagnitudeSquared() const
{
    return x * x + y * y + z * z;
}

// FUNCTION: PMR 0x0047A450 // PSP: Vector::Distance(const Vector&) const
float Vector::Distance(const Vector& o) const
{
    float dx = x - o.x;
    float dy = y - o.y;
    float dz = z - o.z;
    return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

// FUNCTION: PMR 0x0047A480 sym=?DistanceSquared@Vector@@QBEMABV1@@Z // PSP: Vector::DistanceSquared(const Vector&) const
float Vector::DistanceSquared(const Vector& o) const
{
    float dx = x - o.x;
    float dy = y - o.y;
    float dz = z - o.z;
    return dx * dx + dy * dy + dz * dz;
}

// FUNCTION: PMR 0x0047A4B0 // PSP: Vector::CompareDistances(const Vector&, float) const
int Vector::CompareDistances(const Vector& c, float r) const
{
    float dx = x - c.x;
    float dy = y - c.y;
    float dz = z - c.z;
    float v = dx * dx + dy * dy + dz * dz - r * r;
    if (v > 0.0f)
        return 1;
    if (v < 0.0f)
        return -1;
    return 0;
}

// FUNCTION: PMR 0x0047A520 sym=??8@YA_NABVVector@@0@Z // PSP: operator==(const Vector_Base&, const Vector_Base&)
bool operator==(const Vector& a, const Vector& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// FUNCTION: PMR 0x0047A560 sym=??9@YA_NABVVector@@0@Z // PSP: operator!=(const Vector_Base&, const Vector_Base&)
bool operator!=(const Vector& a, const Vector& b)
{
    return !(a.x == b.x && a.y == b.y && a.z == b.z);
}

// FUNCTION: PMR 0x0047A5A0 sym=?DotProduct@@YAMABVVector@@0@Z // PSP: DotProduct(const Vector&, const Vector&) (inline there, calls sceVfpuVector3InnerProduct)
float DotProduct(const Vector& a, const Vector& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// FUNCTION: PMR 0x0047A5C0 // PSP: MinMax(Vector*, Vector*, const Vector&)
void MinMax(Vector& mn, Vector& mx, const Vector& p)
{
    if (mn.x > p.x)
        mn.x = p.x;
    if (mn.y > p.y)
        mn.y = p.y;
    if (mn.z > p.z)
        mn.z = p.z;
    if (mx.x < p.x)
        mx.x = p.x;
    if (mx.y < p.y)
        mx.y = p.y;
    if (mx.z < p.z)
        mx.z = p.z;
}

// FUNCTION: PMR 0x0047A640 // PSP: SphereVsSphere(const Vector_Base&, float, const Vector_Base&, const float)
bool SphereVsSphere(const Vector& c1, float r1, const Vector& c2, const float r2)
{
    float r = r1 + r2;
    if (c1.DistanceSquared(c2) < r * r)
        return true;
    return false;
}

// FUNCTION: PMR 0x0047A680 // PSP: Vector3::Transform(const Vector3&, const Matrix&) (writes x, y, z only)
void Vector3::Transform(const Vector3& v, const Matrix& m)
{
    x = (((v.y * m.m[1][0]) + v.z * m.m[2][0]) + (v.x * m.m[0][0])) + m.m[3][0];
    y = (((v.x * m.m[0][1]) + (v.y * m.m[1][1])) + (v.z * m.m[2][1])) + m.m[3][1];
    z = (((v.x * m.m[0][2]) + (v.y * m.m[1][2])) + (v.z * m.m[2][2])) + m.m[3][2];
}

// FUNCTION: PMR 0x0047A6E0 sym=??YVector2@@QAEXABV0@@Z // PSP: Vector2::operator+=(const Vector2&)
void Vector2::operator+=(const Vector2& o)
{
    x += o.x;
    y += o.y;
}

// FUNCTION: PMR 0x0047A700 // PSP: Vector2::Add(const Vector2&, const Vector2&)
void Vector2::Add(const Vector2& a, const Vector2& b)
{
    x = a.x + b.x;
    y = a.y + b.y;
}

// FUNCTION: PMR 0x0047A720 // PSP: Vector2::Sub(const Vector2&, const Vector2&)
void Vector2::Sub(const Vector2& a, const Vector2& b)
{
    x = a.x - b.x;
    y = a.y - b.y;
}

// FUNCTION: PMR 0x0047A740 // PSP: Vector2::Mul(const Vector2&, const Vector2&)
void Vector2::Mul(const Vector2& a, const Vector2& b)
{
    x = a.x * b.x;
    y = a.y * b.y;
}

// FUNCTION: PMR 0x0047A760 sym=??XVector2@@QAEXM@Z
void Vector2::operator*=(const float s)
{
    x *= s;
    y *= s;
}

// FUNCTION: PMR 0x0047A780 sym=??XVector2@@QAEXABV0@@Z // PSP: Vector2::operator*=(const Vector2&)
void Vector2::operator*=(const Vector2& o)
{
    x *= o.x;
    y *= o.y;
}

// FUNCTION: PMR 0x0047A7A0 sym=??9@YAHABVVector2@@0@Z
int operator!=(const Vector2& a, const Vector2& b)
{
    if (a.x == b.x && a.y == b.y)
        return 0;
    return 1;
}

// FUNCTION: PMR 0x0047A7D0 sym=??RPlane_Base@@QAEAAV0@ABVVector@@M@Z // PSP: Plane_Base::operator()(const Vector&, float)
Plane_Base& Plane_Base::operator()(const Vector& v, const float w_)
{
    x = v.x;
    y = v.y;
    z = v.z;
    w = w_;
    return *this;
}

// FUNCTION: PMR 0x0047A7F0 sym=??0Vector@@QAE@MMMM@Z // PSP: inline Vector ctor; COMDAT-folded with Vector_Base::operator()(const float x4)
Vector::Vector(const float x_, const float y_, const float z_, const float w_)
{
    x = x_;
    y = y_;
    z = z_;
    w = w_;
}

// FUNCTION: PMR 0x0047A810 // PSP: Plane_Base::Normalize()
void Plane_Base::Normalize()
{
    float lenSq = LengthSqInline(*this);
    if (lenSq == 1.0f)
        return;
    if (lenSq == 0.0f)
        return;
    float inv = 1.0f / sqrtf(lenSq);
    x *= inv;
    y *= inv;
    z *= inv;
    w *= inv;
}

// FUNCTION: PMR 0x0047A880 sym=??4Quaternion_Base@@QAEAAV0@ABVMatrix@@@Z // PSP: Quaternion_Base::operator=(const Matrix&)
Quaternion_Base& Quaternion_Base::operator=(const Matrix& m)
{
    float t = m.m[1][1] + m.m[0][0] + m.m[2][2] + 1.0f;
    if (t > 1e-5f)
    {
        float s = sqrtf(t) * 0.5f;
        w = s;
        s = 0.25f / s;
        x = (m.m[1][2] - m.m[2][1]) * s;
        y = (m.m[2][0] - m.m[0][2]) * s;
        z = (m.m[0][1] - m.m[1][0]) * s;
        return *this;
    }
    if (m.m[0][0] > m.m[1][1] && m.m[0][0] > m.m[2][2])
    {
        float s = sqrtf(m.m[0][0] + 1.0f - m.m[1][1] - m.m[2][2]);
        s += s;
        x = 0.25f * s;
        s = 1.0f / s;
        y = (m.m[1][0] + m.m[0][1]) * s;
        z = (m.m[2][0] + m.m[0][2]) * s;
        w = (m.m[2][1] - m.m[1][2]) * s;
        return *this;
    }
    if (m.m[1][1] > m.m[2][2])
    {
        float s = sqrtf(m.m[1][1] + 1.0f - m.m[0][0] - m.m[2][2]);
        s += s;
        y = 0.25f * s;
        s = 1.0f / s;
        x = (m.m[1][0] + m.m[0][1]) * s;
        z = (m.m[2][1] + m.m[1][2]) * s;
        w = (m.m[0][2] - m.m[2][0]) * s;
        return *this;
    }
    float s = sqrtf(m.m[2][2] + 1.0f - m.m[0][0] - m.m[1][1]);
    s += s;
    z = 0.25f * s;
    s = 1.0f / s;
    x = (m.m[2][0] + m.m[0][2]) * s;
    y = (m.m[2][1] + m.m[1][2]) * s;
    w = (m.m[0][1] - m.m[1][0]) * s;
    return *this;
}

// FUNCTION: PMR 0x0047A9E0 sym=??RQuaternion@@QAEAAV0@ABVVector@@M@Z // PSP: Quaternion::operator()(const Vector&, const float)
Quaternion& Quaternion::operator()(const Vector& axis, const float angle)
{
    float half = angle * 0.5f;
    w = cosf(half);
    float s = sinf(half) / sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    x = s * axis.x;
    y = s * axis.y;
    z = s * axis.z;
    return *this;
}

// FUNCTION: PMR 0x0047AA50 // PSP: Quaternion_Base::Negate() (inline there, calls sceVfpuVector4Neg)
void Quaternion_Base::Negate()
{
    x = -x;
    y = -y;
    z = -z;
    w = -w;
}

// FUNCTION: PMR 0x0047AA70 // PSP: Quaternion_Base::Normalize() (inline there, calls sceVfpuQuaternionNormalize)
void Quaternion_Base::Normalize()
{
    float inv = 1.0f / sqrtf(QuatLengthSq(*this));
    x *= inv;
    y *= inv;
    z *= inv;
    w *= inv;
}

// FUNCTION: PMR 0x0047AAC0 sym=??XQuaternion_Base@@QAEXM@Z // PSP: Quaternion_Base::operator*=(const float)
void Quaternion_Base::operator*=(const float s)
{
    x *= s;
    y *= s;
    z *= s;
    w *= s;
}

// FUNCTION: PMR 0x0047AAF0 sym=??XQuaternion_Base@@QAEXABVQuaternion@@@Z // PSP: Quaternion_Base::operator*=(const Quaternion&)
void Quaternion_Base::operator*=(const Quaternion& q)
{
    float nx = y * q.z - q.y * z + q.w * x + w * q.x;
    float ny = q.x * z - x * q.z + q.y * w + q.w * y;
    float nz = q.y * x - y * q.x + w * q.z + q.w * z;
    float nw = w * q.w - q.x * x - q.y * y - q.z * z;
    this->w = nw;
    this->x = nx;
    this->y = ny;
    this->z = nz;
}

// FUNCTION: PMR 0x0047AB80 // PSP: Quaternion_Base::Multiply(const Quaternion&, const Quaternion&)
void Quaternion_Base::Multiply(const Quaternion& a, const Quaternion& b)
{
    x = b.z * a.y - a.z * b.y + b.w * a.x + a.w * b.x;
    y = a.z * b.x - a.x * b.z + b.w * a.y + a.w * b.y;
    z = a.x * b.y - b.x * a.y + a.z * b.w + a.w * b.z;
    w = b.w * a.w - a.x * b.x - a.y * b.y - a.z * b.z;
}

// FUNCTION: PMR 0x0047AC10 // PSP: operator*(const Quaternion_Base&, const Quaternion_Base&) (inline there, calls sceVfpuQuaternionInnerProduct)
float operator*(const Quaternion_Base& a, const Quaternion_Base& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// FUNCTION: PMR 0x0047AC40 sym=??4Matrix_Base@@QAEXABVMatrix@@@Z // PSP: Matrix_Base::operator=(const Matrix&) (calls sceVfpuMatrix4Copy there)
void Matrix_Base::operator=(const Matrix& o)
{
    memcpy(m, o.m, sizeof(m));
}

// FUNCTION: PMR 0x0047AC60 sym=?FromQuaternion_@Matrix_Base@@QAEXABVQuaternion@@M@Z // PSP: Matrix_Base::FromQuaternion_(const Quaternion&, const float)
void Matrix_Base::FromQuaternion_(const Quaternion& q, const float scale)
{
    float xx = q.x * q.x;
    float yy = q.y * q.y;
    float zz = q.z * q.z;
    float ww = q.w * q.w;
    float s = scale / (ww + zz + yy + xx);
    m[0][0] = (ww + xx - yy - zz) * s;
    m[1][1] = (ww - xx + yy - zz) * s;
    m[2][2] = (ww - xx - yy + zz) * s;
    s = s + s;
    float a = q.y * q.x * s;
    float b = q.w * q.z * s;
    m[0][1] = b + a;
    m[1][0] = a - b;
    a = q.z * q.x * s;
    b = q.w * q.y * s;
    m[0][2] = a - b;
    m[2][0] = b + a;
    a = q.z * q.y * s;
    b = q.w * q.x * s;
    m[1][2] = b + a;
    m[2][1] = a - b;
    m[2][3] = 0.0f;
    m[1][3] = 0.0f;
    m[0][3] = 0.0f;
    m[3][3] = 1.0f;
}

// FUNCTION: PMR 0x0047AD40 sym=??RMatrix_Base@@QAEXMMM@Z // PSP: Matrix_Base::operator()(const float, const float, const float)
void Matrix_Base::operator()(const float rx, const float ry, const float rz)
{
    m[0][1] = m[0][2] = m[0][3] = m[1][0] = m[1][2] = m[1][3] = m[2][0] = m[2][1] = m[2][3] = 0.0f;
    m[0][0] = m[1][1] = m[2][2] = m[3][3] = 1.0f;
    if (rz != 0.0f)
    {
        float c = cosf(rz);
        float s = sinf(rz);
        m[0][0] = c;
        m[0][1] = s;
        m[1][0] = -s;
        m[1][1] = c;
    }
    if (ry != 0.0f)
    {
        float c = cosf(ry);
        float s = sinf(ry);
        m[0][2] = s * m[0][1];
        m[0][1] = c * m[0][1];
        m[1][2] = s * m[1][1];
        m[1][1] = c * m[1][1];
        m[2][1] = -s;
        m[2][2] = c;
    }
    if (rx != 0.0f)
    {
        float c = cosf(rx);
        float s = sinf(rx);
        float a = m[0][0];
        m[0][0] = (s * m[0][2]) + a * c;
        m[0][2] = c * m[0][2] - a * s;
        float b = m[1][0];
        m[1][0] = (b * c) + s * m[1][2];
        m[1][2] = c * m[1][2] - b * s;
        m[2][0] = s * m[2][2];
        m[2][2] = c * m[2][2];
    }
}

// FUNCTION: PMR 0x0047AE50 // PSP: Matrix_Base::Clear()
void Matrix_Base::Clear()
{
    memset(m, 0, sizeof(m));
}

// FUNCTION: PMR 0x0047AE60 // PSP: Matrix_Base::Identity() (inline there, calls sceVfpuMatrix4Unit)
void Matrix_Base::Identity()
{
    memset(m, 0, sizeof(m));
    m[0][0] = m[1][1] = m[2][2] = m[3][3] = 1.0f;
}

// FUNCTION: PMR 0x0047AE80 // PSP: Matrix::Transpose3x3(const Matrix&)
void Matrix::Transpose3x3(const Matrix& o)
{
    m[0][0] = o.m[0][0];
    m[0][1] = o.m[1][0];
    m[0][2] = o.m[2][0];
    m[1][0] = o.m[0][1];
    m[1][1] = o.m[1][1];
    m[1][2] = o.m[2][1];
    m[2][0] = o.m[0][2];
    m[2][1] = o.m[1][2];
    m[2][2] = o.m[2][2];
}

// FUNCTION: PMR 0x0047AEC0 // PSP: (inline there, calls) sceVfpuMatrix4Transpose
void Matrix_Base::Transpose4x4(const Matrix& o)
{
    m[0][0] = o.m[0][0];
    m[0][1] = o.m[1][0];
    m[0][2] = o.m[2][0];
    m[0][3] = o.m[3][0];
    m[1][0] = o.m[0][1];
    m[1][1] = o.m[1][1];
    m[1][2] = o.m[2][1];
    m[1][3] = o.m[3][1];
    m[2][0] = o.m[0][2];
    m[2][1] = o.m[1][2];
    m[2][2] = o.m[2][2];
    m[2][3] = o.m[3][2];
    m[3][0] = o.m[0][3];
    m[3][1] = o.m[1][3];
    m[3][2] = o.m[2][3];
    m[3][3] = o.m[3][3];
}

// FUNCTION: PMR 0x0047AF30 // PSP: Matrix_Base::Invert(const Matrix&) // STANDIN: operand-form mix and parens found by knob search
bool Matrix_Base::Invert(const Matrix& o)
{
    const float* f = &o.m[0][0];
    const float* r0 = o.m[0];
    const float* r1 = o.m[1];
    const float* r2 = o.m[2];
    const float* r3 = o.m[3];
    float s0 = r0[0] * f[5] - r1[0] * f[1];
    float s1 = r1[2] * r0[0] - r0[2] * f[4];
    float s2 = r1[3] * f[0] - r0[3] * f[4];
    float s3 = r1[2] * f[1] - r0[2] * f[5];
    float s4 = (r1[3] * f[1] - r0[3] * f[5]);
    float s5 = r0[2] * f[7] - r1[2] * f[3];
    float c0 = r3[1] * f[8] - r3[0] * f[9];
    float c1 = (((o.m[2][0] * r3[2]))) - r3[0] * f[10];
    float c2 = r3[3] * f[8] - r3[0] * f[11];
    float c3 = r2[1] * f[14] - r3[1] * f[10];
    float c4 = r3[3] * f[9] - r3[1] * f[11];
    float c5 = r3[3] * f[10] - r3[2] * f[11];
    float det = c5 * s0 - c4 * s1 + c2 * s3 + c3 * s2 - c1 * s4 + c0 * s5;
    if (det > 1e-6f)
    {
        float inv = 1.0f / det;
        m[0][0] = (c5 * o.m[1][1] - c4 * o.m[1][2] + c3 * o.m[1][3]) * inv;
        m[1][0] = (c2 * o.m[1][2] - c5 * o.m[1][0] - c1 * o.m[1][3]) * inv;
        m[2][0] = (c4 * o.m[1][0] - c2 * o.m[1][1] + c0 * o.m[1][3]) * inv;
        m[3][0] = (c1 * o.m[1][1] - c3 * o.m[1][0] - c0 * o.m[1][2]) * inv;
        m[0][1] = (c4 * o.m[0][2] - c5 * o.m[0][1] - c3 * o.m[0][3]) * inv;
        m[1][1] = (c5 * o.m[0][0] - c2 * o.m[0][2] + c1 * o.m[0][3]) * inv;
        m[2][1] = (c2 * o.m[0][1] - c4 * o.m[0][0] - c0 * o.m[0][3]) * inv;
        m[3][1] = (c3 * o.m[0][0] - c1 * o.m[0][1] + c0 * o.m[0][2]) * inv;
        m[0][2] = (s5 * o.m[3][1] - s4 * o.m[3][2] + s3 * o.m[3][3]) * inv;
        m[1][2] = (s2 * o.m[3][2] - s5 * o.m[3][0] - s1 * o.m[3][3]) * inv;
        m[2][2] = (s4 * o.m[3][0] - s2 * o.m[3][1] + s0 * o.m[3][3]) * inv;
        m[3][2] = (s1 * o.m[3][1] - s3 * o.m[3][0] - s0 * o.m[3][2]) * inv;
        m[0][3] = (s4 * o.m[2][2] - s5 * o.m[2][1] - s3 * o.m[2][3]) * inv;
        m[1][3] = (s5 * o.m[2][0] - s2 * o.m[2][2] + s1 * o.m[2][3]) * inv;
        m[2][3] = (s2 * o.m[2][1] - s4 * o.m[2][0] - s0 * o.m[2][3]) * inv;
        m[3][3] = (s3 * o.m[2][0] - s1 * o.m[2][1] + s0 * o.m[2][2]) * inv;
        return true;
    }
    *this = o;
    return false;
}

// FUNCTION: PMR 0x0047B230 // PSP: Matrix_Base::operator*=(const Vector&)
void Matrix_Base::operator*=(const Vector& s)
{
    const float* sf = &s.x;
    m[0][0] *= s.x;
    m[0][1] *= s.x;
    m[0][2] *= s.x;
    m[0][3] *= s.x;
    m[1][0] *= sf[1];
    m[1][1] *= sf[1];
    m[1][2] *= sf[1];
    m[1][3] *= sf[1];
    m[2][0] *= s.z;
    m[2][1] *= s.z;
    m[2][2] *= s.z;
    m[2][3] *= s.z;
    m[3][0] *= s.w;
    m[3][1] *= s.w;
    m[3][2] *= s.w;
    m[3][3] *= s.w;
}

// FUNCTION: PMR 0x0047B2D0 // PSP: Matrix::Scale(const Matrix&, const Vector&)
void Matrix::Scale(const Matrix& a, const Vector& s)
{
    m[0][0] = a.m[0][0] * s.x;
    m[0][1] = a.m[0][1] * s.x;
    m[0][2] = a.m[0][2] * s.x;
    m[0][3] = a.m[0][3] * s.x;
    m[1][0] = a.m[1][0] * s.y;
    m[1][1] = a.m[1][1] * s.y;
    m[1][2] = a.m[1][2] * s.y;
    m[1][3] = a.m[1][3] * s.y;
    m[2][0] = a.m[2][0] * s.z;
    m[2][1] = a.m[2][1] * s.z;
    m[2][2] = a.m[2][2] * s.z;
    m[2][3] = a.m[2][3] * s.z;
    m[3][0] = a.m[3][0] * s.w;
    m[3][1] = a.m[3][1] * s.w;
    m[3][2] = a.m[3][2] * s.w;
    m[3][3] = a.m[3][3] * s.w;
}

// FUNCTION: PMR 0x0047B370 // STANDIN: E/G/Row/m[] accessor mix from a beam search
void CMatrix44::SetProduct(const CMatrix44& a, const CMatrix44& b)
{
    m[0] = (a.Row(0)[0] * b.Row(0)[0]) + (a.Row(0)[1] * b.Row(1)[0]) + (a.Row(0)[2] * b.Row(2)[0]) + (a.Row(0)[3] * b.Row(3)[0]);
    m[1] = (a.E(0) * b.E(1)) + (a.E(1) * b.E(5)) + (a.E(2) * b.E(9)) + (a.E(3) * b.E(13));
    m[2] = (a.Row(0)[0] * b.m[2]) + (a.Row(0)[1] * b.m[6]) + (a.Row(0)[2] * b.m[10]) + (a.Row(0)[3] * b.m[14]);
    m[3] = a.G(0, 0) * b.G(0, 3) + a.G(0, 1) * b.G(1, 3) + a.G(0, 2) * b.G(2, 3) + a.G(0, 3) * b.G(3, 3);
    m[4] = (((a.Row(1)[0] * b.m[0]) + (a.Row(1)[1] * b.m[4]) + (a.Row(1)[2] * b.m[8]) + (a.Row(1)[3] * b.m[12])));
    m[5] = (a.E(4) * b.G(0, 1) + a.E(5) * b.G(1, 1) + (a.E(6) * b.G(2, 1)) + a.E(7) * b.G(3, 1));
    m[6] = ((a.E(4) * b.E(2)) + (a.E(5) * b.E(6)) + (a.E(6) * b.E(10)) + (a.E(7) * b.E(14)));
    m[7] = ((a.G(1, 0) * b.G(0, 3) + (a.G(1, 1) * b.G(1, 3)) + a.G(1, 2) * b.G(2, 3) + a.G(1, 3) * b.G(3, 3)));
    m[8] = a.E(8) * b.Row(0)[0] + a.E(9) * b.Row(1)[0] + a.E(10) * b.Row(2)[0] + a.E(11) * b.Row(3)[0];
    m[9] = a.m[8] * b.E(1) + a.m[9] * b.E(5) + (a.m[10] * b.E(9)) + a.m[11] * b.E(13);
    m[10] = (a.G(2, 0) * b.G(0, 2)) + (a.G(2, 1) * b.G(1, 2)) + (a.G(2, 2) * b.G(2, 2)) + (a.G(2, 3) * b.G(3, 2));
    m[11] = (((a.E(8) * b.Row(0)[3] + a.E(9) * b.Row(1)[3] + a.E(10) * b.Row(2)[3] + a.E(11) * b.Row(3)[3])));
    m[12] = (((a.E(12) * b.G(0, 0)) + (a.E(13) * b.G(1, 0)) + (a.E(14) * b.G(2, 0)) + (a.E(15) * b.G(3, 0))));
    m[13] = (((a.Row(3)[0] * b.G(0, 1) + a.Row(3)[1] * b.G(1, 1) + a.Row(3)[2] * b.G(2, 1) + a.Row(3)[3] * b.G(3, 1))));
    m[14] = ((a.Row(3)[0] * b.Row(0)[2]) + (a.Row(3)[1] * b.Row(1)[2]) + (a.Row(3)[2] * b.Row(2)[2]) + (a.Row(3)[3] * b.Row(3)[2]));
    m[15] = (a.m[12] * b.m[3]) + (a.m[13] * b.m[7]) + (a.m[14] * b.m[11]) + (a.m[15] * b.m[15]);
}

// FUNCTION: PMR 0x0047B590 // STANDIN: search-found accessor/paren mix, row 0 peeled from the row loop
void CMatrix44::Rotate(const CMatrix44* m)
{
    float x, z, y;
    CRow4* r = m_rows;
    x = (m->m[0] * r->X()) + r->Y() * m->m[4] + r->Z() * m->E(8);
    y = ((((r->Y() * m->G(1, 1)) + (m->Row(2)[1] * r->z)) + (r->X() * m->G(0, 1))));
    z = (((m->Row(2)[2] * r->z) + r->X() * m->E(2) + (r->Y() * m->E(6))));
    r->z = z; r->x = x; r->y = y;
    for (int i = 1; i < 3; i++) {
        r++;
        x = ((r->z * m->m[8] + (r->X() * m->Row(0)[0])) + m->m[4] * r->y);
        y = (r->Get(1) * m->m[5] + (r->Get(0) * m->G(0, 1)) + r->z * m->Row(2)[1]);
        z = ((((m->E(10) * r->z) + (r->y * m->G(1, 2))) + (m->Row(0)[2] * r->x)));
        r->z = z; r->x = x; r->y = y;
    }
}

// FUNCTION: PMR 0x0047B680 // PSP: Matrix::Multiply3x3(const Matrix&, const Matrix&)
void Matrix::Multiply3x3(const Matrix& a, const Matrix& b)
{
    m[0][0] = ((a.m[0][0] * b.m[0][0]) + a.m[0][1] * b.m[1][0] + (a.m[0][2] * b.m[2][0]));
    m[0][1] = a.m[0][0] * b.m[0][1] + ((a.m[0][1] * b.m[1][1]) + (a.m[0][2] * b.m[2][1]));
    m[0][2] = (a.m[0][0] * b.m[0][2]) + (a.m[0][1] * b.m[1][2]) + (a.m[0][2] * b.m[2][2]);
    m[1][0] = (a.m[1][0] * b.m[0][0] + (a.m[1][1] * b.m[1][0]) + (a.m[1][2] * b.m[2][0]));
    m[1][1] = (a.m[1][0] * b.m[0][1]) + (a.m[1][1] * b.m[1][1]) + a.m[1][2] * b.m[2][1];
    m[1][2] = a.m[1][0] * b.m[0][2] + a.m[1][1] * b.m[1][2] + a.m[1][2] * b.m[2][2];
    m[2][0] = (a.m[2][0] * b.m[0][0]) + (a.m[2][1] * b.m[1][0]) + (a.m[2][2] * b.m[2][0]);
    m[2][1] = a.m[2][0] * b.m[0][1] + a.m[2][1] * b.m[1][1] + a.m[2][2] * b.m[2][1];
    m[2][2] = a.m[2][0] * b.m[0][2] + (a.m[2][1] * b.m[1][2] + a.m[2][2] * b.m[2][2]);
}

// FUNCTION: PMR 0x0047B770 // PSP: AABB_Base::Scale(const Vector&)
void AABB_Base::Scale(const Vector& s)
{
    a *= s;
    b *= s;
}

// FUNCTION: PMR 0x0047B790 // PSP: AABB_Base::IntersectsPlane(const Plane&) const
int AABB_Base::IntersectsPlane(const Plane& p) const
{
    Vector pa;
    Vector pb;
    Vector lo;
    Vector hi;
    pa.Mul(a, p);
    pb.Mul(b, p);
    lo.Min(pa, pb);
    hi.Max(pa, pb);
    if (hi.x + p.w + hi.y + hi.z < 0.0f)
        return 1;
    if (lo.x + p.w + lo.y + lo.z <= 0.0f)
        return 0;
    return -1;
}

// FUNCTION: PMR 0x0047B840 // PSP: SinCos(const float, float*, float*)
void SinCos(float degrees, float* s, float* c)
{
    SinCosRad(degrees * 0.017453292f, s, c);
}

// FUNCTION: PMR 0x0047B870 // PSP: Vector_Base::Flatten(const Vector&)
void Vector_Base::Flatten(const Vector& v)
{
    static_cast<Vector*>(this)->ScaleSub(v, DotProduct(*static_cast<Vector*>(this), v));
}

// FUNCTION: PMR 0x0047B8A0 // PSP: Vector_Base::Flatten(const Vector&, const Vector&)
void Vector_Base::Flatten(const Vector& a, const Vector& b)
{
    static_cast<Vector*>(this)->ScaleSub(a, b, DotProduct(a, b));
}

// FUNCTION: PMR 0x0047B8D0 // PSP: Vector_Base::Project(const Plane&)
void Vector_Base::Project(const Plane& p)
{
    static_cast<Vector*>(this)->ScaleSub(p, DotProduct(*static_cast<Vector*>(this), p) + p.w);
}

// FUNCTION: PMR 0x0047B900 // PSP: Vector_Base::Align(const Vector&)
void Vector_Base::Align(const Vector& v)
{
    Scale(v, DotProduct(*static_cast<Vector*>(this), v));
}

// FUNCTION: PMR 0x0047B930 sym=?Distance@Vector@@QBEMABVPlane@@@Z // PSP: Vector::Distance(const Plane&) const
float Vector::Distance(const Plane& p) const
{
    return DotProduct(p, *this) + p.w;
}

// FUNCTION: PMR 0x0047B950 // PSP: Vector_Base::GetMatrix(Matrix&, const Vector&)
void Vector_Base::GetMatrix(Matrix& m, const Vector& up)
{
    Vector dir;
    dir = *static_cast<Vector*>(this);
    MatrixBasis* out = (MatrixBasis*)&m;
    out->forward = dir;
    out->forward.Normalize();
    out->up = up;
    out->side.Cross(out->up, out->forward);
    out->up.Cross(out->forward, out->side);
    out->side.Normalize();
    out->up.Normalize();
}

// FUNCTION: PMR 0x0047B9C0 // PSP: DistancePlane4(const Plane_Base*, const Vector_Base&, Vector_Base*)
void DistancePlane4(const Plane* planes, const Vector& point, float* out)
{
    out[0] = point.Distance(planes[0]);
    out[1] = point.Distance(planes[1]);
    out[2] = point.Distance(planes[2]);
    out[3] = point.Distance(planes[3]);
}

// FUNCTION: PMR 0x0047BA10 // PSP: SegmentVsSphere(const Vector_Base&, float, const Vector_Base&, const Vector_Base&)
bool SegmentVsSphere(const Vector& center, float radius, const Vector& a, const Vector& b)
{
    float r2 = radius * radius;
    Vector toA;
    toA.Sub(center, a);
    Vector toB;
    toB.Sub(center, b);
    if (toA.MagnitudeSquared() < r2)
        return true;
    if (toB.MagnitudeSquared() < r2)
        return true;
    Vector ab;
    ab.Sub(b, a);
    if (DotProduct(ab, toA) < 0.0f)
        return false;
    Vector ba;
    ba.Negate(ab);
    if (DotProduct(ba, toB) < 0.0f)
        return false;
    Vector cross;
    cross.Cross(ab, toA);
    if (cross.MagnitudeSquared() < ab.MagnitudeSquared() * r2)
        return true;
    return false;
}

// FUNCTION: PMR 0x0047BB20 sym=??RPlane_Base@@QAEAAV0@ABVVector@@0@Z // PSP: Plane_Base::operator()(const Vector&, const Vector&)
Plane_Base& Plane_Base::operator()(const Vector& normal, const Vector& point)
{
    x = normal.x;
    y = normal.y;
    z = normal.z;
    w = -(normal.x * point.x + normal.y * point.y + normal.z * point.z);
    Normalize();
    return *this;
}

// FUNCTION: PMR 0x0047BB60 // PSP: Plane_Base::FastCreate(const Vector&, const Vector&)
Plane_Base& Plane_Base::FastCreate(const Vector& normal, const Vector& point)
{
    x = normal.x;
    y = normal.y;
    z = normal.z;
    w = -DotProduct(normal, point);
    return *this;
}

// FUNCTION: PMR 0x0047BB90 // PSP: Plane_Base::Angle(const Vector&, const Vector&) const
float Plane_Base::Angle(const Vector& a, const Vector& b) const
{
    float angle = SafeAcos(DotProduct(a, b)) * 57.295776f;
    Vector c;
    c.Cross(a, b);
    return DotProduct(*this, c) < 0.0f ? -angle : angle;
}

// FUNCTION: PMR 0x0047BC00 sym=??4Quaternion@@QAEAAV0@ABVVector@@@Z // PSP: Quaternion::operator=(const Vector&)
Quaternion& Quaternion::operator=(const Vector& e)
{
    Quaternion_Base qz;
    Quaternion_Base qx;
    float a = e.x * 0.5f;
    qx.y = 0.0f;
    qx.z = 0.0f;
    qz.x = 0.0f;
    qz.y = 0.0f;
    qx.w = (float)cos(a);
    qx.x = (float)sin(a);
    float c = e.z * 0.5f;
    qz.w = (float)cos(c);
    qz.z = (float)sin(c);
    float b = e.y * 0.5f;
    x = 0.0f;
    z = 0.0f;
    w = (float)cos(b);
    y = (float)sin(b);
    qz *= static_cast<const Quaternion&>(qx);
    *this *= static_cast<const Quaternion&>(qz);
    return *this;
}

// FUNCTION: PMR 0x0047BCA0 // PSP: Matrix_Base::operator()(const Vector&, const Vector&, const Vector&, const Vector&)
void Matrix_Base::operator()(const Vector& r0, const Vector& r1, const Vector& r2, const Vector& pos)
{
    *(Vector*)m[0] = r0;
    *(Vector*)m[1] = r1;
    *(Vector*)m[2] = r2;
    *(Vector*)m[3] = pos;
}

// FUNCTION: PMR 0x0047BCE0 sym=??0Matrix_Base@@QAE@ABVQuaternion@@@Z // PSP: Matrix_Base::Matrix_Base(const Quaternion&)
Matrix_Base::Matrix_Base(const Quaternion& q)
{
    FromQuaternion_(q, 1.0f);
    ((Vector_Base*)m[3])->Zero();
}

// FUNCTION: PMR 0x0047BD00 sym=??0Matrix_Base@@QAE@ABVQuaternion@@M@Z // PSP: Matrix_Base::Matrix_Base(const Quaternion&, const float)
Matrix_Base::Matrix_Base(const Quaternion& q, const float scale)
{
    FromQuaternion_(q, scale);
    ((Vector_Base*)m[3])->Zero();
}

// FUNCTION: PMR 0x0047BD20 // PSP: Matrix_Base::operator*=(const Matrix&)
void Matrix_Base::operator*=(const Matrix& m)
{
    MatrixRows* self = (MatrixRows*)this;
    Vector t;
    t = self->r[0];
    self->r[0].x = (((t.y * m.m[1][0]) + (t.z * m.m[2][0])) + (t.x * m.m[0][0])) + (t.w * m.m[3][0]);
    self->r[0].y = ((t.w * m.m[3][1] + t.y * m.m[1][1]) + t.z * m.m[2][1]) + t.x * m.m[0][1];
    self->r[0].z = (((t.y * m.m[1][2]) + (t.z * m.m[2][2])) + (t.x * m.m[0][2])) + (t.w * m.m[3][2]);
    self->r[0].w = ((t.z * m.m[2][3]) + t.x * m.m[0][3] + t.w * m.m[3][3]) + t.y * m.m[1][3];
    t = self->r[1];
    self->r[1].x = (((t.y * m.m[1][0]) + (t.z * m.m[2][0])) + (t.x * m.m[0][0])) + (t.w * m.m[3][0]);
    self->r[1].y = ((t.w * m.m[3][1] + t.y * m.m[1][1]) + t.z * m.m[2][1]) + t.x * m.m[0][1];
    self->r[1].z = (((t.y * m.m[1][2]) + (t.z * m.m[2][2])) + (t.x * m.m[0][2])) + (t.w * m.m[3][2]);
    self->r[1].w = ((t.z * m.m[2][3] + t.x * m.m[0][3]) + t.w * m.m[3][3]) + (t.y * m.m[1][3]);
    t = self->r[2];
    self->r[2].x = ((t.y * m.m[1][0] + t.z * m.m[2][0]) + t.x * m.m[0][0]) + t.w * m.m[3][0];
    self->r[2].y = ((t.w * m.m[3][1] + t.y * m.m[1][1]) + t.z * m.m[2][1]) + t.x * m.m[0][1];
    self->r[2].z = (((t.y * m.m[1][2]) + (t.z * m.m[2][2])) + (t.x * m.m[0][2])) + (t.w * m.m[3][2]);
    self->r[2].w = (((t.z * m.m[2][3]) + (t.x * m.m[0][3])) + (t.w * m.m[3][3])) + (t.y * m.m[1][3]);
    t = self->r[3];
    self->r[3].x = (((t.y * m.m[1][0]) + (t.z * m.m[2][0])) + (t.x * m.m[0][0])) + (t.w * m.m[3][0]);
    self->r[3].y = ((t.w * m.m[3][1] + t.y * m.m[1][1]) + t.z * m.m[2][1]) + t.x * m.m[0][1];
    self->r[3].z = (((t.y * m.m[1][2]) + (t.z * m.m[2][2])) + (t.x * m.m[0][2])) + (t.w * m.m[3][2]);
    self->r[3].w = (((t.z * m.m[2][3]) + (t.x * m.m[0][3])) + (t.w * m.m[3][3])) + (t.y * m.m[1][3]);
}

// FUNCTION: PMR 0x0047BFC0 // PSP: AABB_Base::operator=(const AABB&)
void AABB_Base::operator=(const AABB& o)
{
    a = o.a;
    b = o.b;
}

// FUNCTION: PMR 0x0047BFE0 // PSP: Vector_Base::operator=(const Quaternion&)
Vector_Base& Vector_Base::operator=(const Quaternion& q)
{
    w = SafeAcos(q.w);
    float s = sinf(w);
    if (fabsf(s) < 1e-8f)
    {
        y = 0.0f;
        z = 0.0f;
        x = 1.0f;
        return *this;
    }
    float inv = 1.0f / s;
    for (int i = 0; i < 3; i++)
        (&x)[i] = inv * (&q.x)[i];
    w += w;
    return *this;
}

// FUNCTION: PMR 0x0047C050 // PSP: Sphere::operator+=(const Sphere&)
void Sphere::operator+=(const Sphere& o)
{
    Sphere d;
    d = o;
    d -= *this;
    float lsq = d.MagnitudeSquared();
    float dr = o.w - w;
    if (dr * dr >= lsq)
    {
        if (o.w > w)
            *this = o;
    }
    else
    {
        float dist = sqrtf(lsq);
        w = (dist + w + o.w) * 0.5f;
        if (dist > 0.0f)
        {
            d *= dr / dist;
            Vector_Base::operator+=(d);
        }
    }
}

struct Vector_Base::_Prof { static Profile opQuaternion, negate, normalize, fastNormalize, add, sub, scale, scaleAdd, scaleSub, mul, cross, transform, invtransform, transform3x3, invtransform3x3, flatten, project, align, reflect, magnitude, magnitude2, distancev, distancep, distance2, comparedist, dot, distance4, minmax, segmentplane, segmentsphere, spheresphere; };
struct Vector3::_Prof { static Profile transform, invTransform, transform3x3, invTransform3x3; };
struct Vector2::_Prof { static Profile add, sub, mul, distance; };
struct Quaternion_Base::_Prof { static Profile opVector, opMatrix, opAxisAngle, multiply, normalize; };
struct Matrix_Base::_Prof { static Profile opQuaternion, opRotation, invert, scale, multiply, multiply3; };

// GLOBAL: PMR 0x0080DA48
Vector3 Vector3::m_zero;
// GLOBAL: PMR 0x0080DA38
Rotator Rotator::m_zero;

// DYNINIT: PMR 0x004F6A10
ProfileContainer g_profMath;
// DYNINIT: PMR 0x004F6A20
Vector Vector_Base::m_zero(0.0f, 0.0f, 0.0f, 1.0f);
// DYNINIT: PMR 0x004F6A40
ProfileContainer Vector_Base::m_stats;
// DYNINIT: PMR 0x004F6A50
Profile Vector_Base::_Prof::opQuaternion;
// DYNINIT: PMR 0x004F6A60
Profile Vector_Base::_Prof::negate;
// DYNINIT: PMR 0x004F6A70
Profile Vector_Base::_Prof::normalize;
// DYNINIT: PMR 0x004F6A80
Profile Vector_Base::_Prof::fastNormalize;
// DYNINIT: PMR 0x004F6A90
Profile Vector_Base::_Prof::add;
// DYNINIT: PMR 0x004F6AA0
Profile Vector_Base::_Prof::sub;
// DYNINIT: PMR 0x004F6AB0
Profile Vector_Base::_Prof::scale;
// DYNINIT: PMR 0x004F6AC0
Profile Vector_Base::_Prof::scaleAdd;
// DYNINIT: PMR 0x004F6AD0
Profile Vector_Base::_Prof::scaleSub;
// DYNINIT: PMR 0x004F6AE0
Profile Vector_Base::_Prof::mul;
// DYNINIT: PMR 0x004F6AF0
Profile Vector_Base::_Prof::cross;
// DYNINIT: PMR 0x004F6B00
Profile Vector_Base::_Prof::transform;
// DYNINIT: PMR 0x004F6B10
Profile Vector_Base::_Prof::invtransform;
// DYNINIT: PMR 0x004F6B20
Profile Vector_Base::_Prof::transform3x3;
// DYNINIT: PMR 0x004F6B30
Profile Vector_Base::_Prof::invtransform3x3;
// DYNINIT: PMR 0x004F6B40
Profile Vector_Base::_Prof::flatten;
// DYNINIT: PMR 0x004F6B50
Profile Vector_Base::_Prof::project;
// DYNINIT: PMR 0x004F6B60
Profile Vector_Base::_Prof::align;
// DYNINIT: PMR 0x004F6B70
Profile Vector_Base::_Prof::reflect;
// DYNINIT: PMR 0x004F6B80
Profile Vector_Base::_Prof::magnitude;
// DYNINIT: PMR 0x004F6B90
Profile Vector_Base::_Prof::magnitude2;
// DYNINIT: PMR 0x004F6BA0
Profile Vector_Base::_Prof::distancev;
// DYNINIT: PMR 0x004F6BB0
Profile Vector_Base::_Prof::distancep;
// DYNINIT: PMR 0x004F6BC0
Profile Vector_Base::_Prof::distance2;
// DYNINIT: PMR 0x004F6BD0
Profile Vector_Base::_Prof::comparedist;
// DYNINIT: PMR 0x004F6BE0
Profile Vector_Base::_Prof::dot;
// DYNINIT: PMR 0x004F6BF0
Profile Vector_Base::_Prof::distance4;
// DYNINIT: PMR 0x004F6C00
Profile Vector_Base::_Prof::minmax;
// DYNINIT: PMR 0x004F6C10
Profile Vector_Base::_Prof::segmentplane;
// DYNINIT: PMR 0x004F6C20
Profile Vector_Base::_Prof::segmentsphere;
// DYNINIT: PMR 0x004F6C30
Profile Vector_Base::_Prof::spheresphere;
// DYNINIT: PMR 0x004F6C40
ProfileContainer Vector3::m_stats;
// DYNINIT: PMR 0x004F6C50
Profile Vector3::_Prof::transform;
// DYNINIT: PMR 0x004F6C60
Profile Vector3::_Prof::invTransform;
// DYNINIT: PMR 0x004F6C70
Profile Vector3::_Prof::transform3x3;
// DYNINIT: PMR 0x004F6C80
Profile Vector3::_Prof::invTransform3x3;
// DYNINIT: PMR 0x004F6C90
ProfileContainer Vector2::m_stats;
// DYNINIT: PMR 0x004F6CA0
Profile Vector2::_Prof::add;
// DYNINIT: PMR 0x004F6CB0
Profile Vector2::_Prof::sub;
// DYNINIT: PMR 0x004F6CC0
Profile Vector2::_Prof::mul;
// DYNINIT: PMR 0x004F6CD0
Profile Vector2::_Prof::distance;
// DYNINIT: PMR 0x004F6CE0
ProfileContainer Plane_Base::m_stats;
// DYNINIT: PMR 0x004F6CF0
Profile Plane_Base::_Prof::opVector;
// DYNINIT: PMR 0x004F6D00
Profile Plane_Base::_Prof::opTriangle;
// DYNINIT: PMR 0x004F6D10
Profile Plane_Base::_Prof::opFastVector;
// DYNINIT: PMR 0x004F6D20
Profile Plane_Base::_Prof::reverse;
// DYNINIT: PMR 0x004F6D30
Profile Plane_Base::_Prof::normalize;
// DYNINIT: PMR 0x004F6D40
Profile Plane_Base::_Prof::findx;
// DYNINIT: PMR 0x004F6D50
Profile Plane_Base::_Prof::findy;
// DYNINIT: PMR 0x004F6D60
Profile Plane_Base::_Prof::findz;
// DYNINIT: PMR 0x004F6D70
Quaternion Quaternion_Base::m_identity(Vector_Base::m_zero);
// DYNINIT: PMR 0x004F6D80
ProfileContainer Quaternion_Base::m_stats;
// DYNINIT: PMR 0x004F6D90
Profile Quaternion_Base::_Prof::opVector;
// DYNINIT: PMR 0x004F6DA0
Profile Quaternion_Base::_Prof::opMatrix;
// DYNINIT: PMR 0x004F6DB0
Profile Quaternion_Base::_Prof::opAxisAngle;
// DYNINIT: PMR 0x004F6DC0
Profile Quaternion_Base::_Prof::multiply;
// DYNINIT: PMR 0x004F6DD0
Profile Quaternion_Base::_Prof::normalize;
// DYNINIT: PMR 0x004F6DE0
Matrix Matrix_Base::m_identity(0.0f, 0.0f, 0.0f);
// DYNINIT: PMR 0x004F6E00
ProfileContainer Matrix_Base::m_stats;
// DYNINIT: PMR 0x004F6E10
Profile Matrix_Base::_Prof::opQuaternion;
// DYNINIT: PMR 0x004F6E20
Profile Matrix_Base::_Prof::opRotation;
// DYNINIT: PMR 0x004F6E30
Profile Matrix_Base::_Prof::invert;
// DYNINIT: PMR 0x004F6E40
Profile Matrix_Base::_Prof::scale;
// DYNINIT: PMR 0x004F6E50
Profile Matrix_Base::_Prof::multiply;
// DYNINIT: PMR 0x004F6E60
Profile Matrix_Base::_Prof::multiply3;
// DYNINIT: PMR 0x004F6E70
ProfileContainer AABB_Base::m_stats;
// DYNINIT: PMR 0x004F6E80
Profile AABB_Base::_Prof::opVector;
// DYNINIT: PMR 0x004F6E90
Profile AABB_Base::_Prof::transform;
// DYNINIT: PMR 0x004F6EA0
Profile AABB_Base::_Prof::intRay;
// DYNINIT: PMR 0x004F6EB0
Profile AABB_Base::_Prof::intPlane;
// DYNINIT: PMR 0x004F6EC0
Profile AABB_Base::_Prof::intSphere;
// DYNINIT: PMR 0x004F6ED0
Profile AABB_Base::_Prof::intBox;
