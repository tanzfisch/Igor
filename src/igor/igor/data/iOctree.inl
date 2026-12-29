// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

template <typename F>
iOctree<F>::iOctree(const iAACube<F> &cube, const uint32 splitThreshold, const uint32 maxDepth)
    : _splitThreshold(splitThreshold), _maxDepth(maxDepth)
{
    _root = std::make_shared<iOctreeNode>();
    _root->_cube = cube;
}

template <typename F>
iAACube<F> iOctree<F>::getLooseCube(const std::shared_ptr<iOctreeNode> &node) const
{
    return iAACube<F>(node->_cube._center, node->_cube._halfEdgeLength * LOOSENESS);
}

template <typename F>
bool iOctree<F>::fitsInNode(const std::shared_ptr<iOctreeNode> &node, F radius) const
{
    return radius <= node->_cube._halfEdgeLength * (LOOSENESS - static_cast<F>(1));
}

template <typename F>
bool iOctree<F>::fitsInChild(const std::shared_ptr<iOctreeNode> &node, F radius) const
{
    return radius <= node->_cube._halfEdgeLength * static_cast<F>(0.5) * (LOOSENESS - static_cast<F>(1));
}

template <typename F>
uint32 iOctree<F>::getChildIndex(const std::shared_ptr<iOctreeNode> &node, const iaVector3<F> &position) const
{
    const iaVector3<F> &center = node->_cube._center;
    uint32 childIndex = 0;

    if (position._x > center._x)
    {
        childIndex |= 1;
    }

    if (position._y > center._y)
    {
        childIndex |= 2;
    }

    if (position._z > center._z)
    {
        childIndex |= 4;
    }

    return childIndex;
}

template <typename F>
void iOctree<F>::query(const iaSphere<F> &sphere, std::vector<std::shared_ptr<iOctreeObject>> &objects)
{
    for (const auto &ud : _root->_objects)
    {
        if (iIntersection::intersects(ud->_sphere, sphere))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(_root) && iIntersection::intersects(getLooseCube(_root), sphere))
    {
        for (int i = 0; i < 8; ++i)
        {
            const std::shared_ptr<iOctreeNode> &child = _root->_children[i];
            if (iIntersection::intersects(getLooseCube(child), sphere))
            {
                queryInternal(child, sphere, objects);
            }
        }
    }
}

template <typename F>
void iOctree<F>::query(const iAACube<F> &cube, std::vector<std::shared_ptr<iOctreeObject>> &objects)
{
    for (const auto &ud : _root->_objects)
    {
        if (iIntersection::intersects(cube, ud->_sphere))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(_root) && iIntersection::intersects(cube, getLooseCube(_root)))
    {
        for (int i = 0; i < 8; ++i)
        {
            const std::shared_ptr<iOctreeNode> &child = _root->_children[i];
            if (iIntersection::intersects(cube, getLooseCube(child)))
            {
                queryInternal(child, cube, objects);
            }
        }
    }
}

template <typename F>
void iOctree<F>::query(const iFrustum<F> &frustum, std::vector<std::shared_ptr<iOctreeObject>> &objects)
{
    for (const auto &ud : _root->_objects)
    {
        if (iIntersection::intersects(ud->_sphere, frustum))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(_root) && iIntersection::intersects(getLooseCube(_root), frustum))
    {
        for (int i = 0; i < 8; ++i)
        {
            const std::shared_ptr<iOctreeNode> &child = _root->_children[i];
            if (iIntersection::intersects(getLooseCube(child), frustum))
            {
                queryInternal(child, frustum, objects);
            }
        }
    }
}

template <typename F>
void iOctree<F>::queryInternal(const std::shared_ptr<iOctreeNode> &node, const iAACube<F> &cube, std::vector<std::shared_ptr<iOctreeObject>> &objects)
{
    for (const auto &ud : node->_objects)
    {
        if (iIntersection::intersects(cube, ud->_sphere))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(node))
    {
        for (int i = 0; i < 8; ++i)
        {
            const std::shared_ptr<iOctreeNode> &child = node->_children[i];
            if (iIntersection::intersects(cube, getLooseCube(child)))
            {
                queryInternal(child, cube, objects);
            }
        }
    }
}

