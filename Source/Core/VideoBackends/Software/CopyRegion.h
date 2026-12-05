#pragma once

#include "Common/Assert.h"
#include "Common/MathUtil.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace SW
{
// Copies a region of source to a region of destination, performing nearest-neighbor rescaling
template <typename T>
void CopyRegion(const T* const source, const MathUtil::Rectangle<int>& srcrect, const int src_width,
                const int src_height, T* destination, const MathUtil::Rectangle<int>& dstrect,
                const int dst_width, const int dst_height)
{
  ASSERT(srcrect.top >= 0 && srcrect.bottom <= src_height);
  ASSERT(srcrect.left >= 0 && srcrect.right <= src_width);
  ASSERT(dstrect.top >= 0 && dstrect.bottom <= dst_height);
  ASSERT(dstrect.left >= 0 && dstrect.right <= dst_width);

  int copy_width = dstrect.GetWidth();
  int copy_height = dstrect.GetHeight();

  double x_ratio = srcrect.GetWidth() / static_cast<double>(dstrect.GetWidth());
  double y_ratio = srcrect.GetHeight() / static_cast<double>(dstrect.GetHeight());

  // The source column of each destination column is the same for every row.
  std::vector<int> src_xs(std::max(copy_width, 0));
  for (int x_off = 0; x_off < copy_width; x_off++)
    src_xs[x_off] = srcrect.left + static_cast<int>(std::round(x_off * x_ratio));
  // With no horizontal scaling, each row is a plain copy (x_ratio is exactly 1).
  const bool same_width = srcrect.GetWidth() == copy_width;

  for (int y_off = 0; y_off < copy_height; y_off++)
  {
    const int dst_y = dstrect.top + y_off;
    const int src_y = srcrect.top + static_cast<int>(std::round(y_off * y_ratio));
    T* const dst_row = destination + (dst_y * dst_width) + dstrect.left;
    const T* const src_row = source + (src_y * src_width);

    if (same_width)
    {
      std::memmove(dst_row, src_row + srcrect.left, sizeof(T) * copy_width);
      continue;
    }
    for (int x_off = 0; x_off < copy_width; x_off++)
      dst_row[x_off] = src_row[src_xs[x_off]];
  }
}

// Copies the entire image from source to destination, performing nearest-neighbor rescaling
template <typename T>
void CopyRegion(const T* const source, const int src_width, const int src_height, T* destination,
                const int dst_width, const int dst_height)
{
  MathUtil::Rectangle<int> srcrect{0, 0, src_width, src_height};
  MathUtil::Rectangle<int> dstrect{0, 0, dst_width, dst_height};
  CopyRegion(source, srcrect, src_width, src_height, destination, dstrect, dst_width, dst_height);
}
}  // namespace SW
