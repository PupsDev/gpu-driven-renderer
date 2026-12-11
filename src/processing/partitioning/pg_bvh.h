#pragma once

#include "bvh.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

// Iterative CrossNN -> reverse TargetNN, following OursGraphBVH.
class ProximityGraph {
public:
    using Points = std::vector<glm::vec3>;
    using Adjacency = std::vector<std::vector<int>>;
    using Edge = std::pair<int, int>;

    struct Result {
        Adjacency adjacency;
        std::vector<Edge> virtualEdges;
        std::vector<int> initialComponents;
        std::vector<int> components;
        int mergeRounds = 0;
    };

    [[nodiscard]] Result build(const Points& points,
                               const Adjacency& graph) const {
        validate(points, graph);
        Result result;
        result.adjacency = graph;
        result.components = connectedComponents(graph);
        result.initialComponents = result.components;
        int count = componentCount(result.components);
        if (count <= 1) return result;

        PointBVH_OPTI bvh;
        // Also compatible with the original BVH, which needs external bounds.
        bvh.bboxMin = bvh.bboxMax = points.front();
        for (const auto& p : points) {
            bvh.bboxMin = glm::min(bvh.bboxMin, p);
            bvh.bboxMax = glm::max(bvh.bboxMax, p);
        }
        bvh.build(points, result.components);

        while (count > 1) {
            auto edges = generateEdges(points, bvh);
            appendEdges(result, edges);
            result.components = connectedComponents(result.adjacency);
            const int nextCount = componentCount(result.components);
            if (nextCount >= count)
                throw std::runtime_error("ProximityGraph: connectivity stalled");
            count = nextCount;
            ++result.mergeRounds;
            if (count > 1) bvh.updateComponents(result.components);
        }
        return result;
    }

private:
    static std::vector<Edge> generateEdges(const Points& points,
                                           PointBVH_OPTI& bvh) {
        const int n = static_cast<int>(points.size());
        // One independent output slot per query: no locks or shared push_back.
        std::vector<Edge> edges(n, Edge{-1, -1});
        const float infinity = std::numeric_limits<float>::infinity();


#pragma omp parallel for schedule(dynamic, 256)
        for (int p = 0; p < n; ++p) {
            float bound = bvh.upperBound[p];
            int q = bvh.nearestDifferentComponent(p, bound);
            // Older BVH uses strict <, which can reject the seed itself.
            if (q < 0) {
                bound = infinity;
                q = bvh.nearestDifferentComponent(p, bound);
            }
            if (q < 0 || q >= n || bvh.components[q] == bvh.components[p])
                continue;

            const auto d = points[q] - points[p];
            const float distance2 = glm::dot(d, d);
            const int r = bvh.nearestInComponent(q, bvh.components[p], distance2);
            if (r < 0 || r >= n || bvh.components[r] != bvh.components[p])
                continue;

            edges[p] = std::minmax(r, q);
        }
        // With more than one component every query has a valid candidate.
        // Report failures rather than silently changing the graph.
        for (const auto& e : edges)
            if (e.first < 0)
                throw std::runtime_error("ProximityGraph: CrossNN or TargetNN failed");
        std::sort(edges.begin(), edges.end());
        edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
        return edges;
    }

    static void appendEdges(Result& result, const std::vector<Edge>& edges) {
        std::vector<std::size_t> addedDegree(result.adjacency.size(), 0);
        for (const auto& [a, b] : edges) {
            ++addedDegree[a];
            ++addedDegree[b];
        }
        for (std::size_t i = 0; i < addedDegree.size(); ++i)
            if (addedDegree[i])
                result.adjacency[i].reserve(result.adjacency[i].size() + addedDegree[i]);
        for (const auto& [a, b] : edges) {
            result.adjacency[a].push_back(b);
            result.adjacency[b].push_back(a);
            result.virtualEdges.emplace_back(a, b);
        }
    }

    static std::vector<int> connectedComponents(const Adjacency& graph) {
        const int n = static_cast<int>(graph.size());
        std::vector<int> labels(n, -1), queue;
        int component = 0;
        for (int i = 0; i < n; ++i) {
            if (labels[i] >= 0) continue;
            queue.clear();
            queue.push_back(i);
            labels[i] = component;
            for (std::size_t j = 0; j < queue.size(); ++j) {
                for (int v : graph[queue[j]]) {
                    if (labels[v] >= 0) continue;
                    labels[v] = component;
                    queue.push_back(v);
                }
            }
            ++component;
        }
        return labels;
    }

    static int componentCount(const std::vector<int>& labels) {
        return labels.empty() ? 0 : *std::max_element(labels.begin(), labels.end()) + 1;
    }

    static void validate(const Points& points, const Adjacency& graph) {
        if (points.size() != graph.size())
            throw std::invalid_argument("Expected one graph vertex per point");
        if (points.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("Graph too large");
        for (const auto& p : points)
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                throw std::invalid_argument("Non-finite point");
        // Input is required to be an undirected adjacency list.
        for (std::size_t i = 0; i < graph.size(); ++i)
            for (int v : graph[i])
                if (v < 0 || static_cast<std::size_t>(v) >= graph.size())
                    throw std::invalid_argument("Invalid adjacency index");
    }
};
