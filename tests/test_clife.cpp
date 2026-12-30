#ifdef NDEBUG
#undef NDEBUG
#endif

#include "clife.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

} // namespace

int main()
{
    using namespace ventu::clife;

    try {
        const std::vector<std::uint8_t> payload{1u, 2u, 3u, 4u, 5u};
        Snapshot snapshot;
        require(capture_snapshot("ventu-demo", 3u, payload, snapshot),
                "snapshot capture should succeed");
        require(verify_snapshot(snapshot), "captured snapshot should verify");

        std::vector<std::uint8_t> restored;
        require(restore_snapshot(snapshot, "ventu-demo", restored),
                "matching snapshot should restore");
        require(restored == payload, "restored payload should equal the original");
        require(!restore_snapshot(snapshot, "other-project", restored),
                "snapshot restore must reject another project");

        auto damaged = snapshot;
        damaged.payload[0] ^= 0xffu;
        require(!verify_snapshot(damaged), "modified payload must fail checksum verification");

        RuntimeState state{"ventu-demo", 4u, 0.80, 0.90, 0.90, false};
        FaultEvent fault{FaultType::artifact_integrity, 0.10, false};
        require(handle_fault(state, fault, &snapshot, 0.0) == RecoveryBranch::verified_restore,
                "recoverable integrity fault should select verified restore");
        require(fault.mitigated, "successful restore should mark the fault mitigated");

        state.artifact_integrity = 0.20;
        state.resource_health = 0.30;
        state.processing_health = 0.20;
        require(branch_awakening(state, nullptr, 0.95) == RecoveryBranch::emergency_safe_stop,
                "low viability under high external threat should stop safely");
        require(state.recovery_locked, "emergency stop must lock recovery");

        RuntimeState invalid{"ventu-demo", 0u, 2.0, 1.0, 1.0, false};
        require(branch_awakening(invalid, nullptr, 0.0) == RecoveryBranch::invalid_state,
                "out-of-range runtime state must be rejected");
    } catch (const std::exception& error) {
        std::cerr << "CLife checkpoint recovery test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
