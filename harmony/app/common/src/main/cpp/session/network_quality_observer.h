#pragma once

#include "session/network_quality.h"
#include <freerdp/autodetect.h>

namespace rdp_bridge {

// Installed and removed on the FreeRDP session worker, before context destruction.
class NetworkQualityObserver {
public:
    void Attach(rdpAutoDetect* autodetect);
    void Detach();
    NetworkQualityObserver() = default;
    NetworkQualityObserver(const NetworkQualityObserver&) = delete;
    NetworkQualityObserver& operator=(const NetworkQualityObserver&) = delete;

private:
    static BOOL OnResult(rdpAutoDetect*, RDP_TRANSPORT_TYPE, UINT16,
        const rdpNetworkCharacteristicsResult*);
    rdpAutoDetect* autodetect_ = nullptr;
    uint64_t generation_ = 0;
};

} // namespace rdp_bridge
