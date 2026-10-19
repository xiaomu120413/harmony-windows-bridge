#include "session/network_quality.h"

#include <chrono>
#include <cmath>

namespace rdp_bridge {
namespace {
constexpr uint64_t kSampleIntervalMs = 1000;
constexpr uint64_t kStaleMs = 10000;
}

void NetworkQualityTracker::ResetSamples()
{
    hasSample_ = false;
    lastSampleMs_ = 0;
    averageMs_ = jitterMs_ = 0;
    previousRttMs_ = 0;
    quality_ = candidate_ = NetworkQuality::Unknown;
    candidateCount_ = 0;
}

uint64_t NetworkQualityTracker::Begin()
{
    std::lock_guard<std::mutex> lock(mutex_);
    ++generation_;
    active_ = true;
    ResetSamples();
    return generation_;
}

void NetworkQualityTracker::End(uint64_t generation)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (generation != generation_) { return; }
    active_ = false;
    ResetSamples();
}

void NetworkQualityTracker::Observe(uint64_t generation, uint32_t rttMs, uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    // UINT32_MAX and implausible values must not turn an unknown connection red.
    if (!active_ || generation != generation_ || rttMs > 60000) { return; }
    if (hasSample_ && nowMs < lastSampleMs_) { return; }
    if (hasSample_ && nowMs - lastSampleMs_ >= kStaleMs) { ResetSamples(); }
    if (hasSample_ && nowMs - lastSampleMs_ < kSampleIntervalMs) { return; }

    if (hasSample_) {
        jitterMs_ = 0.75 * jitterMs_ + 0.25 * std::abs(double(rttMs) - previousRttMs_);
        averageMs_ = 0.75 * averageMs_ + 0.25 * rttMs;
    } else {
        averageMs_ = rttMs;
    }
    previousRttMs_ = rttMs;
    lastSampleMs_ = nowMs;
    hasSample_ = true;
    const auto candidate = averageMs_ > 180 ? NetworkQuality::Poor :
        (averageMs_ > 80 || jitterMs_ > 40 ? NetworkQuality::Fair : NetworkQuality::Good);
    if (candidate == quality_) {
        candidate_ = candidate;
        candidateCount_ = 0;
        return;
    }
    if (candidate != candidate_) { candidate_ = candidate; candidateCount_ = 0; }
    ++candidateCount_;
    const uint32_t required = quality_ != NetworkQuality::Unknown &&
        static_cast<uint32_t>(candidate) > static_cast<uint32_t>(quality_) ? 5 : 3;
    if (candidateCount_ >= required) { quality_ = candidate; candidateCount_ = 0; }
}

NetworkQuality NetworkQualityTracker::Snapshot(uint64_t nowMs) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!active_ || !hasSample_ || nowMs < lastSampleMs_ || nowMs - lastSampleMs_ >= kStaleMs) {
        return NetworkQuality::Unknown;
    }
    return quality_;
}

uint64_t NetworkQualityNowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

NetworkQualityTracker& SessionNetworkQuality()
{
    static NetworkQualityTracker tracker;
    return tracker;
}
} // namespace rdp_bridge
