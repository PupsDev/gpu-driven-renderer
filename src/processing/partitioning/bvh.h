#pragma once

#include <glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

class PointBVH_OPTI {
public:
    using MortonCode = std::uint64_t;
    static constexpr int kMixed = -1;
    static constexpr int kLeafSize = 8;
    static constexpr float kInfinity = std::numeric_limits<float>::infinity();

    struct BVHNode {
        glm::vec3 bmin{0.0f}, bmax{0.0f};
        int left = -1, right = -1;
        int start = 0, count = 0;
        int componentID = kMixed;
        bool isLeaf() const noexcept { return left == -1; }
    };

    // Non-owning: positions must remain alive and unchanged until rebuild.
    const std::vector<glm::vec3>* points = nullptr;
    std::vector<int> components, indices;
    std::vector<BVHNode> nodes;
    std::vector<MortonCode> mortonCodes;
    glm::vec3 bboxMin{0.0f}, bboxMax{0.0f};
    std::vector<float> upperBound;

    void build(const std::vector<glm::vec3>& pts,
               const std::vector<int>& componentIDs) {
        validateComponents(componentIDs, pts.size());
        if (pts.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("Too many points");
        for (const auto& p : pts)
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                throw std::invalid_argument("Non-finite point");

        points = &pts;
        components = componentIDs;
        indices.resize(pts.size());
        std::iota(indices.begin(), indices.end(), 0);
        nodes.clear();
        mortonCodes.resize(pts.size());
        mortonOrder_.resize(pts.size());
        bboxMin = bboxMax = glm::vec3(0.0f);
        if (!pts.empty()) {
            buildNode(0, static_cast<int>(pts.size()));
            bboxMin = nodes.front().bmin;
            bboxMax = nodes.front().bmax;
            for (std::size_t i = 0; i < pts.size(); ++i)
                mortonCodes[i] = morton(pts[i]);
        }
        std::iota(mortonOrder_.begin(), mortonOrder_.end(), 0);
        std::sort(mortonOrder_.begin(), mortonOrder_.end(), [&](int a, int b) {
            return mortonCodes[a] == mortonCodes[b] ? a < b : mortonCodes[a] < mortonCodes[b];
        });
        computeUpperBounds();
    }

    void updateComponents(const std::vector<int>& labels) {
        if (!points) throw std::logic_error("Build BVH first");
        validateComponents(labels, points->size());
        components = labels;
        // Preorder allocation guarantees children have larger indices.
        for (std::size_t i = nodes.size(); i-- > 0;) refreshLabel(static_cast<int>(i));
        computeUpperBounds();
    }

    void computeUpperBounds() {
        const auto n = points ? points->size() : 0;
        upperBound.assign(n, kInfinity);
        upperCandidate_.assign(n, -1);
        for (std::size_t i = 1; i < mortonOrder_.size(); ++i) {
            const int a = mortonOrder_[i - 1], b = mortonOrder_[i];
            if (components[a] == components[b]) continue;
            const float d2 = squaredDistance((*points)[a], (*points)[b]);
            seed(a, b, d2);
            seed(b, a, d2);
        }
    }

    // All bounds are squared distances, inclusive. On failure, bound is unchanged.
    [[nodiscard]] int nearestDifferentComponent(int queryPointID, float& bestDist2) const {
        checkPoint(queryPointID);
        const int c = components[queryPointID];
        const int candidate = upperCandidate_[queryPointID];
        int best = -1;
        float bound = bestDist2;
        if (candidate >= 0 && upperBound[queryPointID] <= bound) {
            best = candidate;
            bound = upperBound[queryPointID];
        }
        best = traverse((*points)[queryPointID], bound, best,
                        [c](const BVHNode& n) { return n.componentID != c; },
                        [&](int p) { return components[p] != c; });
        if (best >= 0) bestDist2 = bound;
        return best;
    }

    [[nodiscard]] int nearestInComponent(int queryPointID, int targetComponent,
                                         float bestDist2 = kInfinity) const {
        checkPoint(queryPointID);
        if (targetComponent < 0) throw std::invalid_argument("Invalid component");
        return traverse((*points)[queryPointID], bestDist2, -1,
                        [=](const BVHNode& n) { return n.componentID == kMixed || n.componentID == targetComponent; },
                        [&](int p) { return p != queryPointID && components[p] == targetComponent; });
    }

    [[nodiscard]] int nearestPoint(const glm::vec3& query, float& bestDist2) const {
        return traverse(query, bestDist2, -1,
                        [](const BVHNode&) { return true; }, [](int) { return true; });
    }

    [[nodiscard]] static std::vector<int> computeConnectedComponentsGraph(
            const std::vector<std::vector<int>>& g) {
        return connectedComponents(g.size(), [&](int v, auto visit) {
            for (int u : g[v]) visit(u);
        });
    }

    [[nodiscard]] static std::vector<int> computeConnectedComponents(
            const std::vector<std::vector<int>>& adjacency)
    {
        return computeConnectedComponentsGraph(adjacency);
    }

    static float distanceSquaredToAABB(const glm::vec3& p, const glm::vec3& lo,
                                       const glm::vec3& hi) noexcept {
        return squaredDistance(p, glm::clamp(p, lo, hi));
    }

private:
    std::vector<int> mortonOrder_, upperCandidate_;

    static float squaredDistance(const glm::vec3& a, const glm::vec3& b) noexcept {
        const glm::vec3 d = a - b;
        return glm::dot(d, d);
    }

    static void validateComponents(const std::vector<int>& c, std::size_t n) {
        if (c.size() != n || std::any_of(c.begin(), c.end(), [](int x) { return x < 0; }))
            throw std::invalid_argument("Expected one nonnegative component ID per point");
    }

    void checkPoint(int p) const {
        if (!points || p < 0 || static_cast<std::size_t>(p) >= points->size())
            throw std::out_of_range("Invalid query point");
    }

    void seed(int p, int candidate, float d2) {
        if (upperCandidate_[p] < 0 || d2 < upperBound[p] ||
            (d2 == upperBound[p] && candidate < upperCandidate_[p])) {
            upperBound[p] = d2;
            upperCandidate_[p] = candidate;
        }
    }

    static MortonCode expandBits(MortonCode v) noexcept {
        v &= 0x1fffffULL;
        v = (v | (v << 32)) & 0x1f00000000ffffULL;
        v = (v | (v << 16)) & 0x1f0000ff0000ffULL;
        v = (v | (v << 8))  & 0x100f00f00f00f00fULL;
        v = (v | (v << 4))  & 0x10c30c30c30c30c3ULL;
        v = (v | (v << 2))  & 0x1249249249249249ULL;
        return v;
    }

    MortonCode morton(const glm::vec3& p) const noexcept {
        MortonCode q[3]{};
        for (int a = 0; a < 3; ++a) {
            const double extent = double(bboxMax[a]) - double(bboxMin[a]);
            if (extent > 0.0) {
                const double t = (double(p[a]) - double(bboxMin[a])) / extent;
                q[a] = static_cast<MortonCode>(std::clamp(t, 0.0, 1.0) * 2097151.0);
            }
        }
        return (expandBits(q[0]) << 2) | (expandBits(q[1]) << 1) | expandBits(q[2]);
    }

    void refreshLabel(int id) {
        auto& n = nodes[id];
        if (!n.isLeaf()) {
            const int a = nodes[n.left].componentID, b = nodes[n.right].componentID;
            n.componentID = a == b ? a : kMixed;
            return;
        }
        const int c = components[indices[n.start]];
        n.componentID = c;
        for (int i = n.start + 1; i < n.start + n.count; ++i)
            if (components[indices[i]] != c) { n.componentID = kMixed; break; }
    }

    int buildNode(int start, int end) {
        const int id = static_cast<int>(nodes.size());
        BVHNode n;
        n.start = start;
        n.count = end - start;
        n.bmin = n.bmax = (*points)[indices[start]];
        for (int i = start + 1; i < end; ++i) {
            const auto& p = (*points)[indices[i]];
            n.bmin = glm::min(n.bmin, p);
            n.bmax = glm::max(n.bmax, p);
        }
        nodes.push_back(n);
        if (n.count > kLeafSize) {
            const glm::vec3 extent = n.bmax - n.bmin;
            int axis = extent.y > extent.x ? 1 : 0;
            if (extent.z > extent[axis]) axis = 2;
            const int mid = start + n.count / 2;
            std::nth_element(indices.begin() + start, indices.begin() + mid,
                             indices.begin() + end, [&](int a, int b) {
                        const float x = (*points)[a][axis], y = (*points)[b][axis];
                        return x == y ? a < b : x < y;
                    });
            const int left = buildNode(start, mid), right = buildNode(mid, end);
            nodes[id].left = left;
            nodes[id].right = right;
        }
        refreshLabel(id);
        return id;
    }

    template<class NodeFilter, class PointFilter>
    int traverse(const glm::vec3& query, float& bound, int best,
                 NodeFilter acceptNode, PointFilter acceptPoint) const {
        if (nodes.empty() || !(bound >= 0.0f)) return -1;
        struct Entry { int id; float d2; };
        // Median splitting and int-sized point counts imply depth < 32.
        std::array<Entry, 64> stack;
        std::size_t size = 0;
        auto distance = [&](int id) {
            const auto& n = nodes[id];
            return distanceSquaredToAABB(query, n.bmin, n.bmax);
        };
        if (acceptNode(nodes[0])) stack[size++] = {0, distance(0)};
        while (size != 0) {
            const Entry e = stack[--size];
            if (e.d2 > bound) continue;
            const auto& n = nodes[e.id];
            if (n.isLeaf()) {
                for (int i = n.start; i < n.start + n.count; ++i) {
                    const int p = indices[i];
                    if (!acceptPoint(p)) continue;
                    const float d2 = squaredDistance(query, (*points)[p]);
                    if (d2 < bound || (d2 == bound && (best < 0 || p < best))) {
                        bound = d2;
                        best = p;
                    }
                }
                continue;
            }
            const bool l = acceptNode(nodes[n.left]), r = acceptNode(nodes[n.right]);
            Entry a{n.left, l ? distance(n.left) : kInfinity};
            Entry b{n.right, r ? distance(n.right) : kInfinity};
            if (a.d2 > b.d2) std::swap(a, b);
            // Explicit filter needed even when bound is infinity.
            if (acceptNode(nodes[b.id]) && b.d2 <= bound) stack[size++] = b;
            if (acceptNode(nodes[a.id]) && a.d2 <= bound) stack[size++] = a;
        }
        return best;
    }

    template<class Neighbors>
    static std::vector<int> connectedComponents(std::size_t n, Neighbors neighbors) {
        if (n > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("Graph too large");
        std::vector<int> labels(n, -1), queue;
        int c = 0;
        for (int start = 0; start < static_cast<int>(n); ++start) {
            if (labels[start] >= 0) continue;
            queue.clear();
            queue.push_back(start);
            labels[start] = c;
            for (std::size_t i = 0; i < queue.size(); ++i) {
                neighbors(queue[i], [&](int u) {
                    if (u < 0) return;
                    if (static_cast<std::size_t>(u) >= n) throw std::out_of_range("Invalid neighbor");
                    if (labels[u] < 0) { labels[u] = c; queue.push_back(u); }
                });
            }
            ++c;
        }
        return labels;
    }
};