template <typename F>
void iOctree<F>::queryInternal(const std::shared_ptr<iOctreeNode> &node, const iaSphere<F> &sphere, std::vector<std::shared_ptr<iOctreeObject>> &objects)
{
    for (const auto &ud : node->_objects)
    {
        if (iIntersection::intersects(ud->_sphere, sphere))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(node))
    {
        for (int i = 0; i < 8; ++i)
        {
            const std::shared_ptr<iOctreeNode> &child = node->_children[i];
            if (iIntersection::intersects(getLooseCube(child), sphere))
            {
                queryInternal(child, sphere, objects);
            }
        }
    }
}

template <typename F>
void iOctree<F>::queryInternal(const std::shared_ptr<iOctreeNode> &node, const iFrustum<F> &frustum, std::vector<std::shared_ptr<iOctreeObject>> &objects)
{
    for (const auto &ud : node->_objects)
    {
        if (iIntersection::intersects(ud->_sphere, frustum))
        {
            objects.push_back(ud);
        }
    }

    if (!isLeaf(node))
    {
        for (int i = 0; i < 8; ++i)
        {
            const std::shared_ptr<iOctreeNode> &child = node->_children[i];
            if (iIntersection::intersects(getLooseCube(child), frustum))
            {
                queryInternal(child, frustum, objects);
            }
        }
    }
}

template <typename F>
void iOctree<F>::update(const std::shared_ptr<iOctreeObject> object, const iaVector3<F> &position)
{
    con_assert(object != nullptr, "zero pointer");

    if (object->_sphere._center == position)
    {
        return;
    }

    update(object, iaSphere<F>(position, object->_sphere._radius));
}

template <typename F>
void iOctree<F>::update(const std::shared_ptr<iOctreeObject> object, const iaSphere<F> &sphere)
{
    con_assert(object != nullptr, "zero pointer");

    if (object->_sphere == sphere)
    {
        return;
    }

    std::shared_ptr<iOctreeNode> node = object->_parent.lock();
    if (!node)
    {
        return;
    }

    const bool stillInNodeBounds = iIntersection::intersects(sphere._center, node->_cube);
    const bool stillFitsNode = (node == _root) || fitsInNode(node, sphere._radius);
    const bool wouldDescend = !isLeaf(node) && fitsInChild(node, sphere._radius);

    if (stillInNodeBounds && stillFitsNode && !wouldDescend)
    {
        object->_sphere = sphere;
        return;
    }

    remove(object);
    object->_sphere = sphere;
    insert(object);
}

template <typename F>
void iOctree<F>::insert(const std::shared_ptr<iOctreeObject> object)
{
    con_assert(object != nullptr, "zero pointer");

    if (object->_parent.lock() != nullptr)
    {
        return;
    }

    if (!iIntersection::intersects(object->_sphere._center, _root->_cube))
    {
        con_err("position out of bounds ");
        return;
    }

    insertInternal(_root, object, 0);
}

