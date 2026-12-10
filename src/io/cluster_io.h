#pragma once

#include <filesystem>
#include "cluster_file_header.h"

namespace cluster_io {

bool Write(
    const std::filesystem::path& path,
    const ClusterFile& data);

bool Read(
    const std::filesystem::path& path,
    ClusterFile& data);

}