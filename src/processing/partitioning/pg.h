#pragma once

#include <glm/glm.hpp>
#include "kdtree.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <limits>
#include <queue>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

// Graph representation:
//   centroids[i]     = position associated with graph vertex i
//   graph[i]          = adjacent graph vertices
//   graphWeights[i]   = weights in the same order as graph[i]
//
// The graph and centroid arrays must have the same size. The graph is
// expected to be undirected (each edge appears in both adjacency lists).
class GraphMethodTemplate {
public:
    using Clock = std::chrono::steady_clock;

    std::vector<glm::vec3> centroids;
    std::vector<std::vector<int>> graph;
    std::vector<std::vector<int>> graphWeights;
    std::vector<std::vector<int>> graph_original;

    std::vector<int> components;
    std::vector<int> adjwgt;

    std::string method_string;

    int iteration = 0;
    int originalCC = -1;
    int originalWeight = 260;
    int virtualWeight = 1;
    int originalEdgeCount = 0; // Directed adjacency entries.
    int addedEdges = 0;        // Undirected edges added by PGWAY.
    int newEdgeCount = 0;      // Directed adjacency entries.
    int debug = 1;

    void startTimer() {
        startTime = Clock::now();
    }

    void stopTimer() {
        stopTime = Clock::now();
    }

    [[nodiscard]] double durationMs() const {
        return std::chrono::duration<double, std::milli>(
                stopTime - startTime).count();
    }

    [[nodiscard]] double durationSeconds() const {
        return std::chrono::duration<double>(
                stopTime - startTime).count();
    }

    [[nodiscard]] static std::vector<int> computeConnectedComponentsGraph(
            const std::vector<std::vector<int>>& adjacency)
    {
        const int n = static_cast<int>(adjacency.size());
        std::vector<int> labels(n, -1);
        std::queue<int> queue;
        int componentCount = 0;

        for (int seed = 0; seed < n; ++seed) {
            if (labels[seed] != -1)
                continue;

            labels[seed] = componentCount;
            queue.push(seed);

            while (!queue.empty()) {
                const int vertex = queue.front();
                queue.pop();

                for (const int neighbor : adjacency[vertex]) {
                    if (neighbor < 0 || neighbor >= n)
                        throw std::out_of_range("Graph contains an invalid neighbor index.");

                    if (labels[neighbor] == -1) {
                        labels[neighbor] = componentCount;
                        queue.push(neighbor);
                    }
                }
            }

            ++componentCount;
        }

        return labels;
    }

    [[nodiscard]] int connectedCount() const {
        return static_cast<int>(
                std::unordered_set<int>(components.begin(), components.end()).size());
    }

    // Call after filling centroids and graph.
    // Existing graph edges receive originalWeight; graph_original stores
    // the initial adjacency structure.
    void initBase() {
        if (centroids.size() != graph.size()) {
            throw std::invalid_argument(
                    "centroids and graph must contain the same number of vertices.");
        }

        components = computeConnectedComponentsGraph(graph);
        originalCC = connectedCount();

        graphWeights.resize(graph.size());
        originalEdgeCount = 0;

        for (std::size_t vertex = 0; vertex < graph.size(); ++vertex) {
            graphWeights[vertex].assign(graph[vertex].size(), originalWeight);
            originalEdgeCount += static_cast<int>(graph[vertex].size());
        }

        newEdgeCount = originalEdgeCount;
        addedEdges = 0;
        graph_original = graph;
    }

    // Rebuild all weights while preserving the current graph adjacency order.
    void recomputeEdgeWeight() {
        graphWeights.resize(graph.size());

        for (std::size_t vertex = 0; vertex < graph.size(); ++vertex) {
            graphWeights[vertex].assign(graph[vertex].size(), originalWeight);
        }
    }

    // Flatten adjacency weights in the same order as the graph adjacency lists.
    void pushWeights() {
        if (graphWeights.size() != graph.size()) {
            throw std::logic_error("graphWeights and graph have different sizes.");
        }

        adjwgt.clear();

        for (std::size_t vertex = 0; vertex < graph.size(); ++vertex) {
            if (graphWeights[vertex].size() != graph[vertex].size()) {
                throw std::logic_error(
                        "A graph adjacency list and its weight list have different sizes.");
            }

            adjwgt.insert(
                    adjwgt.end(),
                    graphWeights[vertex].begin(),
                    graphWeights[vertex].end());
        }
    }

private:
    Clock::time_point startTime{};
    Clock::time_point stopTime{};
};


// nanoflann adaptor for std::vector<glm::vec3>.
struct GLMVectorAdaptor {
    const std::vector<glm::vec3>& points;

    explicit GLMVectorAdaptor(const std::vector<glm::vec3>& points_)
            : points(points_) {}

    [[nodiscard]] std::size_t kdtree_get_point_count() const {
        return points.size();
    }

    [[nodiscard]] float kdtree_get_pt(std::size_t index, std::size_t dimension) const {
        return points[index][static_cast<glm::length_t>(dimension)];
    }

    template <class BoundingBox>
    bool kdtree_get_bbox(BoundingBox&) const {
        return false;
    }
};

using KDTree = nanoflann::KDTreeSingleIndexAdaptor<
        nanoflann::L2_Simple_Adaptor<float, GLMVectorAdaptor>,
        GLMVectorAdaptor,
        3,
        std::size_t>;


// Finds the nearest point whose component label differs from queryComponent.
template <typename DistType>
struct FilteredNearestResultSet {
    using DistanceType = DistType;
    using ElementType = float;

