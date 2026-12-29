// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

template <class T>
IGOR_INLINE std::wostream &operator<<(std::wostream &ostr, const iaQuaternion<T> &q)
{
    ostr << "(" << q._w << ", " << q._x << ", " << q._y << ", " << q._z << ")";
    return ostr;
}

/*template <class T>
iaQuaternion<T> slerp(iaQuaternion<T> qa, iaQuaternion<T> qb, T t)
{
    iaQuaternion<T> qm;
    // Calculate angle between them.
    T cosHalfTheta = qa.w * qb.w + qa.x * qb.x + qa.y * qb.y + qa.z * qb.z;

    // if qa=qb or qa=-qb then theta = 0 and we can return qa
    if (abs(cosHalfTheta) >= 1.0)
    {
        qm.w = qa.w;qm.x = qa.x;qm.y = qa.y;qm.z = qa.z;
        return qm;
    }

    // Calculate temporary values.
    double halfTheta = acos(cosHalfTheta);
    double sinHalfTheta = sqrt(1.0 - cosHalfTheta*cosHalfTheta);
    // if theta = 180 degrees then result is not fully defined
    // we could rotate around any axis normal to qa or qb
    if (fabs(sinHalfTheta) < 0.001){ // fabs is float32ing point absolute
        qm.w = (qa.w * 0.5 + qb.w * 0.5);
        qm.x = (qa.x * 0.5 + qb.x * 0.5);
        qm.y = (qa.y * 0.5 + qb.y * 0.5);
        qm.z = (qa.z * 0.5 + qb.z * 0.5);
        return qm;
    }
    double ratioA = sin((1 - t) * halfTheta) / sinHalfTheta;
    double ratioB = sin(t * halfTheta) / sinHalfTheta;
    //calculate iaQuaternion.
    qm.w = (qa.w * ratioA + qb.w * ratioB);
    qm.x = (qa.x * ratioA + qb.x * ratioB);
    qm.y = (qa.y * ratioA + qb.y * ratioB);
    qm.z = (qa.z * ratioA + qb.z * ratioB);
    return qm;
}*/

/*template <class T>
void iaQuaternion<T>::slerp(iaQuaternion<T> q1, iaQuaternion<T> q2, T t)
{
    T angle = q1.dot(q2);

    if (angle < (T)0.0)
    {
        q1 *= (T)-1.0;
        angle *= (T)-1.0;
    }

    T scale;
    T invscale;

    if ((angle + (T)1.0) >(T)0.05)
    {
        if (((T)1.0 - angle) >= (T)0.05)  // spherical interpolation
        {
            T theta = (T)acos(angle);
            T invsintheta = (T)1.0 / (T)sin(theta);
            scale = (T)sin(theta * ((T)1.0 - t)) * invsintheta;
            invscale = (T)sin(theta * t) * invsintheta;
        }
        else // linear interploation
        {
            scale = (T)1.0 - t;
            invscale = t;
        }
    }
    else
    {
        q2.set(-q1._y, q1._x, -q1._w, q1._z);
        scale = (T)sin((T)M_PI * ((T)0.5 - t));
        invscale = (T)sin((T)M_PI * t);
    }

    *this = (q1*scale) + (q2*invscale);
}*/

template <class T>
iaQuaternion<T>::iaQuaternion()
{
    identity();
}

template <class T>
iaQuaternion<T>::iaQuaternion(T w, T x, T y, T z)
{
    set(w, x, y, z);
}

template <class T>
iaQuaternion<T>::iaQuaternion(T x, T y, T z)
{
    set(0, x, y, z);
}

template <class T>
iaQuaternion<T>::iaQuaternion(const iaQuaternion<T> &other)
{
    _w = other._w;
    _x = other._x;
    _y = other._y;
    _z = other._z;
}

template <class T>
iaQuaternion<T> iaQuaternion<T>::operator*(T scalar) const
{
    return {
        _w * scalar,
        _x * scalar,
        _y * scalar,
        _z * scalar};
}

template <class T>
iaQuaternion<T> &iaQuaternion<T>::operator*=(T scalar)
{
    _w *= scalar;
    _x *= scalar;
    _y *= scalar;
    _z *= scalar;
    return *this;
}

template <class T>
void iaQuaternion<T>::set(T w, T x, T y, T z)
{
    _w = w;
    _x = x;
    _y = y;
    _z = z;
}

