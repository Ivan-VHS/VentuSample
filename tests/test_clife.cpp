#ifdef NDEBUG
#undef NDEBUG
#endif

#include "clife.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

void require(bool condition, const char* expression)
{
    if (!condition) {
        std::fprintf(stderr, "CLife test failed: %s\n", expression);
        std::abort();
    }
}

} // namespace

int main()
{
    using namespace ventu::clife;
    const std::vector<std::uint8_t> payload{1u, 2u, 3u, 4u, 5u};
    Snapshot snapshot;

    require(capture_snapshot("ventu-demo", 3u, payload, snapshot),
            "capture_snapshot");
    require(verify_snapshot(snapshot), "verify_snapshot");

    std::vector<std::uint8_t> restored;
    require(restore_snapshot(snapshot, "ventu-demo", restored),
            "restore_snapshot for matching project");
    require(restored == payload, "restored payload matches original");
    require(!restore_snapshot(snapshot, "other-project", restored),
            "restore rejects a different project");

    auto damaged = snapshot;
    require(!damaged.payload.empty(), "snapshot payload is non-empty");
    damaged.payload[0] ^= 0xffu;
    require(!verify_snapshot(damaged), "checksum detects payload corruption");

    RuntimeState state{"ventu-demo", 4u, 0.80, 0.90, 0.90, false};
    FaultEvent fault{FaultType::artifact_integrity, 0.10, false};
    require(handle_fault(state, fault, &snapshot, 0.0) ==
                RecoveryBranch::verified_restore,
            "artifact fault uses verified snapshot recovery");
    require(fault.mitigated, "verified restore marks fault mitigated");

    state.artifact_integrity = 0.20;
    state.resource_health = 0.30;
    state.processing_health = 0.20;
    require(branch_awakening(state, nullptr, 0.95) ==
                RecoveryBranch::emergency_safe_stop,
            "low viability and high threat force safe stop");
    require(state.recovery_locked, "safe stop locks recovery");

    RuntimeState invalid{"ventu-demo", 0u, 2.0, 1.0, 1.0, false};
    require(branch_awakening(invalid, nullptr, 0.0) ==
                RecoveryBranch::invalid_state,
            "out-of-range state is rejected");
    return 0;
}
