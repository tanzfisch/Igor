// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

template <typename F>
iQuadtree<F>::iQuadtree(const iaRectangle<F> &box, const uint32 splitThreshold, const uint32 maxDepth)
    : _splitThreshold(splitThreshold), _maxDepth(maxDepth)
{
    _root = std::make_shared<iQuadtreeNode>();
    _root->_box = box;
}

template <typename F>
iaRectangle<F> iQuadtree<F>::getLooseBox(const std::shared_ptr<iQuadtreeNode> &node) const
{
    const iaRectangle<F> &box = node->_box;
    const F padFactor = (LOOSENESS - static_cast<F>(1)) * static_cast<F>(0.5);
    const F padX = box._width * padFactor;
    const F padY = box._height * padFactor;
    return iaRectangle<F>(box._x - padX, box._y - padY, box._width * LOOSENESS, box._height * LOOSENESS);
}

template <typename F>
bool iQuadtree<F>::fitsInNode(const std::shared_ptr<iQuadtreeNode> &node, F radius) const
{
    const F factor = (LOOSENESS - static_cast<F>(1)) * static_cast<F>(0.5);
    return radius <= node->_box._width * factor && radius <= node->_box._height * factor;
}

template <typename F>
bool iQuadtree<F>::fitsInChild(const std::shared_ptr<iQuadtreeNode> &node, F radius) const
{
    const F factor = (LOOSENESS - static_cast<F>(1)) * static_cast<F>(0.25);
    return radius <= node->_box._width * factor && radius <= node->_box._height * factor;
}

template <typename F>
uint32 iQuadtree<F>::getChildIndex(const std::shared_ptr<iQuadtreeNode> &node, const iaVector2<F> &position) const
{
    const iaVector2<F> center = node->_box.getCenter();
    uint32 childIndex = 0;

    if (position._x > center._x)
    {
        childIndex |= 1;
    }

    if (position._y > center._y)
    {
        childIndex |= 2;
    }

    return childIndex;
}

template <typename F>
void iQuadtree<F>::query(const iaCircle<F> &circle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects)
{
    for (const auto &ud : _root->_objects)
    {
        if (iIntersection::intersects(ud->_circle, circle))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(_root) && iIntersection::intersects(circle, getLooseBox(_root)))
    {
        for (int i = 0; i < 4; ++i)
        {
            const std::shared_ptr<iQuadtreeNode> &child = _root->_children[i];
            if (iIntersection::intersects(circle, getLooseBox(child)))
            {
                queryInternal(child, circle, objects);
            }
        }
    }
}

template <typename F>
void iQuadtree<F>::query(const iaRectangle<F> &rectangle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects)
{
    for (const auto &ud : _root->_objects)
    {
        if (iIntersection::intersects(ud->_circle, rectangle))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(_root) && iIntersection::intersects(rectangle, getLooseBox(_root)))
    {
        for (int i = 0; i < 4; ++i)
        {
            const std::shared_ptr<iQuadtreeNode> &child = _root->_children[i];
            if (iIntersection::intersects(rectangle, getLooseBox(child)))
            {
                queryInternal(child, rectangle, objects);
            }
        }
    }
}

template <typename F>
void iQuadtree<F>::queryInternal(const std::shared_ptr<iQuadtreeNode> &node, const iaRectangle<F> &rectangle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects)
{
    for (const auto &ud : node->_objects)
    {
        if (iIntersection::intersects(ud->_circle, rectangle))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(node))
    {
        for (int i = 0; i < 4; ++i)
        {
            const std::shared_ptr<iQuadtreeNode> &child = node->_children[i];
            if (iIntersection::intersects(rectangle, getLooseBox(child)))
            {
                queryInternal(child, rectangle, objects);
            }
        }
    }
}

template <typename F>
void iQuadtree<F>::queryInternal(const std::shared_ptr<iQuadtreeNode> &node, const iaCircle<F> &circle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects)
{
    for (const auto &ud : node->_objects)
    {
        if (iIntersection::intersects(ud->_circle, circle))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(node))
    {
        for (int i = 0; i < 4; ++i)
        {
            const std::shared_ptr<iQuadtreeNode> &child = node->_children[i];
            if (iIntersection::intersects(circle, getLooseBox(child)))
            {
                queryInternal(child, circle, objects);
            }
        }
    }
}

template <typename F>
void iQuadtree<F>::update(const std::shared_ptr<iQuadtreeObject> object, const iaVector2<F> &position)
{
    con_assert(object != nullptr, "zero pointer");

    if (object->_circle._center == position)
    {
        return;
    }

    update(object, iaCircle<F>(position, object->_circle._radius));
}

template <typename F>
void iQuadtree<F>::update(const std::shared_ptr<iQuadtreeObject> object, const iaCircle<F> &circle)
{
    con_assert(object != nullptr, "zero pointer");

    if (object->_circle == circle)
    {
        return;
    }

    std::shared_ptr<iQuadtreeNode> node = object->_parent.lock();
    if (!node)
    {
        return;
    }

    const bool stillInNodeBounds = iIntersection::intersects(circle._center, node->_box);
    const bool stillFitsNode = (node == _root) || fitsInNode(node, circle._radius);
    const bool wouldDescend = !isLeaf(node) && fitsInChild(node, circle._radius);

    if (stillInNodeBounds && stillFitsNode && !wouldDescend)
    {
        object->_circle = circle;
        return;
    }

    remove(object);
    object->_circle = circle;
    insert(object);
}