    std::size_t bestIndex = std::numeric_limits<std::size_t>::max();
    DistanceType bestDistance = std::numeric_limits<DistanceType>::max();

    const int queryComponent;
    const std::vector<int>& componentIds;

    FilteredNearestResultSet(
            int queryComponent_,
            const std::vector<int>& componentIds_)
            : queryComponent(queryComponent_), componentIds(componentIds_) {}

    [[nodiscard]] std::size_t size() const { return 1; }
    [[nodiscard]] bool full() const {
        return bestIndex != std::numeric_limits<std::size_t>::max();
    }

    bool addPoint(DistanceType distance, std::size_t index) {
        if (componentIds[index] != queryComponent && distance < bestDistance) {
            bestDistance = distance;
            bestIndex = index;
        }
        // Keep searching: points from other components may be closer.
        return true;
    }

    [[nodiscard]] DistanceType worstDist() const { return bestDistance; }
    void sort() {}
};


// Finds the nearest point whose component label equals targetComponent.
template <typename DistType>
struct TargetComponentResultSet {
    using DistanceType = DistType;
    using ElementType = float;

    std::size_t bestIndex = std::numeric_limits<std::size_t>::max();
    DistanceType bestDistance = std::numeric_limits<DistanceType>::max();

    const int targetComponent;
    const std::vector<int>& componentIds;

    TargetComponentResultSet(
            int targetComponent_,
            const std::vector<int>& componentIds_)
            : targetComponent(targetComponent_), componentIds(componentIds_) {}

    [[nodiscard]] std::size_t size() const { return 1; }
    [[nodiscard]] bool full() const {
        return bestIndex != std::numeric_limits<std::size_t>::max();
    }

    bool addPoint(DistanceType distance, std::size_t index) {
        if (componentIds[index] == targetComponent && distance < bestDistance) {
            bestDistance = distance;
            bestIndex = index;
        }
        return true;
    }

    [[nodiscard]] DistanceType worstDist() const { return bestDistance; }
    void sort() {}
};


class PGWAYGraph : public GraphMethodTemplate {
public:
    // For a face/vertex candidate, find the nearest point outside its current
    // connected component, then the nearest point in the candidate's component
    // to that external point. The resulting pair links two components.
    void findNeighbour(
            int candidate,
            int& neighbour,
            int& newCandidate,
            const KDTree& index) const
    {
        const int candidateComponent = components[candidate];
        const glm::vec3& query = centroids[candidate];

        FilteredNearestResultSet<float> outsideResult(
                candidateComponent, components);

        index.findNeighbors(outsideResult, &query[0]);

        if (!outsideResult.full()) {
            neighbour = -1;
            newCandidate = -1;
            return;
        }

        neighbour = static_cast<int>(outsideResult.bestIndex);

        const glm::vec3& outsidePoint = centroids[neighbour];
        TargetComponentResultSet<float> insideResult(
                candidateComponent, components);

        index.findNeighbors(insideResult, &outsidePoint[0]);

        if (!insideResult.full()) {
            newCandidate = -1;
            return;
        }

        newCandidate = static_cast<int>(insideResult.bestIndex);
    }

    // Adds virtual edges until the graph becomes connected.
    void connect() {
        initBase();

        if (graph.empty())
            return;

        GLMVectorAdaptor adaptor(centroids);
        KDTree tree(
                3,
                adaptor,
                nanoflann::KDTreeSingleIndexAdaptorParams(10));
        tree.buildIndex();

        startTimer();

        int componentCount = connectedCount();
        iteration = 0;

        while (componentCount > 1) {
            std::set<std::pair<int, int>> candidatePairs;

            for (int candidate = 0;
                 candidate < static_cast<int>(centroids.size());
                 ++candidate)
            {
                int neighbour = -1;
                int newCandidate = -1;
                findNeighbour(candidate, neighbour, newCandidate, tree);

                if (neighbour < 0 || newCandidate < 0)
                    continue;

                if (neighbour == newCandidate)
                    continue;

                candidatePairs.insert(std::minmax(newCandidate, neighbour));
            }

            int edgesAddedThisIteration = 0;

            for (const auto& [a, b] : candidatePairs) {
                // Components differ at the beginning of this iteration, so
                // this edge should not already exist. Check anyway to keep
                // the adjacency structure free of duplicate edges.
                const bool alreadyAdjacent =
                        std::find(graph[a].begin(), graph[a].end(), b) != graph[a].end();

                if (alreadyAdjacent)
                    continue;

                graph[a].push_back(b);
                graph[b].push_back(a);

                graphWeights[a].push_back(virtualWeight);
                graphWeights[b].push_back(virtualWeight);

                ++addedEdges;
                edgesAddedThisIteration += 2; // Directed adjacency entries.
            }

            if (edgesAddedThisIteration == 0) {
                stopTimer();
                throw std::runtime_error(
                        "PGWAY could not add any edge; the graph may be invalid or the "
                        "nearest-neighbor search failed to find a point in another component.");
            }

            newEdgeCount += edgesAddedThisIteration;
            components = computeConnectedComponentsGraph(graph);
            componentCount = connectedCount();

            if (debug > 0) {
                std::cout
                        << "iteration = " << iteration
                        << "  CC = " << componentCount
                        << "  added edges = " << addedEdges
                        << '\n';
            }

            ++iteration;
        }

        stopTimer();
    }
};
