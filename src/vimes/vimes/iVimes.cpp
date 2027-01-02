// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <vimes/iVimes.h>

#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/renderer/buffers/iBufferLayout.h>

#include <iaux/math/iaMatrix.h>
#include <iaux/math/iaVector2.h>
#include <iaux/math/iaVector3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <limits>
#include <map>
#include <numeric>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace igor
{
    namespace
    {
        struct VimesTri
        {
            uint32 _i0 = 0;
            uint32 _i1 = 0;
            uint32 _i2 = 0;
        };

        struct VimesAABB
        {
            iaVector3d _min;
            iaVector3d _max;
            bool _valid = false;

            void expand(const iaVector3d &p)
            {
                if (!_valid)
                {
                    _min = p;
                    _max = p;
                    _valid = true;
                    return;
                }
                _min._x = std::min(_min._x, p._x);
                _min._y = std::min(_min._y, p._y);
                _min._z = std::min(_min._z, p._z);
                _max._x = std::max(_max._x, p._x);
                _max._y = std::max(_max._y, p._y);
                _max._z = std::max(_max._z, p._z);
            }

            void expand(const VimesAABB &other)
            {
                if (!other._valid)
                {
                    return;
                }
                expand(other._min);
                expand(other._max);
            }

            iaVector3d center() const
            {
                return (_min + _max) * 0.5;
            }

            float64 diagonal() const
            {
                if (!_valid)
                {
                    return 0.0;
                }
                const iaVector3d d = _max - _min;
                return d.length();
            }
        };

        float64 aabbDistanceSq(const VimesAABB &a, const VimesAABB &b)
        {
            float64 sq = 0.0;
            if (a._max._x < b._min._x)
            {
                const float64 d = b._min._x - a._max._x;
                sq += d * d;
            }
            else if (b._max._x < a._min._x)
            {
                const float64 d = a._min._x - b._max._x;
                sq += d * d;
            }

            if (a._max._y < b._min._y)
            {
                const float64 d = b._min._y - a._max._y;
                sq += d * d;
            }
            else if (b._max._y < a._min._y)
            {
                const float64 d = a._min._y - b._max._y;
                sq += d * d;
            }

            if (a._max._z < b._min._z)
            {
                const float64 d = b._min._z - a._max._z;
                sq += d * d;
            }
            else if (b._max._z < a._min._z)
            {
                const float64 d = a._min._z - b._max._z;
                sq += d * d;
            }

            return sq;
        }

        bool rayIntersectsAABB(const iaVector3d &origin, const iaVector3d &invDir, const VimesAABB &box, float64 tMin)
        {
            float64 t0 = tMin;
            float64 t1 = std::numeric_limits<float64>::infinity();

            const float64 tx1 = (box._min._x - origin._x) * invDir._x;
            const float64 tx2 = (box._max._x - origin._x) * invDir._x;
            t0 = std::max(t0, std::min(tx1, tx2));
            t1 = std::min(t1, std::max(tx1, tx2));

            const float64 ty1 = (box._min._y - origin._y) * invDir._y;
            const float64 ty2 = (box._max._y - origin._y) * invDir._y;
            t0 = std::max(t0, std::min(ty1, ty2));
            t1 = std::min(t1, std::max(ty1, ty2));

            const float64 tz1 = (box._min._z - origin._z) * invDir._z;
            const float64 tz2 = (box._max._z - origin._z) * invDir._z;
            t0 = std::max(t0, std::min(tz1, tz2));
            t1 = std::min(t1, std::max(tz1, tz2));

            return t1 >= t0;
        }

        iaVector3d crossVec(const iaVector3d &a, const iaVector3d &b)
        {
            return iaVector3d(
                a._y * b._z - a._z * b._y,
                a._z * b._x - a._x * b._z,
                a._x * b._y - a._y * b._x);
        }

        float64 dotVec(const iaVector3d &a, const iaVector3d &b)
        {
            return a._x * b._x + a._y * b._y + a._z * b._z;
        }

        // Moller-Trumbore ray-triangle intersection (both sides)
        bool rayIntersectsTriangle(const iaVector3d &origin,
                                   const iaVector3d &dir,
                                   const iaVector3d &v0,
                                   const iaVector3d &v1,
                                   const iaVector3d &v2,
                                   float64 tMin,
                                   float64 &outT)
        {
            const iaVector3d e1 = v1 - v0;
            const iaVector3d e2 = v2 - v0;
            const iaVector3d h = crossVec(dir, e2);
            const float64 a = dotVec(e1, h);
            if (std::abs(a) < 1e-12)
            {
                return false;
            }

            const float64 f = 1.0 / a;
            const iaVector3d s = origin - v0;
            const float64 u = f * dotVec(s, h);
            if (u < 0.0 || u > 1.0)
            {
                return false;
            }

            const iaVector3d q = crossVec(s, e1);
            const float64 v = f * dotVec(dir, q);
            if (v < 0.0 || u + v > 1.0)
            {
                return false;
            }

            const float64 t = f * dotVec(e2, q);
            if (t > tMin)
            {
                outT = t;
                return true;
            }
            return false;
        }

        bool segmentIntersectsTriangle(const iaVector3d &p0,
                                       const iaVector3d &p1,
                                       const iaVector3d &v0,
                                       const iaVector3d &v1,
                                       const iaVector3d &v2)
        {
            const iaVector3d dir = p1 - p0;
            float64 t = 0.0;
            return rayIntersectsTriangle(p0, dir, v0, v1, v2, -1e-12, t) && t <= 1.0 + 1e-12;
        }

        float64 pointToTriangleDistSq(const iaVector3d &p,
                                      const iaVector3d &a,
                                      const iaVector3d &b,
                                      const iaVector3d &c)
        {
            const iaVector3d ab = b - a;
            const iaVector3d ac = c - a;
            const iaVector3d ap = p - a;

            const float64 d1 = dotVec(ab, ap);
            const float64 d2 = dotVec(ac, ap);
            if (d1 <= 0.0 && d2 <= 0.0)
            {
                const iaVector3d diff = p - a;
                return dotVec(diff, diff);
            }

            const iaVector3d bp = p - b;
            const float64 d3 = dotVec(ab, bp);
            const float64 d4 = dotVec(ac, bp);
            if (d3 >= 0.0 && d4 <= d3)
            {
                const iaVector3d diff = p - b;
                return dotVec(diff, diff);
            }

            const float64 vc = d1 * d4 - d3 * d2;
            if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0)
            {
                const float64 v = d1 / (d1 - d3);
                const iaVector3d proj = a + ab * v;
                const iaVector3d diff = p - proj;
                return dotVec(diff, diff);
            }

            const iaVector3d cp = p - c;
            const float64 d5 = dotVec(ab, cp);
            const float64 d6 = dotVec(ac, cp);
            if (d6 >= 0.0 && d5 <= d6)
            {
                const iaVector3d diff = p - c;
                return dotVec(diff, diff);
            }

            const float64 vb = d5 * d2 - d1 * d6;
            if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0)
            {
                const float64 w = d2 / (d2 - d6);
                const iaVector3d proj = a + ac * w;
                const iaVector3d diff = p - proj;
                return dotVec(diff, diff);
            }

            const float64 va = d3 * d6 - d5 * d4;
            if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0)
            {
                const float64 w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
                const iaVector3d proj = b + (c - b) * w;
                const iaVector3d diff = p - proj;
                return dotVec(diff, diff);
            }

            const float64 denom = 1.0 / (va + vb + vc);
            const float64 v = vb * denom;
            const float64 w = vc * denom;
            const iaVector3d proj = a + ab * v + ac * w;
            const iaVector3d diff = p - proj;
            return dotVec(diff, diff);
        }

        float64 segmentToSegmentDistSq(const iaVector3d &p1,
                                       const iaVector3d &q1,
                                       const iaVector3d &p2,
                                       const iaVector3d &q2)
        {
            const iaVector3d d1 = q1 - p1;
            const iaVector3d d2 = q2 - p2;
            const iaVector3d r = p1 - p2;
            const float64 a = dotVec(d1, d1);
            const float64 e = dotVec(d2, d2);
            const float64 f = dotVec(d2, r);

            float64 s = 0.0;
            float64 t = 0.0;

            if (a <= 1e-18 && e <= 1e-18)
            {
                return dotVec(r, r);
            }
            if (a <= 1e-18)
            {
                t = std::clamp(f / e, 0.0, 1.0);
            }
            else
            {
                const float64 c = dotVec(d1, r);
                if (e <= 1e-18)
                {
                    s = std::clamp(-c / a, 0.0, 1.0);
                }
                else
                {
                    const float64 b = dotVec(d1, d2);
                    const float64 denom = a * e - b * b;
                    if (denom != 0.0)
                    {
                        s = std::clamp((b * f - c * e) / denom, 0.0, 1.0);
                    }
                    t = (b * s + f) / e;
                    if (t < 0.0)
                    {
                        t = 0.0;
                        s = std::clamp(-c / a, 0.0, 1.0);
                    }
                    else if (t > 1.0)
                    {
                        t = 1.0;
                        s = std::clamp((b - c) / a, 0.0, 1.0);
                    }
                }
            }

            const iaVector3d c1 = p1 + d1 * s;
            const iaVector3d c2 = p2 + d2 * t;
            const iaVector3d diff = c1 - c2;
            return dotVec(diff, diff);
        }

        float64 triTriDistSq(const iaVector3d &a0, const iaVector3d &a1, const iaVector3d &a2,
                             const iaVector3d &b0, const iaVector3d &b1, const iaVector3d &b2)
        {
            if (segmentIntersectsTriangle(a0, a1, b0, b1, b2) ||
                segmentIntersectsTriangle(a1, a2, b0, b1, b2) ||
                segmentIntersectsTriangle(a2, a0, b0, b1, b2) ||
                segmentIntersectsTriangle(b0, b1, a0, a1, a2) ||
                segmentIntersectsTriangle(b1, b2, a0, a1, a2) ||
                segmentIntersectsTriangle(b2, b0, a0, a1, a2))
            {
                return 0.0;
            }

            float64 best = pointToTriangleDistSq(a0, b0, b1, b2);
            best = std::min(best, pointToTriangleDistSq(a1, b0, b1, b2));
            best = std::min(best, pointToTriangleDistSq(a2, b0, b1, b2));
            best = std::min(best, pointToTriangleDistSq(b0, a0, a1, a2));
            best = std::min(best, pointToTriangleDistSq(b1, a0, a1, a2));
            best = std::min(best, pointToTriangleDistSq(b2, a0, a1, a2));

            const iaVector3d ea[3][2] = {{a0, a1}, {a1, a2}, {a2, a0}};
            const iaVector3d eb[3][2] = {{b0, b1}, {b1, b2}, {b2, b0}};
            for (int i = 0; i < 3; ++i)
            {
                for (int j = 0; j < 3; ++j)
                {
                    best = std::min(best, segmentToSegmentDistSq(ea[i][0], ea[i][1], eb[j][0], eb[j][1]));
                }
            }
            return best;
        }

        struct VimesBVHNode
        {
            VimesAABB _bounds;
            int32 _left = -1;
            int32 _right = -1;
            uint32 _first = 0;
            uint32 _count = 0;
        };

        struct VimesBVH
        {
            std::vector<VimesBVHNode> _nodes;
            std::vector<uint32> _triIndices;

            void build(const std::vector<iaVector3d> &positions,
                       const std::vector<VimesTri> &triangles,
                       const std::vector<uint32> &subset)
            {
                _nodes.clear();
                _triIndices = subset;
                if (_triIndices.empty())
                {
                    return;
                }

                std::vector<VimesAABB> triBoxes(triangles.size());
                std::vector<iaVector3d> triCenters(triangles.size());
                for (uint32 idx : _triIndices)
                {
                    const auto &t = triangles[idx];
                    VimesAABB b;
                    b.expand(positions[t._i0]);
                    b.expand(positions[t._i1]);
                    b.expand(positions[t._i2]);
                    triBoxes[idx] = b;
                    triCenters[idx] = b.center();
                }

                _nodes.reserve(_triIndices.size() * 2);
                buildNode(0, static_cast<uint32>(_triIndices.size()), triBoxes, triCenters);
            }

            int32 buildNode(uint32 first,
                            uint32 count,
                            const std::vector<VimesAABB> &triBoxes,
                            const std::vector<iaVector3d> &triCenters)
            {
                const int32 nodeIdx = static_cast<int32>(_nodes.size());
                _nodes.push_back(VimesBVHNode());

                VimesAABB bounds;
                VimesAABB centroidBounds;
                for (uint32 i = 0; i < count; ++i)
                {
                    const uint32 ti = _triIndices[first + i];
                    bounds.expand(triBoxes[ti]);
                    centroidBounds.expand(triCenters[ti]);
                }
                _nodes[nodeIdx]._bounds = bounds;

                if (count <= 8)
                {
                    _nodes[nodeIdx]._first = first;
                    _nodes[nodeIdx]._count = count;
                    return nodeIdx;
                }

                const iaVector3d ext = centroidBounds._max - centroidBounds._min;
                int axis = 0;
                if (ext._y > ext._x && ext._y >= ext._z)
                {
                    axis = 1;
                }
                else if (ext._z > ext._x && ext._z > ext._y)
                {
                    axis = 2;
                }

                const float64 axisSpan = (axis == 0) ? ext._x : ((axis == 1) ? ext._y : ext._z);
                if (axisSpan < 1e-12)
                {
                    _nodes[nodeIdx]._first = first;
                    _nodes[nodeIdx]._count = count;
                    return nodeIdx;
                }

                const uint32 mid = first + count / 2;
                std::nth_element(
                    _triIndices.begin() + first,
                    _triIndices.begin() + mid,
                    _triIndices.begin() + first + count,
                    [&](uint32 a, uint32 b)
                    {
                        if (axis == 0)
                        {
                            return triCenters[a]._x < triCenters[b]._x;
                        }
                        if (axis == 1)
                        {
                            return triCenters[a]._y < triCenters[b]._y;
                        }
                        return triCenters[a]._z < triCenters[b]._z;
                    });

                const int32 left = buildNode(first, mid - first, triBoxes, triCenters);
                const int32 right = buildNode(mid, first + count - mid, triBoxes, triCenters);
                _nodes[nodeIdx]._left = left;
                _nodes[nodeIdx]._right = right;
                return nodeIdx;
            }

            uint32 countRayHits(const iaVector3d &origin,
                                const iaVector3d &dir,
                                float64 tMin,
                                uint32 skipTriIndex,
                                const std::vector<iaVector3d> &positions,
                                const std::vector<VimesTri> &triangles) const
            {
                if (_nodes.empty())
                {
                    return 0;
                }

                const iaVector3d invDir(
                    std::abs(dir._x) > 1e-15 ? 1.0 / dir._x : std::numeric_limits<float64>::infinity(),
                    std::abs(dir._y) > 1e-15 ? 1.0 / dir._y : std::numeric_limits<float64>::infinity(),
                    std::abs(dir._z) > 1e-15 ? 1.0 / dir._z : std::numeric_limits<float64>::infinity());

                uint32 hits = 0;
                std::vector<int32> stack;
                stack.reserve(64);
                stack.push_back(0);

                while (!stack.empty())
                {
                    const VimesBVHNode &node = _nodes[stack.back()];
                    stack.pop_back();

                    if (!rayIntersectsAABB(origin, invDir, node._bounds, tMin))
                    {
                        continue;
                    }

                    if (node._count > 0)
                    {
                        for (uint32 i = 0; i < node._count; ++i)
                        {
                            const uint32 ti = _triIndices[node._first + i];
                            if (ti == skipTriIndex)
                            {
                                continue;
                            }
                            const auto &tri = triangles[ti];
                            float64 t = 0.0;
                            if (rayIntersectsTriangle(origin, dir, positions[tri._i0], positions[tri._i1], positions[tri._i2], tMin, t))
                            {
                                ++hits;
                            }
                        }
                    }
                    else
                    {
                        if (node._left >= 0)
                        {
                            stack.push_back(node._left);
                        }
                        if (node._right >= 0)
                        {
                            stack.push_back(node._right);
                        }
                    }
                }

                return hits;
            }

            void minDistSqToTri(const iaVector3d &a0,
                                const iaVector3d &a1,
                                const iaVector3d &a2,
                                const VimesAABB &triBox,
                                const std::vector<iaVector3d> &positions,
                                const std::vector<VimesTri> &triangles,
                                float64 &bestDistSq,
                                float64 earlyExitSq) const
            {
                if (_nodes.empty())
                {
                    return;
                }

                std::vector<int32> stack;
                stack.reserve(64);
                stack.push_back(0);

                while (!stack.empty())
                {
                    const VimesBVHNode &node = _nodes[stack.back()];
                    stack.pop_back();

                    if (aabbDistanceSq(triBox, node._bounds) >= bestDistSq)
                    {
                        continue;
                    }

                    if (node._count > 0)
                    {
                        for (uint32 i = 0; i < node._count; ++i)
                        {
                            const uint32 ti = _triIndices[node._first + i];
                            const auto &t = triangles[ti];
                            const float64 dSq = triTriDistSq(a0, a1, a2, positions[t._i0], positions[t._i1], positions[t._i2]);
                            if (dSq < bestDistSq)
                            {
                                bestDistSq = dSq;
                                if (bestDistSq <= earlyExitSq)
                                {
                                    return;
                                }
                            }
                        }
                    }
                    else
                    {
                        const float64 dL = (node._left >= 0) ? aabbDistanceSq(triBox, _nodes[node._left]._bounds) : std::numeric_limits<float64>::infinity();
                        const float64 dR = (node._right >= 0) ? aabbDistanceSq(triBox, _nodes[node._right]._bounds) : std::numeric_limits<float64>::infinity();
                        if (dL < dR)
                        {
                            if (dR < bestDistSq)
                            {
                                stack.push_back(node._right);
                            }
                            if (dL < bestDistSq)
                            {
                                stack.push_back(node._left);
                            }
                        }
                        else
                        {
                            if (dL < bestDistSq)
                            {
                                stack.push_back(node._left);
                            }
                            if (dR < bestDistSq)
                            {
                                stack.push_back(node._right);
                            }
                        }
                    }
                }
            }
        };

        struct GridKey
        {
            int64 _x = 0;
            int64 _y = 0;
            int64 _z = 0;

            bool operator==(const GridKey &other) const
            {
                return _x == other._x && _y == other._y && _z == other._z;
            }
        };

        struct GridKeyHash
        {
            size_t operator()(const GridKey &k) const
            {
                const uint64 h1 = static_cast<uint64>(k._x) * 73856093ULL;
                const uint64 h2 = static_cast<uint64>(k._y) * 19349663ULL;
                const uint64 h3 = static_cast<uint64>(k._z) * 83492791ULL;
                return static_cast<size_t>(h1 ^ h2 ^ h3);
            }
        };

        std::vector<uint32> weldPositions(const std::vector<iaVector3d> &positions, float64 epsilon)
        {
            const uint32 n = static_cast<uint32>(positions.size());
            std::vector<uint32> weldIds(n, 0);
            if (n == 0)
            {
                return weldIds;
            }

            const float64 cellSize = std::max(epsilon * 2.0, 1e-9);
            const float64 invCell = 1.0 / cellSize;
            const float64 epsSq = epsilon * epsilon;

            std::unordered_map<GridKey, std::vector<uint32>, GridKeyHash> grid;
            grid.reserve(n);
            std::vector<iaVector3d> canonical;
            canonical.reserve(n);

            for (uint32 i = 0; i < n; ++i)
            {
                const iaVector3d &p = positions[i];
                const int64 gx = static_cast<int64>(std::floor(p._x * invCell));
                const int64 gy = static_cast<int64>(std::floor(p._y * invCell));
                const int64 gz = static_cast<int64>(std::floor(p._z * invCell));

                bool found = false;
                uint32 matchId = 0;

                for (int64 dx = -1; dx <= 1 && !found; ++dx)
                {
                    for (int64 dy = -1; dy <= 1 && !found; ++dy)
                    {
                        for (int64 dz = -1; dz <= 1 && !found; ++dz)
                        {
                            auto it = grid.find(GridKey{gx + dx, gy + dy, gz + dz});
                            if (it == grid.end())
                            {
                                continue;
                            }
                            for (uint32 cid : it->second)
                            {
                                const iaVector3d diff = p - canonical[cid];
                                if (dotVec(diff, diff) <= epsSq)
                                {
                                    matchId = cid;
                                    found = true;
                                    break;
                                }
                            }
                        }
                    }
                }

                if (found)
                {
                    weldIds[i] = matchId;
                }
                else
                {
                    const uint32 newId = static_cast<uint32>(canonical.size());
                    canonical.push_back(p);
                    grid[GridKey{gx, gy, gz}].push_back(newId);
                    weldIds[i] = newId;
                }
            }

            return weldIds;
        }

        struct DSU
        {
            std::vector<uint32> _parent;

            explicit DSU(uint32 n) : _parent(n)
            {
                std::iota(_parent.begin(), _parent.end(), 0);
            }

            uint32 find(uint32 x)
            {
                while (_parent[x] != x)
                {
                    _parent[x] = _parent[_parent[x]];
                    x = _parent[x];
                }
                return x;
            }

            void unite(uint32 a, uint32 b)
            {
                a = find(a);
                b = find(b);
                if (a != b)
                {
                    _parent[b] = a;
                }
            }
        };

        struct ExtractedPart
        {
            iaString _name;
            std::vector<iaVector3d> _positions;
            std::vector<iaVector3d> _normals;
            std::vector<iaVector2d> _texCoords;
            std::vector<VimesTri> _triangles;
            bool _hasNormals = false;
            bool _hasTexCoords = false;
            bool _missingRawData = false;
            bool _flippedHandedness = false;
        };

        void computeNormalTransform(const iaMatrixd &m, iaVector3d &c0, iaVector3d &c1, iaVector3d &c2, bool &outFlipped)
        {
            const iaVector3d origin = m * iaVector3d(0.0, 0.0, 0.0);
            const iaVector3d b0 = (m * iaVector3d(1.0, 0.0, 0.0)) - origin;
            const iaVector3d b1 = (m * iaVector3d(0.0, 1.0, 0.0)) - origin;
            const iaVector3d b2 = (m * iaVector3d(0.0, 0.0, 1.0)) - origin;

            const float64 det = dotVec(b0, crossVec(b1, b2));
            outFlipped = det < 0.0;

            c0 = crossVec(b1, b2);
            c1 = crossVec(b2, b0);
            c2 = crossVec(b0, b1);
            if (det < 0.0)
            {
                c0 = c0 * -1.0;
                c1 = c1 * -1.0;
                c2 = c2 * -1.0;
            }
        }

        ExtractedPart extractMeshData(const iMeshPtr &mesh, const iaString &partName, const iaMatrixd &worldMatrix)
        {
            ExtractedPart part;
            part._name = partName;

            if (mesh == nullptr || !mesh->hasRawData())
            {
                part._missingRawData = true;
                return part;
            }

            void *indexDataPtr = nullptr;
            uint32 indexDataSize = 0;
            void *vertexDataPtr = nullptr;
            uint32 vertexDataSize = 0;
            mesh->getRawData(indexDataPtr, indexDataSize, vertexDataPtr, vertexDataSize);

            const auto &layout = mesh->getLayout();
            const uint32 stride = layout.getStride();
            const auto &elements = layout.getElements();

            if (vertexDataPtr == nullptr || indexDataPtr == nullptr || stride == 0 || elements.empty())
            {
                part._missingRawData = true;
                return part;
            }

            uint32 elemIndex = 0;
            const uint32 posOffset = elements[elemIndex++]._offset;

            bool hasNormals = mesh->hasNormals();
            uint32 normalOffset = 0;
            if (hasNormals && elemIndex < elements.size())
            {
                normalOffset = elements[elemIndex++]._offset;
            }
            else
            {
                hasNormals = false;
            }

            if (mesh->hasColors() && elemIndex < elements.size())
            {
                ++elemIndex;
            }

            bool hasTexCoords = (mesh->getTextureCoordinatesCount() > 0 || mesh->hasTextures()) && elemIndex < elements.size();
            uint32 texOffset = 0;
            if (hasTexCoords)
            {
                texOffset = elements[elemIndex]._offset;
            }

            const uint32 maxVertsFromBuf = vertexDataSize / stride;
            const uint32 vertexCount = std::min(mesh->getVertexCount(), maxVertsFromBuf);
            const uint32 maxIndicesFromBuf = indexDataSize / sizeof(uint32);
            const uint32 indexCount = std::min(mesh->getIndexCount(), maxIndicesFromBuf);
            const uint32 triCount = indexCount / 3;

            iaVector3d nc0;
            iaVector3d nc1;
            iaVector3d nc2;
            computeNormalTransform(worldMatrix, nc0, nc1, nc2, part._flippedHandedness);

            part._hasNormals = hasNormals;
            part._hasTexCoords = hasTexCoords;
            part._positions.resize(vertexCount);
            if (hasNormals)
            {
                part._normals.resize(vertexCount);
            }
            if (hasTexCoords)
            {
                part._texCoords.resize(vertexCount);
            }

            const uint8 *vBytes = static_cast<const uint8 *>(vertexDataPtr);
            for (uint32 i = 0; i < vertexCount; ++i)
            {
                const uint8 *base = vBytes + static_cast<size_t>(i) * stride;
                float32 p[3] = {0.0f, 0.0f, 0.0f};
                std::memcpy(p, base + posOffset, sizeof(p));
                part._positions[i] = worldMatrix * iaVector3d(p[0], p[1], p[2]);

                if (hasNormals)
                {
                    float32 n[3] = {0.0f, 0.0f, 0.0f};
                    std::memcpy(n, base + normalOffset, sizeof(n));
                    iaVector3d tn = nc0 * static_cast<float64>(n[0]) +
                                    nc1 * static_cast<float64>(n[1]) +
                                    nc2 * static_cast<float64>(n[2]);
                    const float64 len = tn.length();
                    if (len > 1e-12)
                    {
                        tn = tn * (1.0 / len);
                    }
                    part._normals[i] = tn;
                }

                if (hasTexCoords)
                {
                    float32 uv[2] = {0.0f, 0.0f};
                    std::memcpy(uv, base + texOffset, sizeof(uv));
                    part._texCoords[i] = iaVector2d(uv[0], uv[1]);
                }
            }

            const uint32 *indices = static_cast<const uint32 *>(indexDataPtr);
            part._triangles.reserve(triCount);
            for (uint32 t = 0; t < triCount; ++t)
            {
                uint32 i0 = indices[t * 3];
                uint32 i1 = indices[t * 3 + 1];
                uint32 i2 = indices[t * 3 + 2];
                if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
                {
                    continue;
                }
                if (part._flippedHandedness)
                {
                    std::swap(i1, i2);
                }
                part._triangles.push_back(VimesTri{i0, i1, i2});
            }

            return part;
        }

        void collectEntityParts(iEntityPtr entity,
                                const iaMatrixd &parentMatrix,
                                std::vector<ExtractedPart> &parts,
                                uint32 &unnamedCounter)
        {
            if (entity == nullptr)
            {
                return;
            }

            iaMatrixd worldMatrix = parentMatrix;
            if (auto *transform = entity->getComponent<iTransformComponent>())
            {
                worldMatrix = parentMatrix * transform->getTransform().getMatrix();
            }

            if (auto *meshComp = entity->getComponent<iMeshRenderComponent>())
            {
                const auto &refs = meshComp->getMeshReferences();
                iaString baseName = entity->getName();
                if (baseName.isEmpty())
                {
                    baseName = iaString("mesh_") + iaString::toString(unnamedCounter++);
                }

                for (size_t i = 0; i < refs.size(); ++i)
                {
                    const auto &ref = refs[i];
                    if (ref._mesh == nullptr)
                    {
                        continue;
                    }
                    iaString partName = baseName;
                    if (refs.size() > 1)
                    {
                        partName += iaString("#") + iaString::toString(static_cast<uint64>(i));
                    }
                    const iaMatrixd meshMatrix = worldMatrix * ref._offset;
                    parts.push_back(extractMeshData(ref._mesh, partName, meshMatrix));
                }
            }

            for (auto child : entity->getChildren())
            {
                collectEntityParts(child, worldMatrix, parts, unnamedCounter);
            }
        }

        void addFinding(iVimesPartReport &partReport,
                        iVimesCheckID checkID,
                        const iVimesConfig &config,
                        const iVimesSidecar &sidecar,
                        const std::string &message,
                        std::vector<uint32> elements,
                        std::vector<iaVector3d> positions)
        {
            iVimesFinding finding;
            finding._checkID = checkID;
            finding._severity = config.getSeverity(checkID);
            finding._message = iaString(message.c_str());
            finding._elementIndices = std::move(elements);
            finding._positions = std::move(positions);

            if (const iVimesException *ex = sidecar.findMatch(checkID, partReport._partName))
            {
                finding._suppressed = true;
                finding._suppressionReason = ex->_reason;
            }

            partReport._findings.push_back(std::move(finding));
        }

        struct ComponentData
        {
            size_t _partIndex = 0;
            uint32 _localCompIndex = 0;
            std::vector<uint32> _triangles;
            VimesAABB _bounds;
            VimesBVH _bvh;
        };

        void inspectPart(const ExtractedPart &part,
                         size_t partIndex,
                         const iVimesConfig &config,
                         const iVimesSidecar &sidecar,
                         iVimesPartReport &partReport,
                         std::vector<ComponentData> &outComponents)
        {
            partReport._partName = part._name;
            partReport._vertexCount = static_cast<uint32>(part._positions.size());
            partReport._triangleCount = static_cast<uint32>(part._triangles.size());

            if (part._missingRawData || part._triangles.empty())
            {
                return;
            }

            const std::vector<uint32> weldIds = weldPositions(part._positions, config._positionWeldEpsilon);
            uint32 maxWeldId = 0;
            for (uint32 id : weldIds)
            {
                maxWeldId = std::max(maxWeldId, id);
            }

            const uint32 triCount = static_cast<uint32>(part._triangles.size());
            std::vector<bool> isDegenerate(triCount, false);
            std::vector<iaVector3d> faceNormals(triCount);
            std::vector<iaVector3d> faceCentroids(triCount);
            std::vector<uint32> validTris;
            validTris.reserve(triCount);

            std::vector<uint32> degIndices;
            std::vector<iaVector3d> degPositions;

            VimesAABB partBounds;
            for (const auto &p : part._positions)
            {
                partBounds.expand(p);
            }

            for (uint32 t = 0; t < triCount; ++t)
            {
                const auto &tri = part._triangles[t];
                const iaVector3d &p0 = part._positions[tri._i0];
                const iaVector3d &p1 = part._positions[tri._i1];
                const iaVector3d &p2 = part._positions[tri._i2];
                const iaVector3d centroid = (p0 + p1 + p2) * (1.0 / 3.0);
                faceCentroids[t] = centroid;

                const iaVector3d cross = crossVec(p1 - p0, p2 - p0);
                const float64 area = 0.5 * cross.length();
                const uint32 w0 = weldIds[tri._i0];
                const uint32 w1 = weldIds[tri._i1];
                const uint32 w2 = weldIds[tri._i2];

                if (w0 == w1 || w1 == w2 || w2 == w0 || area <= config._degenerateAreaEpsilon)
                {
                    isDegenerate[t] = true;
                    degIndices.push_back(t);
                    degPositions.push_back(centroid);
                }
                else
                {
                    faceNormals[t] = cross * (0.5 / area);
                    validTris.push_back(t);
                }
            }

            if (config.isCheckEnabled(iVimesCheckID::DegenerateTriangles) && !degIndices.empty())
            {
                std::ostringstream msg;
                msg << degIndices.size() << " degenerate triangle(s) with near-zero area";
                addFinding(partReport, iVimesCheckID::DegenerateTriangles, config, sidecar, msg.str(), std::move(degIndices), std::move(degPositions));
            }

            if (config.isCheckEnabled(iVimesCheckID::NormalWindingMismatch) && part._hasNormals)
            {
                std::vector<uint32> mismatchTris;
                std::vector<iaVector3d> mismatchPos;

                for (uint32 t : validTris)
                {
                    const auto &tri = part._triangles[t];
                    const iaVector3d &fn = faceNormals[t];
                    const uint32 vids[3] = {tri._i0, tri._i1, tri._i2};
                    bool bad = false;
                    for (uint32 vid : vids)
                    {
                        const iaVector3d &vn = part._normals[vid];
                        const float64 len = vn.length();
                        if (len > 1e-8 && dotVec(vn * (1.0 / len), fn) < config._normalWindingMinDot)
                        {
                            bad = true;
                            break;
                        }
                    }
                    if (bad)
                    {
                        mismatchTris.push_back(t);
                        mismatchPos.push_back(faceCentroids[t]);
                    }
                }

                if (!mismatchTris.empty())
                {
                    std::ostringstream msg;
                    msg << mismatchTris.size() << " triangle(s) have vertex normals disagreeing with face winding";
                    addFinding(partReport, iVimesCheckID::NormalWindingMismatch, config, sidecar, msg.str(), std::move(mismatchTris), std::move(mismatchPos));
                }
            }

            if (config.isCheckEnabled(iVimesCheckID::OpenEdges) || config.isCheckEnabled(iVimesCheckID::NonManifoldEdges))
            {
                struct EdgeInfo
                {
                    uint32 _count = 0;
                    uint32 _firstTri = 0;
                    iaVector3d _midpoint;
                };

                std::unordered_map<uint64, EdgeInfo> edges;
                edges.reserve(validTris.size() * 2);

                auto addEdge = [&](uint32 wa, uint32 wb, const iaVector3d &pa, const iaVector3d &pb, uint32 triIdx)
                {
                    const uint32 lo = std::min(wa, wb);
                    const uint32 hi = std::max(wa, wb);
                    const uint64 key = (static_cast<uint64>(lo) << 32) | static_cast<uint64>(hi);
                    auto &info = edges[key];
                    if (info._count == 0)
                    {
                        info._firstTri = triIdx;
                        info._midpoint = (pa + pb) * 0.5;
                    }
                    ++info._count;
                };

                for (uint32 t : validTris)
                {
                    const auto &tri = part._triangles[t];
                    addEdge(weldIds[tri._i0], weldIds[tri._i1], part._positions[tri._i0], part._positions[tri._i1], t);
                    addEdge(weldIds[tri._i1], weldIds[tri._i2], part._positions[tri._i1], part._positions[tri._i2], t);
                    addEdge(weldIds[tri._i2], weldIds[tri._i0], part._positions[tri._i2], part._positions[tri._i0], t);
                }

                std::vector<uint32> openTris;
                std::vector<iaVector3d> openPos;
                std::vector<uint32> nonManifoldTris;
                std::vector<iaVector3d> nonManifoldPos;

                for (const auto &kv : edges)
                {
                    if (kv.second._count == 1)
                    {
                        openTris.push_back(kv.second._firstTri);
                        openPos.push_back(kv.second._midpoint);
                    }
                    else if (kv.second._count > 2)
                    {
                        nonManifoldTris.push_back(kv.second._firstTri);
                        nonManifoldPos.push_back(kv.second._midpoint);
                    }
                }

                if (config.isCheckEnabled(iVimesCheckID::OpenEdges) && !openTris.empty())
                {
                    std::ostringstream msg;
                    msg << openTris.size() << " open boundary edge(s) found";
                    addFinding(partReport, iVimesCheckID::OpenEdges, config, sidecar, msg.str(), std::move(openTris), std::move(openPos));
                }

                if (config.isCheckEnabled(iVimesCheckID::NonManifoldEdges) && !nonManifoldTris.empty())
                {
                    std::ostringstream msg;
                    msg << nonManifoldTris.size() << " non-manifold edge(s) shared by more than 2 triangles";
                    addFinding(partReport, iVimesCheckID::NonManifoldEdges, config, sidecar, msg.str(), std::move(nonManifoldTris), std::move(nonManifoldPos));
                }
            }

            if (config.isCheckEnabled(iVimesCheckID::InwardFaces) && !validTris.empty())
            {
                VimesBVH partBVH;
                partBVH.build(part._positions, part._triangles, validTris);
                const float64 rayEps = std::max(partBounds.diagonal() * 1e-6, 1e-7);

                std::vector<uint32> inwardTris;
                std::vector<iaVector3d> inwardPos;

                // Cast 3 slightly jittered rays per face and take majority parity to avoid edge-grazing ambiguity
                for (uint32 t : validTris)
                {
                    const iaVector3d &fn = faceNormals[t];
                    const iaVector3d origin = faceCentroids[t] + fn * rayEps;

                    iaVector3d ref = (std::abs(fn._x) < 0.9) ? iaVector3d(1.0, 0.0, 0.0) : iaVector3d(0.0, 1.0, 0.0);
                    iaVector3d tangent = crossVec(fn, ref);
                    tangent.normalize();
                    iaVector3d bitangent = crossVec(fn, tangent);
                    bitangent.normalize();

                    iaVector3d dirs[3] = {
                        fn + tangent * 1.13e-3 + bitangent * 0.71e-3,
                        fn - tangent * 0.97e-3 + bitangent * 1.29e-3,
                        fn + tangent * 0.53e-3 - bitangent * 1.41e-3};

                    uint32 oddVotes = 0;
                    for (int r = 0; r < 3; ++r)
                    {
                        dirs[r].normalize();
                        const uint32 hits = partBVH.countRayHits(origin, dirs[r], rayEps, t, part._positions, part._triangles);
                        if ((hits & 1U) == 1U)
                        {
                            ++oddVotes;
                        }
                    }

                    if (oddVotes >= 2)
                    {
                        inwardTris.push_back(t);
                        inwardPos.push_back(faceCentroids[t]);
                    }
                }

                if (!inwardTris.empty())
                {
                    std::ostringstream msg;
                    msg << inwardTris.size() << " inward-facing triangle(s) detected by ray parity";
                    addFinding(partReport, iVimesCheckID::InwardFaces, config, sidecar, msg.str(), std::move(inwardTris), std::move(inwardPos));
                }
            }

            if (config.isCheckEnabled(iVimesCheckID::MirroredUVs) && part._hasTexCoords)
            {
                std::vector<uint32> posTris;
                std::vector<iaVector3d> posCentroids;
                std::vector<uint32> negTris;
                std::vector<iaVector3d> negCentroids;

                for (uint32 t : validTris)
                {
                    const auto &tri = part._triangles[t];
                    const iaVector2d &uv0 = part._texCoords[tri._i0];
                    const iaVector2d &uv1 = part._texCoords[tri._i1];
                    const iaVector2d &uv2 = part._texCoords[tri._i2];

                    const float64 du1 = uv1._x - uv0._x;
                    const float64 dv1 = uv1._y - uv0._y;
                    const float64 du2 = uv2._x - uv0._x;
                    const float64 dv2 = uv2._y - uv0._y;
                    const float64 signedArea = 0.5 * (du1 * dv2 - dv1 * du2);

                    if (signedArea > config._uvAreaEpsilon)
                    {
                        posTris.push_back(t);
                        posCentroids.push_back(faceCentroids[t]);
                    }
                    else if (signedArea < -config._uvAreaEpsilon)
                    {
                        negTris.push_back(t);
                        negCentroids.push_back(faceCentroids[t]);
                    }
                }

                std::vector<uint32> mirroredTris;
                std::vector<iaVector3d> mirroredPos;

                if (config._uvMirrorMode == iVimesUVMirrorMode::ExpectedNegative)
                {
                    mirroredTris = std::move(posTris);
                    mirroredPos = std::move(posCentroids);
                }
                else if (config._uvMirrorMode == iVimesUVMirrorMode::ExpectedPositive)
                {
                    mirroredTris = std::move(negTris);
                    mirroredPos = std::move(negCentroids);
                }
                else
                {
                    if (!posTris.empty() && !negTris.empty())
                    {
                        if (posTris.size() <= negTris.size())
                        {
                            mirroredTris = std::move(posTris);
                            mirroredPos = std::move(posCentroids);
                        }
                        else
                        {
                            mirroredTris = std::move(negTris);
                            mirroredPos = std::move(negCentroids);
                        }
                    }
                }

                if (!mirroredTris.empty())
                {
                    std::ostringstream msg;
                    msg << mirroredTris.size() << " triangle(s) have mirrored UV winding";
                    addFinding(partReport, iVimesCheckID::MirroredUVs, config, sidecar, msg.str(), std::move(mirroredTris), std::move(mirroredPos));
                }
            }

            DSU dsu(maxWeldId + 1);
            for (uint32 t : validTris)
            {
                const auto &tri = part._triangles[t];
                dsu.unite(weldIds[tri._i0], weldIds[tri._i1]);
                dsu.unite(weldIds[tri._i1], weldIds[tri._i2]);
            }

            std::unordered_map<uint32, uint32> rootToComp;
            std::vector<ComponentData> localComps;
            for (uint32 t : validTris)
            {
                const auto &tri = part._triangles[t];
                const uint32 root = dsu.find(weldIds[tri._i0]);
                auto it = rootToComp.find(root);
                uint32 compIdx = 0;
                if (it == rootToComp.end())
                {
                    compIdx = static_cast<uint32>(localComps.size());
                    rootToComp[root] = compIdx;
                    ComponentData comp;
                    comp._partIndex = partIndex;
                    comp._localCompIndex = compIdx;
                    localComps.push_back(std::move(comp));
                }
                else
                {
                    compIdx = it->second;
                }
                localComps[compIdx]._triangles.push_back(t);
                localComps[compIdx]._bounds.expand(part._positions[tri._i0]);
                localComps[compIdx]._bounds.expand(part._positions[tri._i1]);
                localComps[compIdx]._bounds.expand(part._positions[tri._i2]);
            }

            partReport._componentCount = static_cast<uint32>(localComps.size());
            for (auto &comp : localComps)
            {
                outComponents.push_back(std::move(comp));
            }
        }

        void checkFloatingParts(const std::vector<ExtractedPart> &parts,
                                std::vector<ComponentData> &components,
                                const iVimesConfig &config,
                                const iVimesSidecar &sidecar,
                                iVimesReport &report)
        {
            if (!config.isCheckEnabled(iVimesCheckID::FloatingParts) || components.size() < 2)
            {
                return;
            }

            for (auto &comp : components)
            {
                const auto &part = parts[comp._partIndex];
                comp._bvh.build(part._positions, part._triangles, comp._triangles);
            }

            const float64 thresholdMeters = config._floatingPartGapThresholdMm * 0.001;
            const float64 thresholdSq = thresholdMeters * thresholdMeters;
            const size_t numComps = components.size();

            for (size_t i = 0; i < numComps; ++i)
            {
                const auto &compA = components[i];
                const auto &partA = parts[compA._partIndex];

                std::vector<std::pair<float64, size_t>> candidates;
                candidates.reserve(numComps - 1);
                for (size_t j = 0; j < numComps; ++j)
                {
                    if (i == j)
                    {
                        continue;
                    }
                    candidates.emplace_back(aabbDistanceSq(compA._bounds, components[j]._bounds), j);
                }
                std::sort(candidates.begin(), candidates.end());

                float64 bestDistSq = std::numeric_limits<float64>::infinity();

                for (const auto &cand : candidates)
                {
                    if (cand.first >= bestDistSq)
                    {
                        break;
                    }
                    const auto &compB = components[cand.second];
                    const auto &partB = parts[compB._partIndex];

                    for (uint32 ti : compA._triangles)
                    {
                        const auto &tri = partA._triangles[ti];
                        const iaVector3d &p0 = partA._positions[tri._i0];
                        const iaVector3d &p1 = partA._positions[tri._i1];
                        const iaVector3d &p2 = partA._positions[tri._i2];
                        VimesAABB triBox;
                        triBox.expand(p0);
                        triBox.expand(p1);
                        triBox.expand(p2);

                        if (aabbDistanceSq(triBox, compB._bounds) >= bestDistSq)
                        {
                            continue;
                        }

                        compB._bvh.minDistSqToTri(p0, p1, p2, triBox, partB._positions, partB._triangles, bestDistSq, thresholdSq);
                        if (bestDistSq <= thresholdSq)
                        {
                            break;
                        }
                    }

                    if (bestDistSq <= thresholdSq)
                    {
                        break;
                    }
                }

                if (bestDistSq > thresholdSq)
                {
                    const float64 gapMm = std::sqrt(bestDistSq) * 1000.0;
                    std::ostringstream msg;
                    msg << "disconnected component #" << compA._localCompIndex
                        << " floats " << std::fixed << std::setprecision(2) << gapMm
                        << " mm from nearest neighbour (threshold " << config._floatingPartGapThresholdMm << " mm)";
                    addFinding(report._parts[compA._partIndex],
                               iVimesCheckID::FloatingParts,
                               config,
                               sidecar,
                               msg.str(),
                               compA._triangles,
                               {compA._bounds.center()});
                }
            }
        }

        iVimesReport runInspection(const iaString &assetName,
                                   const std::vector<ExtractedPart> &parts,
                                   const iVimesConfig &config,
                                   const iVimesSidecar &sidecar)
        {
            iVimesReport report;
            report._assetName = assetName;
            report._sidecarPath = sidecar._sourcePath;
            report._parts.resize(parts.size());

            std::vector<ComponentData> allComponents;
            for (size_t i = 0; i < parts.size(); ++i)
            {
                inspectPart(parts[i], i, config, sidecar, report._parts[i], allComponents);
            }

            checkFloatingParts(parts, allComponents, config, sidecar, report);
            return report;
        }
    }

    iVimesReport iVimes::inspect(const iModelPtr &model,
                                 const iVimesConfig &config,
                                 const iVimesSidecar &sidecar)
    {
        if (model == nullptr)
        {
            return iVimesReport();
        }
        return inspectEntity(model->getRootEntity(), model->getSource(), config, sidecar);
    }

    iVimesReport iVimes::inspectEntity(iEntityPtr rootEntity,
                                       const iaString &assetName,
                                       const iVimesConfig &config,
                                       const iVimesSidecar &sidecar)
    {
        std::vector<ExtractedPart> parts;
        uint32 unnamedCounter = 0;
        iaMatrixd identity;
        collectEntityParts(rootEntity, identity, parts, unnamedCounter);
        return runInspection(assetName, parts, config, sidecar);
    }

    iVimesReport iVimes::inspectMesh(const iMeshPtr &mesh,
                                     const iaString &partName,
                                     const iVimesConfig &config,
                                     const iVimesSidecar &sidecar)
    {
        std::vector<ExtractedPart> parts;
        iaMatrixd identity;
        parts.push_back(extractMeshData(mesh, partName, identity));
        return runInspection(partName, parts, config, sidecar);
    }
}
