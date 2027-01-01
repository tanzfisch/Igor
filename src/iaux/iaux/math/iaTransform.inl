// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

template <class T>
IGOR_INLINE std::wostream &operator<<(std::wostream &ostr, const iaTransform<T> &transform)
{
    ostr << "t" << transform._position << " r" << transform._orientation << " s" << transform._scale;
    return ostr;
}

template <class T>
iaTransform<T>::iaTransform(const iaVector3<T> &position, const iaQuaternion<T> orientation, const iaVector3<T> &scale)
{
    _position = position;
    _orientation = orientation;
    _scale = scale;
}

template <class T>
iaTransform<T>::iaTransform(const iaVector3<T> &position, const iaVector3<T> &eulerOrientation, const iaVector3<T> &scale)
{
    _position = position;
    _orientation = iaQuaternion<T>::fromEuler(eulerOrientation);
    _scale = scale;
}

template <class T>
void iaTransform<T>::set(const iaVector3<T> &position, const iaQuaternion<T> orientation, const iaVector3<T> &scale)
{
    _position = position;
    _orientation = orientation;
    _scale = scale;
}

template <class T>
iaTransform<T>::iaTransform()
{
    identity();
}

template <class T>
iaTransform<T> lerp(const iaTransform<T> &a, const iaTransform<T> &b, T t)
{
    iaTransform<T> result;

    result._position = lerp(a._position, b._position, t);
    result._scale = lerp(a._scale, b._scale, t);
    result._orientation = slerp(a._orientation, b._orientation, t);

    return result;
}

template <class T>
IGOR_INLINE const iaMatrix<T> iaTransform<T>::getMatrix() const
{
    iaMatrix<T> matrix;
    matrix.translate(_position);
    matrix *= _orientation.toMatrix();
    matrix.scale(_scale);
    return matrix;
}

template <class T>
iaTransform<T> iaTransform<T>::fromMatrix(const iaMatrix<T> &matrix)
{
    iaTransform<T> result;
    result._position = matrix._pos;

    T sx = matrix._right.length();
    T sy = matrix._top.length();
    T sz = matrix._depth.length();

    const T det = matrix._right.dot(matrix._top % matrix._depth);
    if (det < static_cast<T>(0))
    {
        sx = -sx;
    }

    result._scale.set(sx, sy, sz);

    iaMatrix<T> rotMat;
    if (sx != static_cast<T>(0))
    {
        rotMat._right = matrix._right / sx;
    }
    if (sy != static_cast<T>(0))
    {
        rotMat._top = matrix._top / sy;
    }
    if (sz != static_cast<T>(0))
    {
        rotMat._depth = matrix._depth / sz;
    }

    result._orientation = iaQuaternion<T>::fromMatrix(rotMat);
    return result;
}

template <class T>
IGOR_INLINE bool iaTransform<T>::hasScale() const
{
    return _scale != iaVector3<T>(1, 1, 1);
}

template <class T>
IGOR_INLINE bool iaTransform<T>::hasTranslation() const
{
    return _position != iaVector3<T>();
}

template <class T>
IGOR_INLINE bool iaTransform<T>::hasRotation() const
{
    return _orientation != iaQuaternion<T>();
}

template <class T>
IGOR_INLINE bool iaTransform<T>::operator==(const iaTransform<T> &other) const
{
    if (_position != other._position)
    {
        return false;
    }
    if (_orientation != other._orientation)
    {
        return false;
    }
    if (_scale != other._scale)
    {
        return false;
    }

    return true;
}

template <class T>
IGOR_INLINE bool iaTransform<T>::operator!=(const iaTransform<T> &other) const
{
    return !(*this == other);
}

template <class T>
IGOR_INLINE iaTransform<T> iaTransform<T>::operator*(const iaTransform<T> &other)
{
    iaTransform<T> transform;

    transform._scale = _scale * other._scale;
    transform._orientation = _orientation * other._orientation;
    transform._position = _orientation.rotate(_scale * other._position) + _position;

    return transform;
}

template <class T>
IGOR_INLINE void iaTransform<T>::operator*=(const iaTransform<T> &other)
{
    (*this) = (*this) * other;
}

template <class T>
void iaTransform<T>::identity()
{
    _position.set(0.0, 0.0, 0.0);
    _orientation.set(1.0, 0.0, 0.0, 0.0);
    _scale.set(1.0, 1.0, 1.0);
}

template <class T>
iaVector3<T> iaTransform<T>::applyTo(const iaVector3<T> &vec) const
{
    iaVector3<T> result = vec * _scale;
    result = _orientation.rotate(result);
    return result + _position;
}

template <class T>
iaTransform<T> iaTransform<T>::inverse() const
{
    iaTransform<T> result;
    result._scale.set(1.0 / _scale._x, 1.0 / _scale._y, 1.0 / _scale._z);
    result._orientation = _orientation.inverse();

    auto negPos = _position;
    negPos.negate();
    const auto unrotated = result._orientation.rotate(negPos);
    result._position = unrotated * result._scale;

    return result;
}