template <class T>
const iaQuaternion<T> iaQuaternion<T>::fromAxisAngle(const iaVector3<T> &axis, T angle)
{
    /*T sha = sin(angle * 0.5);

    _w = cos(angle * 0.5);
    _x = axis._x * sha;
    _y = axis._y * sha;
    _z = axis._z * sha;*/

    T halfAngle = angle * 0.5;

    T sin_2 = sin(halfAngle);
    T cos_2 = cos(halfAngle);

    T sin_norm = sin_2 / sqrt(axis._x * axis._x + axis._y * axis._y + axis._z * axis._z);

    return {cos_2, axis._x * sin_norm, axis._y * sin_norm, axis._z * sin_norm};
}

template <class T>
void iaQuaternion<T>::toAxisAngle(iaVector3<T> &axis, T &angle) const
{
    T scale = sqrt(_x * _x + _y * _y + _z * _z);

    if (std::abs(scale) < static_cast<T>(0.000001))
    {
        angle = static_cast<T>(0.0);
        axis.set(static_cast<T>(0.0), static_cast<T>(1.0), static_cast<T>(0.0));
    }
    else
    {
        T inv = static_cast<T>(1.0) / scale;
        T clampedW = std::clamp(_w, static_cast<T>(-1.0), static_cast<T>(1.0));
        angle = static_cast<T>(2.0) * std::acos(clampedW);
        axis.set(_x * inv, _y * inv, _z * inv);
    }
}

template <class T>
void iaQuaternion<T>::negate()
{
    _w *= -1;
    _x *= -1;
    _y *= -1;
    _z *= -1;
}

template <class T>
void iaQuaternion<T>::identity()
{
    _w = 1;
    _x = 0;
    _y = 0;
    _z = 0;
}

template <class T>
iaQuaternion<T> &iaQuaternion<T>::operator=(const iaQuaternion<T> &other)
{
    _w = other._w;
    _x = other._x;
    _y = other._y;
    _z = other._z;
    return *this;
}

template <class T>
bool iaQuaternion<T>::operator==(const iaQuaternion<T> &other) const
{
    return (fabs(_w - other._w) <= 0.0000001 &&
            fabs(_x - other._x) <= 0.0000001 &&
            fabs(_y - other._y) <= 0.0000001 &&
            fabs(_z - other._z) <= 0.0000001);
}

template <class T>
bool iaQuaternion<T>::operator!=(const iaQuaternion<T> &other) const
{
    return (fabs(_w - other._w) > 0.0000001 ||
            fabs(_x - other._x) > 0.0000001 ||
            fabs(_y - other._y) > 0.0000001 ||
            fabs(_z - other._z) > 0.0000001);
}

template <class T>
iaQuaternion<T> iaQuaternion<T>::operator+(const iaQuaternion<T> &other) const
{
    return {_w + other._w,
            _x + other._x,
            _y + other._y,
            _z + other._z};
}

template <class T>
iaQuaternion<T> &iaQuaternion<T>::operator+=(const iaQuaternion<T> &other)
{
    _w += other._w;
    _x += other._x;
    _y += other._y;
    _z += other._z;
    return *this;
}

template <class T>
iaQuaternion<T> iaQuaternion<T>::operator-(const iaQuaternion<T> &other) const
{
    return {_w - other._w,
            _x - other._x,
            _y - other._y,
            _z - other._z};
}

template <class T>
iaQuaternion<T> &iaQuaternion<T>::operator-=(const iaQuaternion<T> &other)
{
    _w -= other._w;
    _x -= other._x;
    _y -= other._y;
    _z -= other._z;
    return *this;
}

template <class T>
iaQuaternion<T> iaQuaternion<T>::operator*(const iaQuaternion<T> &other) const
{
    return iaQuaternion<T>(*this) *= other;
}

template <class T>
iaQuaternion<T> &iaQuaternion<T>::operator*=(const iaQuaternion<T> &other)
{
    const T w1 = _w;
    const T x1 = _x;
    const T y1 = _y;
    const T z1 = _z;

    const T &w2 = other._w;
    const T &x2 = other._x;
    const T &y2 = other._y;
    const T &z2 = other._z;

    _w = w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2;
    _x = w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2;
    _y = w1 * y2 + y1 * w2 + z1 * x2 - x1 * z2;
    _z = w1 * z2 + z1 * w2 + x1 * y2 - y1 * x2;
    return *this;
}

