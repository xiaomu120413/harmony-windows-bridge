#pragma once

#include <cstdint>
#include <string>

namespace rdp_bridge {

struct RdpgfxFrameProgress {
    bool available = false;
    bool bridgeAttached = false;
    uint64_t startFrames = 0;
    uint64_t endFrames = 0;
    uint64_t surfaceCommands = 0;
};
void SetRdpgfxBridgeAttached(bool attached);

RdpgfxFrameProgress SnapshotRdpgfxFrameProgress();

} // namespace rdp_bridge