template <typename F>
void iOctree<F>::split(const std::shared_ptr<iOctreeNode> &node)
{
    /*
               Z
              +----+----+ -> X
             /| C4 | C5/|
            / +----+--/-+
           /  | C6 | C7 |
          /   +----+/---+
         /   /     /   /
        +----+----+   /
        | C0 | C1 |  /
        +----+----+ /
        | C2 | C3 |/
        +----+----+
        |
        v Y

    */

    const iAACube<F> &nodeCube = node->_cube;
    const F halfHalfLength = nodeCube._halfEdgeLength * static_cast<F>(0.5);
    const iaVector3<F> center = nodeCube.getCenter();

    for (int i = 0; i < 8; ++i)
    {
        node->_children[i] = std::make_shared<iOctreeNode>();
        node->_children[i]->_parent = node;
    }

    node->_children[0]->_cube = iAACube<F>(iaVector3<F>(center._x - halfHalfLength, center._y - halfHalfLength, center._z - halfHalfLength), halfHalfLength);
    node->_children[1]->_cube = iAACube<F>(iaVector3<F>(center._x + halfHalfLength, center._y - halfHalfLength, center._z - halfHalfLength), halfHalfLength);
    node->_children[2]->_cube = iAACube<F>(iaVector3<F>(center._x - halfHalfLength, center._y + halfHalfLength, center._z - halfHalfLength), halfHalfLength);
    node->_children[3]->_cube = iAACube<F>(iaVector3<F>(center._x + halfHalfLength, center._y + halfHalfLength, center._z - halfHalfLength), halfHalfLength);
    node->_children[4]->_cube = iAACube<F>(iaVector3<F>(center._x - halfHalfLength, center._y - halfHalfLength, center._z + halfHalfLength), halfHalfLength);
    node->_children[5]->_cube = iAACube<F>(iaVector3<F>(center._x + halfHalfLength, center._y - halfHalfLength, center._z + halfHalfLength), halfHalfLength);
    node->_children[6]->_cube = iAACube<F>(iaVector3<F>(center._x - halfHalfLength, center._y + halfHalfLength, center._z + halfHalfLength), halfHalfLength);
    node->_children[7]->_cube = iAACube<F>(iaVector3<F>(center._x + halfHalfLength, center._y + halfHalfLength, center._z + halfHalfLength), halfHalfLength);

    std::vector<std::shared_ptr<iOctreeObject>> remaining;
    for (const std::shared_ptr<iOctreeObject> &object : node->_objects)
    {
        if (fitsInChild(node, object->_sphere._radius))
        {
            const uint32 childIndex = getChildIndex(node, object->_sphere._center);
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
void iOctree<F>::insertInternal(const std::shared_ptr<iOctreeNode> &node, const std::shared_ptr<iOctreeObject> object, uint32 depth)
{
    // check if node has children and follow that branch when the object fits
    if (!isLeaf(node))
    {
        if (fitsInChild(node, object->_sphere._radius))
        {
            const uint32 childIndex = getChildIndex(node, object->_sphere._center);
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
        uint32 descendableCount = fitsInChild(node, object->_sphere._radius) ? 1 : 0;
        for (const auto &existing : node->_objects)
        {
            if (fitsInChild(node, existing->_sphere._radius))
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
const std::shared_ptr<typename iOctree<F>::iOctreeNode> &iOctree<F>::getRoot() const
{
    return _root;
}

template <typename F>
void iOctree<F>::remove(const std::shared_ptr<iOctreeObject> object)
{
    con_assert(object != nullptr, "zero pointer");

    std::shared_ptr<iOctreeNode> parent = object->_parent.lock();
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
bool iOctree<F>::isLeaf(const std::shared_ptr<iOctreeNode> &node) const
{
    return node->_children[0] == nullptr;
}

template <typename F>
bool iOctree<F>::tryMerge(const std::shared_ptr<iOctreeNode> &node)
{
    if (isLeaf(node))
    {
        return false;
    }

    for (int i = 0; i < 8; ++i)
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

    for (int i = 0; i < 8; ++i)
    {
        node->_children[i]->_parent.reset();
        node->_children[i] = nullptr;
    }

    return true;
}

template <typename F>
void iOctree<F>::clear()
{
    const iAACube<F> cube = _root->_cube;
    _root = std::make_shared<iOctreeNode>();
    _root->_cube = cube;
}

template <typename F>
const iAACube<F> &iOctree<F>::getVolume() const
{
    return _root->_cube;
}

template <typename F>
uint32 iOctree<F>::getSplitThreshold() const
{
    return _splitThreshold;
}

template <typename F>
uint32 iOctree<F>::getMaxDepth() const
{
    return _maxDepth;
}
