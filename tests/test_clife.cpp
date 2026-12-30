#ifdef NDEBUG
#undef NDEBUG
#endif

#include "clife.hpp"

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    using namespace ventu::clife;
    const std::vector<std::uint8_t> payload{1u, 2u, 3u, 4u, 5u};
    Snapshot snapshot;
    require(capture_snapshot("ventu-demo", 3u, payload, snapshot), "snapshot capture failed");
    require(verify_snapshot(snapshot), "captured snapshot did not verify");

    std::vector<std::uint8_t> restored;
    require(restore_snapshot(snapshot, "ventu-demo", restored), "snapshot restore failed");
    require(restored == payload, "restored payload differs from source");
    require(!restore_snapshot(snapshot, "other-project", restored), "cross-project restore must be rejected");

    auto damaged = snapshot;
    require(!damaged.payload.empty(), "snapshot payload is non-empty");
    damaged.payload[0] ^= 0xffu;
    require(!verify_snapshot(damaged), "tampered snapshot must fail verification");

    RuntimeState state{"ventu-demo", 4u, 0.80, 0.90, 0.90, false};
    FaultEvent fault{FaultType::artifact_integrity, 0.10, false};
    require(handle_fault(state, fault, &snapshot, 0.0) == RecoveryBranch::verified_restore, "verified recovery branch was not selected");
    require(fault.mitigated, "successfully restored fault must be marked mitigated");

    state.artifact_integrity = 0.20;
    state.resource_health = 0.30;
    state.processing_health = 0.20;
    require(branch_awakening(state, nullptr, 0.95) == RecoveryBranch::emergency_safe_stop, "unsafe recovery must stop");
    require(state.recovery_locked, "emergency stop must lock recovery");

    RuntimeState invalid{"ventu-demo", 0u, 2.0, 1.0, 1.0, false};
    require(branch_awakening(invalid, nullptr, 0.0) == RecoveryBranch::invalid_state, "invalid state must be rejected");
    return 0;
}
