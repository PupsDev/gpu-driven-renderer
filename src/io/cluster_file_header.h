#pragma once

#include <cstdint>
#include <vector>
enum ClusterFileFlags : uint32_t {
  HasNormals       = 1 << 0,
  HasTexCoords     = 1 << 1,
  HasMaterials     = 1 << 2,
  Quantized        = 1 << 3,
  Compressed       = 1 << 4
};
struct ClusterFileHeader {
  char magic[4] = {'C', 'L', 'S', 'T'};
  uint32_t version = 1;

  uint32_t flags = 0;
  uint32_t object_count = 0;
  uint32_t cluster_count = 0;
  uint32_t vertex_count = 0;

  uint64_t index_count = 0;

  uint64_t objects_offset = 0;
  uint64_t clusters_offset = 0;
  uint64_t vertices_offset = 0;
  uint64_t indices_offset = 0;
  uint64_t strings_offset = 0;
  uint64_t strings_size = 0;
};

static_assert(sizeof(ClusterFileHeader) == 80);

struct ObjectDescriptor {
  uint32_t name_offset;

  uint32_t first_cluster;
  uint32_t cluster_count;
  uint32_t material_id;

  float bbox_min[3];
  float bbox_max[3];
};

static_assert(sizeof(ObjectDescriptor) == 40);

struct alignas(16) ClusterDescriptor {
  uint32_t first_vertex;
  uint32_t vertex_count;

  uint32_t first_index;
  uint32_t index_count;

  float center[3];
  float radius;
};

static_assert(sizeof(ClusterDescriptor) == 32);

struct ClusterFile {
  std::vector<ObjectDescriptor> objects;
  std::vector<ClusterDescriptor> clusters;

  std::vector<float> positions;
  std::vector<uint16_t> indices;

  std::vector<char> strings;
};