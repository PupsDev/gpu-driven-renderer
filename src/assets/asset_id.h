#ifndef RENDERER_ASSETS_ASSET_ID_H_
#define RENDERER_ASSETS_ASSET_ID_H_

#include <cstdint>

namespace renderer {

using AssetId = std::uint64_t;

inline constexpr AssetId kInvalidAssetId = 0;

}  // namespace renderer

#endif  // RENDERER_ASSETS_ASSET_ID_H_