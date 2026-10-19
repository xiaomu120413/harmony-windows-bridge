#pragma once

#include <cstdint>
#include <mutex>

namespace rdp_bridge {

// Values are the number of illuminated bars. Missing/stale data is always Unknown.
enum class NetworkQuality : uint32_t { Unknown = 0, Poor = 1, Fair = 2, Good = 3 };

class NetworkQualityTracker {
public:
    uint64_t Begin();
    void End(uint64_t generation);
    void Observe(uint64_t generation, uint32_t rttMs, uint64_t nowMs);
    NetworkQuality Snapshot(uint64_t nowMs) const;

private:
    void ResetSamples();
    mutable std::mutex mutex_;
    uint64_t generation_ = 0;
    bool active_ = false;
    bool hasSample_ = false;
    uint64_t lastSampleMs_ = 0;
    double averageMs_ = 0;
    double jitterMs_ = 0;
    uint32_t previousRttMs_ = 0;
    NetworkQuality quality_ = NetworkQuality::Unknown;
    NetworkQuality candidate_ = NetworkQuality::Unknown;
    uint32_t candidateCount_ = 0;
};

uint64_t NetworkQualityNowMs();
NetworkQualityTracker& SessionNetworkQuality();

} // namespace rdp_bridge