template <class T>
const iaQuaternion<T> iaQuaternion<T>::fromEuler(T pitch, T yaw, T roll)
{
    /*T cr = cos(roll * 0.5);
    T sr = sin(roll * 0.5);
    T cp = cos(pitch * 0.5);
    T sp = sin(pitch * 0.5);
    T cy = cos(yaw * 0.5);
    T sy = sin(yaw * 0.5);

    return {cr * cp * cy + sr * sp * sy,
            sr * cp * cy - cr * sp * sy,
            cr * sp * cy + sr * cp * sy,
            cr * cp * sy - sr * sp * cy};*/

    double halfPitch = pitch * 0.5;
    double halfYaw = yaw * 0.5;
    double halfRoll = roll * 0.5;

    double cx = cos(halfPitch);
    double sx = sin(halfPitch);
    double cy = cos(halfYaw);
    double sy = sin(halfYaw);
    double cz = cos(halfRoll);
    double sz = sin(halfRoll);

    return {cx * cy * cz + sx * sy * sz,
            sx * cy * cz - cx * sy * sz,
            cx * sy * cz + sx * cy * sz,
            cx * cy * sz - sx * sy * cz};
}

template <class T>
const iaVector3<T> iaQuaternion<T>::toEuler() const
{
    iaVector3<T> result;

    const T sp = (_w * _y - _z * _x) * static_cast<T>(2.0);
    if (std::abs(sp) >= static_cast<T>(1.0) - static_cast<T>(1e-6))
    {
        result[0] = static_cast<T>(2.0) * std::atan2(_x, _w);
        result[1] = std::copysign(static_cast<T>(M_PI * 0.5), sp);
        result[2] = static_cast<T>(0.0);
        return result;
    }

    const T sr = (_w * _x + _y * _z) * static_cast<T>(2.0);
    const T cr = static_cast<T>(1.0) - ((_x * _x + _y * _y) * static_cast<T>(2.0));
    result[0] = std::atan2(sr, cr);

    result[1] = std::asin(sp);

    const T sy = (_w * _z + _x * _y) * static_cast<T>(2.0);
    const T cy = static_cast<T>(1.0) - ((_y * _y + _z * _z) * static_cast<T>(2.0));
    result[2] = std::atan2(sy, cy);

    return result;
}

template <class T>
const iaQuaternion<T> iaQuaternion<T>::fromEuler(const iaVector3<T> &vec)
{
    return fromEuler(vec._x, vec._y, vec._z);
}

template <class T>
IGOR_INLINE const T *iaQuaternion<T>::getData() const
{
    return &_w;
}

template <class T>
IGOR_INLINE T *iaQuaternion<T>::getData()
{
    return &_w;
}

template <class T>
IGOR_INLINE iaQuaternion<T> iaQuaternion<T>::normalize() const
{
    const T d = 1.0 / norm();
    return {_w * d, _x * d, _y * d, _z * d};
}

template <class T>
T dotProduct(iaQuaternion<T> a, iaQuaternion<T> b)
{
    return a._x * b._x + a._y * b._y + a._z * b._z + a._w * b._w;
}

template <class T>
iaQuaternion<T> slerp(iaQuaternion<T> a, iaQuaternion<T> b, T t)
{
    // Only unit quaternions are valid rotations.
    // Normalize to avoid undefined script.
    a = a.normalize();
    b = b.normalize();

    // Compute the cosine of the angle between the two vectors.
    T dot = dotProduct(a, b);

    // If the dot product is negative, slerp won't take
    // the shorter path. Note that b and -b are equivalent when
    // the negation is applied to all four components. Fix by
    // reversing one quaternion.
    if (dot < 0.0)
    {
        b *= (T)-1;
        dot = -dot;
    }

    T DOT_THRESHOLD = 0.9995;
    if (dot > DOT_THRESHOLD)
    {
        // If the inputs are too close for comfort, linearly interpolate
        // and normalize the result.

        iaQuaternion<T> result = a + (b - a) * t;
        return result.normalize();
    }

    // Since dot is in range [0, DOT_THRESHOLD], acos is safe
    T theta_0 = acos(dot);        // theta_0 = angle between input vectors
    T theta = theta_0 * t;        // theta = angle between a and result
    T sin_theta = sin(theta);     // compute this value only once
    T sin_theta_0 = sin(theta_0); // compute this value only once

    T s0 = cos(theta) - dot * sin_theta / sin_theta_0; // == sin(theta_0 - theta) / sin(theta_0)
    T s1 = sin_theta / sin_theta_0;

    return (a * s0) + (b * s1);
}

template <class T>
const iaQuaternion<T> iaQuaternion<T>::conjugate() const
{
    return {_w, -_x, -_y, -_z};
}

template <class T>
T iaQuaternion<T>::magnitude2() const
{
    return _w * _w + _x * _x + _y * _y + _z * _z;
}

