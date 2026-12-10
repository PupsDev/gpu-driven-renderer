#include "cluster_io.h"

#include <fstream>
#include <cstring>
#include <limits>
#include <type_traits>
#include <utility>
#include <bit>

namespace cluster_io {

static_assert(std::endian::native == std::endian::little);

template<typename T>
bool WriteVector(
    std::ofstream& file,
    const std::vector<T>& buffer)
{
  static_assert(std::is_trivially_copyable_v<T>);

  if (buffer.empty())
    return true;

  file.write(
      reinterpret_cast<const char*>(buffer.data()),
      buffer.size() * sizeof(T));

  return file.good();
}

template<typename T>
bool ReadVector(
    std::ifstream& file,
    std::vector<T>& buffer,
    size_t count)
{
  static_assert(std::is_trivially_copyable_v<T>);

  if (count > buffer.max_size())
    return false;

  buffer.resize(count);

  if (buffer.empty())
    return true;

  file.read(
      reinterpret_cast<char*>(buffer.data()),
      count * sizeof(T));

  return file.good();
}


uint64_t ComputeLayout(ClusterFileHeader& header)
{
  header.objects_offset = sizeof(ClusterFileHeader);

  header.clusters_offset =
      header.objects_offset +
      uint64_t(header.object_count) *
      sizeof(ObjectDescriptor);

  header.vertices_offset =
      header.clusters_offset +
      uint64_t(header.cluster_count) *
      sizeof(ClusterDescriptor);

  header.indices_offset =
      header.vertices_offset +
      uint64_t(header.vertex_count) *
      3 * sizeof(float);

  header.strings_offset =
      header.indices_offset +
      header.index_count * sizeof(uint16_t);

  return header.strings_offset +
         header.strings_size;
}
bool cluster_io::Write(
    const std::filesystem::path& path,
    const ClusterFile& data)
{
  constexpr auto max_count =
      std::numeric_limits<uint32_t>::max();

  if (data.positions.size() % 3 != 0 ||
      data.objects.size() > max_count ||
      data.clusters.size() > max_count ||
      data.positions.size() / 3 > max_count ||
      data.indices.size() > max_count ||
      data.strings.size() > max_count)
  {
    return false;
  }

  ClusterFileHeader header{};

  header.object_count =
      static_cast<uint32_t>(data.objects.size());

  header.cluster_count =
      static_cast<uint32_t>(data.clusters.size());

  header.vertex_count =
      static_cast<uint32_t>(data.positions.size() / 3);

  header.index_count = data.indices.size();
  header.strings_size = data.strings.size();

  ComputeLayout(header);

  std::ofstream file(
      path, std::ios::binary | std::ios::trunc);

  if (!file)
    return false;

  file.write(
      reinterpret_cast<const char*>(&header),
      sizeof(ClusterFileHeader));

  if (!file)
    return false;

  if (!WriteVector(file, data.objects)   ||
      !WriteVector(file, data.clusters)  ||
      !WriteVector(file, data.positions) ||
      !WriteVector(file, data.indices)   ||
      !WriteVector(file, data.strings))
  {
    return false;
  }

  file.close();

  return !file.fail();
}
bool cluster_io::Read(
    const std::filesystem::path& path,
    ClusterFile& data)
{
    std::ifstream file(
        path, std::ios::binary | std::ios::ate);

    if (!file)
        return false;

    const auto end = file.tellg();

    if (end < 0)
        return false;

    const uint64_t file_size =
        static_cast<uint64_t>(end);

    if (file_size < sizeof(ClusterFileHeader))
        return false;

    file.seekg(0, std::ios::beg);

    ClusterFileHeader header{};

    file.read(
        reinterpret_cast<char*>(&header),
        sizeof(ClusterFileHeader));

    if (!file)
        return false;

    // Check file format.
    if (std::memcmp(header.magic, "CLST", 4) != 0)
        return false;

    if (header.version != 1)
        return false;

    // No optional features supported yet.
    if (header.flags != 0)
        return false;

    constexpr auto max_count =
        std::numeric_limits<uint32_t>::max();

    if (header.index_count > max_count ||
        header.strings_size > max_count)
        return false;

    // Validate file layout.
    ClusterFileHeader expected = header;

    if (ComputeLayout(expected) != file_size)
        return false;

    if (header.objects_offset != expected.objects_offset ||
        header.clusters_offset != expected.clusters_offset ||
        header.vertices_offset != expected.vertices_offset ||
        header.indices_offset != expected.indices_offset ||
        header.strings_offset != expected.strings_offset)
    {
        return false;
    }

    ClusterFile result;

    if (!ReadVector(file, result.objects,
                    header.object_count) ||

        !ReadVector(file, result.clusters,
                    header.cluster_count) ||

        !ReadVector(file, result.positions,
                    size_t(header.vertex_count) * 3) ||

        !ReadVector(file, result.indices,
                    header.index_count) ||

        !ReadVector(file, result.strings,
                    header.strings_size))
    {
        return false;
    }

    data = std::move(result);

    return true;
}

}