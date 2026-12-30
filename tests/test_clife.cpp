#ifdef NDEBUG
#undef NDEBUG
#endif

#include "clife.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (condition) return;
    std::fprintf(stderr, "CLife checkpoint recovery test failed: %s\n", message);
    std::exit(EXIT_FAILURE);
}
}

int main() {
    using namespace ventu::clife;
    const std::vector<std::uint8_t> payload{1u, 2u, 3u, 4u, 5u};
    Snapshot snapshot;
    require(capture_snapshot("ventu-demo", 3u, payload, snapshot),
            "snapshot capture must succeed");
    require(verify_snapshot(snapshot), "captured snapshot must verify");

    std::vector<std::uint8_t> restored;
    require(restore_snapshot(snapshot, "ventu-demo", restored),
            "matching project snapshot must restore");
    require(restored == payload, "restored bytes must match source payload");
    require(!restore_snapshot(snapshot, "other-project", restored),
            "snapshot from a different project must be rejected");

    auto damaged = snapshot;
    damaged.payload[0] ^= 0xffu;
    require(!verify_snapshot(damaged), "modified payload must fail checksum verification");

    RuntimeState state{"ventu-demo", 4u, 0.80, 0.90, 0.90, false};
    FaultEvent fault{FaultType::artifact_integrity, 0.10, false};
    require(handle_fault(state, fault, &snapshot, 0.0) == RecoveryBranch::verified_restore,
            "integrity fault should recover from a verified snapshot");
    require(fault.mitigated, "verified restore should mark the fault as mitigated");

    state.artifact_integrity = 0.20;
    state.resource_health = 0.30;
    state.processing_health = 0.20;
    require(branch_awakening(state, nullptr, 0.95) == RecoveryBranch::emergency_safe_stop,
            "critical threat and degraded state must trigger safe stop");
    require(state.recovery_locked, "emergency safe stop must lock recovery");

    RuntimeState invalid{"ventu-demo", 0u, 2.0, 1.0, 1.0, false};
    require(branch_awakening(invalid, nullptr, 0.0) == RecoveryBranch::invalid_state,
            "out-of-range health metrics must be rejected");
    return 0;
}
