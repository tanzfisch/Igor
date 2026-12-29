//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#ifndef IGOR_QUADTREE_H
#define IGOR_QUADTREE_H

#include <igor/data/iIntersection.h>

#include <algorithm>
#include <memory>
#include <any>

namespace igor
{
    /*! loose quadtree implementation

    Each node has a tight box (used to partition object centers) and a loose box
    with the same center and dimensions scaled by LOOSENESS (k = 2).

    An object is stored in the deepest node whose tight box contains its center
    and whose loose box contains its full circle (radius <= (LOOSENESS - 1) * min(width, height) / 2).
    Objects can therefore live in inner nodes as well as leaves. Objects whose center is
    inside the root but whose circle extends beyond the root's loose bounds are stored at
    the root and are always tested during queries.
     */
    template <typename F>
    class IGOR_API_EXPORT_ONLY iQuadtree
    {

    public:
        /*! looseness factor applied to each node's dimensions for loose bounds
         */
        static constexpr F LOOSENESS = static_cast<F>(2);

        struct iQuadtreeNode;

        /*! quadtree object
         */
        struct iQuadtreeObject
        {
            iQuadtreeObject() = default;

            iQuadtreeObject(const iaCircle<F> &circle, const std::any &userData)
                : _circle(circle), _userData(userData)
            {
            }

            /*! the circle of this object
             */
            iaCircle<F> _circle;

            /*! parent node
             */
            std::weak_ptr<iQuadtreeNode> _parent;

            /*! user data
             */
            std::any _userData;
        };

        /*! node defintion
         */
        struct iQuadtreeNode
        {
            /*! parent node
             */
            std::weak_ptr<iQuadtreeNode> _parent;

            /*! children of node
             */
            std::shared_ptr<iQuadtreeNode> _children[4];

            /*! tight node box
             */
            iaRectangle<F> _box;

            /*! quadtree objects stored at this node (inner nodes may hold objects too large to descend)
             */
            std::vector<std::shared_ptr<iQuadtreeObject>> _objects;
        };

        /*! creates the quadtree including the root node

        \todo why do we have a max depth????

        \param box volume of the whole quadtree
        \param splitThreshold threshold count of objects on a node before splitting the node
        \param maxDepth the maximum depth of the tree
        */
        iQuadtree(const iaRectangle<F> &box, const uint32 splitThreshold = 4, const uint32 maxDepth = 16);

        /*! dtor
         */
        virtual ~iQuadtree() = default;

        /*! insert object at given position

        \param object the object to insert
        */
        void insert(const std::shared_ptr<iQuadtreeObject> object);

        /*! remove given object

        \param object the object to remove
        */
        void remove(const std::shared_ptr<iQuadtreeObject> object);

        /*! updates position of given object

        \param object the object to update
        \param position the new position of the object
        */
        void update(const std::shared_ptr<iQuadtreeObject> object, const iaVector2<F> &position);

        /*! updates position and radius of given object

        \param object the object to update
        \param circle the new position and radius of the object
        */
        void update(const std::shared_ptr<iQuadtreeObject> object, const iaCircle<F> &circle);

        /*! \returns root of tree
         */
        const std::shared_ptr<iQuadtreeNode> &getRoot() const;

        /*! queries for objects within given circle

        \param circle the given circle
        \param objects the resulting found objects
        */
        void query(const iaCircle<F> &circle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects);

        /*! queries for objects within given rectangle

        \param rectangle the given rectangle
        \param objects the resulting found objects
        */
        void query(const iaRectangle<F> &rectangle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects);

        /*! clears the tree
         */
        void clear();

        /*! \returns dimensions of quadtree
         */
        const iaRectangle<F> &getArea() const;

        /*! \returns split threshold
        */
        uint32 getSplitThreshold() const;

        /*! \returns configured max depth of tree
        */
        uint32 getMaxDepth() const;

        using Object = iQuadtreeObject;
        using Node = iQuadtreeNode;
        using ObjectPtr = std::shared_ptr<iQuadtreeObject>;
        using NodePtr = std::shared_ptr<iQuadtreeNode>;
        using Objects = std::vector<ObjectPtr>;

    private:
        /*! root node
         */
        std::shared_ptr<iQuadtreeNode> _root;

        /*! max number of objects before splitting node
         */
        const uint32 _splitThreshold;

        /*! max depth of tree
         */
        const uint32 _maxDepth;

        /*! recursive insert new data implementation

        \param node the current node
        \param object the object to insert
        \param depth current depth in the tree
        */
        void insertInternal(const std::shared_ptr<iQuadtreeNode> &node, const std::shared_ptr<iQuadtreeObject> object, uint32 depth);

        /*! queries for user data within given circle

        \param node the current node
        \param circle the given circle
        \param objects the resulting found user data
        */
        void queryInternal(const std::shared_ptr<iQuadtreeNode> &node, const iaCircle<F> &circle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects);

        /*! queries for user data within given rectangle

        \param node the current node
        \param rectangle the given rectangle
        \param objects the resulting found user data
        */
        void queryInternal(const std::shared_ptr<iQuadtreeNode> &node, const iaRectangle<F> &rectangle, std::vector<std::shared_ptr<iQuadtreeObject>> &objects);

        /*! split given node

        \param node the node to split
        */
        void split(const std::shared_ptr<iQuadtreeNode> &node);

        /*! try to merge given node

        \param node the given node
        */
        bool tryMerge(const std::shared_ptr<iQuadtreeNode> &node);

        /*! \returns true if node has no children

        \param node the node to test
        */
        bool isLeaf(const std::shared_ptr<iQuadtreeNode> &node) const;

        /*! \returns the loose box for the given node

        \param node the node to get loose bounds for
        */
        iaRectangle<F> getLooseBox(const std::shared_ptr<iQuadtreeNode> &node) const;

        /*! \returns true if an object with the given radius fits inside the node's loose bounds

        \param node the node to test
        \param radius the object's radius
        */
        bool fitsInNode(const std::shared_ptr<iQuadtreeNode> &node, F radius) const;

        /*! \returns true if an object with the given radius fits inside a child of the given node

        \param node the parent node
        \param radius the object's radius
        */
        bool fitsInChild(const std::shared_ptr<iQuadtreeNode> &node, F radius) const;

        /*! \returns child index (0..3) for the given position within node

        \param node the parent node
        \param position the position to classify
        */
        uint32 getChildIndex(const std::shared_ptr<iQuadtreeNode> &node, const iaVector2<F> &position) const;
    };

#include <igor/data/iQuadtree.inl>

    typedef iQuadtree<float32> iQuadtreef;
    typedef iQuadtree<float64> iQuadtreed;

} // namespace igor

#endif // IGOR_QUADTREE_H