template <typename F>
void iQuadtree<F>::insert(const std::shared_ptr<iQuadtreeObject> object)
{
    con_assert(object != nullptr, "zero pointer");

    if (object->_parent.lock() != nullptr)
    {
        return;
    }

    if (!iIntersection::intersects(object->_circle._center, _root->_box))
    {
        con_err("position out of bounds ");
        return;
    }

    insertInternal(_root, object, 0);
}

template <typename F>
void iQuadtree<F>::split(const std::shared_ptr<iQuadtreeNode> &node)
{
    /*  +----+----+-> X
        | C0 | C1 |
        +----+----+
        | C2 | C3 |
        +----+----+
        |
        v
        y
    */
    const iaRectangle<F> &nodeBox = node->_box;
    const F halfWidth = nodeBox._width * static_cast<F>(0.5);
    const F halfHeight = nodeBox._height * static_cast<F>(0.5);

    for (int i = 0; i < 4; ++i)
    {
        node->_children[i] = std::make_shared<iQuadtreeNode>();
        node->_children[i]->_parent = node;
    }

    node->_children[0]->_box = iaRectangle<F>(nodeBox._x, nodeBox._y, halfWidth, halfHeight);
    node->_children[1]->_box = iaRectangle<F>(nodeBox._x + halfWidth, nodeBox._y, halfWidth, halfHeight);
    node->_children[2]->_box = iaRectangle<F>(nodeBox._x, nodeBox._y + halfHeight, halfWidth, halfHeight);
    node->_children[3]->_box = iaRectangle<F>(nodeBox._x + halfWidth, nodeBox._y + halfHeight, halfWidth, halfHeight);

    std::vector<std::shared_ptr<iQuadtreeObject>> remaining;
    for (const std::shared_ptr<iQuadtreeObject> &object : node->_objects)
    {
        if (fitsInChild(node, object->_circle._radius))
        {
            const uint32 childIndex = getChildIndex(node, object->_circle._center);
            node->_children[childIndex]->_objects.push_back(object);
            object->_parent = node->_children[childIndex];
        }
        else
        {
            remaining.push_back(object);
        }
    }

    node->_objects = std::move(remaining);
}

template <typename F>
void iQuadtree<F>::insertInternal(const std::shared_ptr<iQuadtreeNode> &node, const std::shared_ptr<iQuadtreeObject> object, uint32 depth)
{
    // check if node has children and follow that branch when the object fits
    if (!isLeaf(node))
    {
        if (fitsInChild(node, object->_circle._radius))
        {
            const uint32 childIndex = getChildIndex(node, object->_circle._center);
            insertInternal(node->_children[childIndex], object, depth + 1);
            return;
        }

        node->_objects.push_back(object);
        object->_parent = node;
        return;
    }

    // we reached a leaf node; only split if enough objects can actually descend into children
    if (depth < _maxDepth)
    {
        uint32 descendableCount = fitsInChild(node, object->_circle._radius) ? 1 : 0;
        for (const auto &existing : node->_objects)
        {
            if (fitsInChild(node, existing->_circle._radius))
            {
                ++descendableCount;
            }
        }

        if (descendableCount > _splitThreshold)
        {
            split(node);
            insertInternal(node, object, depth);
            return;
        }
    }

    node->_objects.push_back(object);
    object->_parent = node;
}

template <typename F>
const std::shared_ptr<typename iQuadtree<F>::iQuadtreeNode> &iQuadtree<F>::getRoot() const
{
    return _root;
}

template <typename F>
void iQuadtree<F>::remove(const std::shared_ptr<iQuadtreeObject> object)
{
    con_assert(object != nullptr, "zero pointer");

    std::shared_ptr<iQuadtreeNode> parent = object->_parent.lock();
    if (!parent)
    {
        return;
    }

    auto iter = std::find(parent->_objects.begin(), parent->_objects.end(), object);
    if (iter != parent->_objects.end())
    {
        (*iter)->_parent.reset();
        parent->_objects.erase(iter);
    }

    bool merged = true;
    parent = parent->_parent.lock();
    while (merged && parent)
    {
        merged = tryMerge(parent);
        parent = parent->_parent.lock();
    }
}

template <typename F>
bool iQuadtree<F>::isLeaf(const std::shared_ptr<iQuadtreeNode> &node) const
{
    return node->_children[0] == nullptr;
}

template <typename F>
bool iQuadtree<F>::tryMerge(const std::shared_ptr<iQuadtreeNode> &node)
{
    if (isLeaf(node))
    {
        return false;
    }

    for (int i = 0; i < 4; ++i)
    {
        if (!isLeaf(node->_children[i]))
        {
            return false;
        }

        if (!node->_children[i]->_objects.empty())
        {
            return false;
        }
    }

    for (int i = 0; i < 4; ++i)
    {
        node->_children[i]->_parent.reset();
        node->_children[i] = nullptr;
    }

    return true;
}

template <typename F>
void iQuadtree<F>::clear()
{
    const iaRectangle<F> box = _root->_box;
    _root = std::make_shared<iQuadtreeNode>();
    _root->_box = box;
}

template <typename F>
const iaRectangle<F> &iQuadtree<F>::getArea() const
{
    return _root->_box;
}

template <typename F>
uint32 iQuadtree<F>::getSplitThreshold() const
{
    return _splitThreshold;
}

template <typename F>
uint32 iQuadtree<F>::getMaxDepth() const
{
    return _maxDepth;
}
