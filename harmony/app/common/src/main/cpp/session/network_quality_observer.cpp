#include "session/network_quality_observer.h"

namespace rdp_bridge {

void NetworkQualityObserver::Attach(rdpAutoDetect* autodetect)
{
    Detach();
    generation_ = SessionNetworkQuality().Begin();
    // Do not overwrite another consumer's callback context. Unsupported stays gray.
    if (!autodetect || autodetect->custom || autodetect->NetworkCharacteristicsResult) { return; }
    autodetect_ = autodetect;
    autodetect->custom = this;
    autodetect->NetworkCharacteristicsResult = OnResult;
}

void NetworkQualityObserver::Detach()
{
    if (autodetect_) {
        if (autodetect_->NetworkCharacteristicsResult == OnResult) {
            autodetect_->NetworkCharacteristicsResult = nullptr;
        }
        if (autodetect_->custom == this) { autodetect_->custom = nullptr; }
        autodetect_ = nullptr;
    }
    if (generation_) { SessionNetworkQuality().End(generation_); generation_ = 0; }
}

BOOL NetworkQualityObserver::OnResult(rdpAutoDetect* autodetect, RDP_TRANSPORT_TYPE transport,
    UINT16, const rdpNetworkCharacteristicsResult* result)
{
    if (!autodetect || !autodetect->custom || !result || transport != RDP_TRANSPORT_TCP) { return TRUE; }
    auto* self = static_cast<NetworkQualityObserver*>(autodetect->custom);
    switch (result->type) {
        case RDP_NETCHAR_RESULT_TYPE_BASE_RTT_AVG_RTT:
        case RDP_NETCHAR_RESULT_TYPE_BW_AVG_RTT:
        case RDP_NETCHAR_RESULT_TYPE_BASE_RTT_BW_AVG_RTT:
            SessionNetworkQuality().Observe(self->generation_, result->averageRTT, NetworkQualityNowMs());
            break;
        default:
            break;
    }
    return TRUE;
}
} // namespace rdp_bridge