template <class T>
iaQuaternion<T> iaQuaternion<T>::inverse() const
{
    T mag = magnitude2();
    if (mag == 0.0)
    {
        con_err("Cannot invert a zero-magnitude quaternion.");
        return iaQuaternion<T>();
    }

    iaQuaternion<T> conj = conjugate();
    return {conj._w / mag, conj._x / mag, conj._y / mag, conj._z / mag};
}

template <class T>
const iaVector3<T> iaQuaternion<T>::rotate(const iaVector3<T> &vec) const
{
    /*iaQuaternion<T> p(0, vec._x, vec._y, vec._z);

    iaQuaternion<T> c = (*this).conjugate();

    iaQuaternion<T> result = (*this) * p * c;

    return {result._x, result._y, result._z};*/

    // t = 2q x v
    T tx = 2. * (_y * vec._z - _z * vec._y);
    T ty = 2. * (_z * vec._x - _x * vec._z);
    T tz = 2. * (_x * vec._y - _y * vec._x);

    // v + w t + q x t
    return {vec._x + _w * tx + _y * tz - _z * ty,
            vec._y + _w * ty + _z * tx - _x * tz,
            vec._z + _w * tz + _x * ty - _y * tx};
}

template <class T>
T iaQuaternion<T>::dot(const iaQuaternion<T> &other) const
{
    return _w * other._w + _x * other._x + _y * other._y + _z * other._z;
}

template <class T>
IGOR_INLINE T iaQuaternion<T>::norm() const
{
    return sqrt(_w * _w + _x * _x + _y * _y + _z * _z);
}

template <class T>
T iaQuaternion<T>::normSquared() const
{
    return _w * _w + _x * _x + _y * _y + _z * _z;
}

template <class T>
const iaMatrix<T> iaQuaternion<T>::toMatrix() const
{
    const T xx = _x * _x;
    const T yy = _y * _y;
    const T zz = _z * _z;
    const T xy = _x * _y;
    const T xz = _x * _z;
    const T yz = _y * _z;
    const T wx = _w * _x;
    const T wy = _w * _y;
    const T wz = _w * _z;

    iaMatrix<T> result;
    result[0] = 1.0 - 2.0 * (yy + zz);
    result[1] = 2.0 * (xy + wz);
    result[2] = 2.0 * (xz - wy);

    result[4] = 2.0 * (xy - wz);
    result[5] = 1.0 - 2.0 * (xx + zz);
    result[6] = 2.0 * (yz + wx);

    result[8] = 2.0 * (xz + wy);
    result[9] = 2.0 * (yz - wx);
    result[10] = 1.0 - 2.0 * (xx + yy);

    return result;
}

template <class T>
const iaQuaternion<T> iaQuaternion<T>::fromMatrix(const iaMatrix<T> &matrix)
{
    const T m00 = matrix[0];
    const T m10 = matrix[1];
    const T m20 = matrix[2];
    const T m01 = matrix[4];
    const T m11 = matrix[5];
    const T m21 = matrix[6];
    const T m02 = matrix[8];
    const T m12 = matrix[9];
    const T m22 = matrix[10];

    const T trace = m00 + m11 + m22;
    T w, x, y, z;

    if (trace > static_cast<T>(0.0))
    {
        const T s = std::sqrt(trace + static_cast<T>(1.0)) * static_cast<T>(2.0);
        w = static_cast<T>(0.25) * s;
        x = (m21 - m12) / s;
        y = (m02 - m20) / s;
        z = (m10 - m01) / s;
    }
    else if (m00 > m11 && m00 > m22)
    {
        const T s = std::sqrt(static_cast<T>(1.0) + m00 - m11 - m22) * static_cast<T>(2.0);
        w = (m21 - m12) / s;
        x = static_cast<T>(0.25) * s;
        y = (m01 + m10) / s;
        z = (m02 + m20) / s;
    }
    else if (m11 > m22)
    {
        const T s = std::sqrt(static_cast<T>(1.0) + m11 - m00 - m22) * static_cast<T>(2.0);
        w = (m02 - m20) / s;
        x = (m01 + m10) / s;
        y = static_cast<T>(0.25) * s;
        z = (m12 + m21) / s;
    }
    else
    {
        const T s = std::sqrt(static_cast<T>(1.0) + m22 - m00 - m11) * static_cast<T>(2.0);
        w = (m10 - m01) / s;
        x = (m02 + m20) / s;
        y = (m12 + m21) / s;
        z = static_cast<T>(0.25) * s;
    }

    return iaQuaternion<T>(w, x, y, z).normalize();
}
