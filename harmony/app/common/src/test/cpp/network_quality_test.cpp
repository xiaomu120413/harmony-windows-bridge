#include "session/network_quality.h"
#include "session/network_quality_observer.h"

#include <cassert>
#include <cstdint>
#include <iostream>

using namespace rdp_bridge;

static NetworkQuality Stable(uint32_t rtt)
{
    NetworkQualityTracker tracker;
    const auto generation = tracker.Begin();
    for (uint64_t t = 0; t < 3000; t += 1000) { tracker.Observe(generation, rtt, t); }
    return tracker.Snapshot(2000);
}

static BOOL ExistingHandler(rdpAutoDetect*, RDP_TRANSPORT_TYPE, UINT16,
    const rdpNetworkCharacteristicsResult*)
{
    return FALSE;
}

int main()
{
    assert(Stable(0) == NetworkQuality::Good); // A real zero-millisecond sample is valid.
    assert(Stable(80) == NetworkQuality::Good);
    assert(Stable(81) == NetworkQuality::Fair);
    assert(Stable(180) == NetworkQuality::Fair);
    assert(Stable(181) == NetworkQuality::Poor);
    assert(Stable(UINT32_MAX) == NetworkQuality::Unknown);

    NetworkQualityTracker tracker;
    assert(tracker.Snapshot(0) == NetworkQuality::Unknown);
    auto generation = tracker.Begin();
    tracker.Observe(generation, 20, 0);
    for (uint64_t t = 1; t < 1000; ++t) { tracker.Observe(generation, 20, t); }
    assert(tracker.Snapshot(999) == NetworkQuality::Unknown); // Bursts cannot satisfy hysteresis.
    tracker.Observe(generation, 20, 1000);
    tracker.Observe(generation, 20, 2000);
    assert(tracker.Snapshot(11999) == NetworkQuality::Good);
    assert(tracker.Snapshot(12000) == NetworkQuality::Unknown); // No stale green.
    tracker.Observe(generation, 500, 13000);
    assert(tracker.Snapshot(13000) == NetworkQuality::Unknown); // Rewarm after a gap.
    tracker.Observe(generation, 500, 14000);
    tracker.Observe(generation, 500, 15000);
    assert(tracker.Snapshot(15000) == NetworkQuality::Poor);

    const auto old = generation;
    generation = tracker.Begin();
    tracker.Observe(old, 20, 16000);
    tracker.End(old);
    assert(tracker.Snapshot(16000) == NetworkQuality::Unknown);
    for (uint64_t t = 17000; t <= 19000; t += 1000) { tracker.Observe(generation, 20, t); }
    assert(tracker.Snapshot(19000) == NetworkQuality::Good);
    tracker.Observe(generation, 1000, 20000);
    assert(tracker.Snapshot(20000) == NetworkQuality::Good); // One spike does not change bars.
    tracker.Observe(generation, 1000, 21000);
    tracker.Observe(generation, 1000, 22000);
    assert(tracker.Snapshot(22000) == NetworkQuality::Poor);
    for (uint64_t t = 23000; t < 27000; t += 1000) { tracker.Observe(generation, 10, t); }
    assert(tracker.Snapshot(26000) == NetworkQuality::Poor); // Recovery is conservative.
    for (uint64_t t = 27000; t <= 70000; t += 1000) { tracker.Observe(generation, 10, t); }
    assert(tracker.Snapshot(70000) == NetworkQuality::Good);
    tracker.End(generation);
    assert(tracker.Snapshot(70000) == NetworkQuality::Unknown);

    generation = tracker.Begin();
    for (uint64_t t = 0; t <= 30000; t += 1000) { tracker.Observe(generation, t % 2000 ? 130 : 0, t); }
    assert(tracker.Snapshot(30000) == NetworkQuality::Fair); // Low average, high jitter.
    tracker.Observe(generation, 20, 1); // Old timestamps cannot resurrect old data.
    assert(tracker.Snapshot(40000) == NetworkQuality::Unknown);

    rdpAutoDetect autodetect = {};
    NetworkQualityObserver observer;
    observer.Attach(&autodetect);
    assert(autodetect.custom != nullptr && autodetect.NetworkCharacteristicsResult != nullptr);
    rdpNetworkCharacteristicsResult result = {};
    result.type = RDP_NETCHAR_RESULT_TYPE_BASE_RTT_AVG_RTT;
    result.averageRTT = 20;
    assert(autodetect.NetworkCharacteristicsResult(&autodetect, RDP_TRANSPORT_TCP, 0, &result));
    observer.Detach();
    assert(!autodetect.custom && !autodetect.NetworkCharacteristicsResult);
    assert(SessionNetworkQuality().Snapshot(NetworkQualityNowMs()) == NetworkQuality::Unknown);
    observer.Detach(); // Idempotent teardown.
    autodetect.NetworkCharacteristicsResult = ExistingHandler;
    observer.Attach(&autodetect);
    assert(autodetect.NetworkCharacteristicsResult == ExistingHandler && !autodetect.custom);
    observer.Detach();
    assert(autodetect.NetworkCharacteristicsResult == ExistingHandler);
    autodetect.NetworkCharacteristicsResult = nullptr;
    autodetect.custom = &tracker;
    observer.Attach(&autodetect);
    observer.Detach();
    assert(autodetect.custom == &tracker && !autodetect.NetworkCharacteristicsResult);
    observer.Attach(nullptr);
    observer.Detach();
    std::cout << "Network quality thresholds, jitter, freshness, lifecycle and callback ownership passed\n";
}
