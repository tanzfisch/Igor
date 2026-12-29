// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

template <class T, typename>
iAny::iAny(T &&value)
{
    if constexpr (std::is_same_v<std::decay_t<T>, const char *> ||
                  std::is_same_v<std::decay_t<T>, char *>)
    {
        _data.emplace<iaString>(value);
    }
    else
    {
        _data = std::forward<T>(value);
    }
}

template <typename T>
T iAny::getValue() const
{
    try
    {
        return std::any_cast<T>(_data);
    }
    catch (const std::exception &e)
    {
        con_crit("invalid any cast");
    }

    return T();
}