// Copyright 2009 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Software/EfbCopy.h"

#include <algorithm>

#include "Common/CommonTypes.h"
#include "VideoBackends/Software/Rasterizer.h"
#include "VideoBackends/Software/SWEfbInterface.h"

#include "VideoCommon/BPMemory.h"
#include "VideoCommon/VideoCommon.h"

namespace EfbCopy
{
void ClearEfb()
{
  // Clears are queued along with triangles, so that they happen in order on the threads that own
  // the rows being cleared.
  Rasterizer::QueueClear();
}
}  // namespace EfbCopy
