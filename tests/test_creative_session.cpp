#include "creative_session.hpp"
#include "creative_session_store.hpp"

#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <limits>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::session::CreativeSession sample() {
    ventu::session::CreativeSession session;
    session.sessionId = "session-001";
    session.seed = 2500u;
    session.presetId = "east-coast-93";
    session.presetVersion = "1.0.0";
    session.sampleRate = 44100u;
    session.bpm = 93u;
    session.bars = 4u;
    session.variations = 8u;
    session.swingPercent = 58u;
    return session;
}
}

int main() {
    std::string error;
    auto session = sample();
    require(ventu::session::validate(session, error), "default session must validate");
    require(ventu::session::registerSource(session,
        {"sample-one", std::string(64, 'a'), "user-owned"}, error),
        "source with explicit hash and license must register");
    require(!ventu::session::registerSource(session,
        {"sample-one", std::string(64, 'b'), "user-owned"}, error),
        "duplicate source IDs must be rejected");
    require(ventu::session::appendEvent(session, "parameter.change", "bpm", "93", error),
        "session event must append");
    require(ventu::session::appendEvent(session, "render.request", "variation.1", "seed=2500", error),
        "second event must append");
    const auto first = ventu::session::canonicalJson(session, error);
    require(!first.empty() && error.empty(), "valid session must serialize");
    require(first == ventu::session::canonicalJson(session, error),
        "canonical session encoding must be deterministic");
    require(first.find("ventusample.creative-session.v1") != std::string::npos,
        "schema identity must be explicit");
    require(first.find(std::string(64, 'a')) != std::string::npos,
        "source digest must remain in session evidence");

    ventu::session::CreativeSession restoredSession;
    require(ventu::session::fromCanonicalJson(first, restoredSession, error),
        "valid canonical JSON must restore a CreativeSession");
    require(ventu::session::canonicalJson(restoredSession, error) == first,
        "JSON restoration must preserve every session field and event in canonical form");

    const std::string indented = "{ \n" + first.substr(1);
    ventu::session::CreativeSession indentedSession;
    require(ventu::session::fromCanonicalJson(indented, indentedSession, error),
        "JSON restoration must tolerate insignificant whitespace");

    const std::string restoredBeforeFailure =
        ventu::session::canonicalJson(restoredSession, error);
    std::string duplicateKey = first;
    duplicateKey.insert(1u, "\"schema\":\"ventusample.creative-session.v1\",");
    require(!ventu::session::fromCanonicalJson(duplicateKey, restoredSession, error),
        "duplicate JSON keys must be rejected");
    require(ventu::session::canonicalJson(restoredSession, error) == restoredBeforeFailure,
        "failed JSON restoration must not partially mutate the destination session");

    std::string wrongVersion = first;
    const auto versionAt = wrongVersion.find("\"version\":1");
    require(versionAt != std::string::npos, "canonical version field must exist");
    wrongVersion.replace(versionAt, std::string("\"version\":1").size(), "\"version\":2");
    require(!ventu::session::fromCanonicalJson(wrongVersion, restoredSession, error),
        "unsupported CreativeSession versions must be rejected");

    std::string badSequence = first;
    const auto sequenceAt = badSequence.find("\"sequence\":1");
    require(sequenceAt != std::string::npos, "serialized event sequence must exist");
    badSequence.replace(sequenceAt, std::string("\"sequence\":1").size(), "\"sequence\":2");
    require(!ventu::session::fromCanonicalJson(badSequence, restoredSession, error),
        "non-contiguous event sequences must be rejected during restoration");
    require(!ventu::session::fromCanonicalJson(first + " trailing", restoredSession, error),
        "trailing data after a JSON document must be rejected");

    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::temp_directory_path();
    const auto sessionPath = directory /
        ("ventusample-creative-session-" + std::to_string(nonce) + ".json");
    const auto oversizedPath = directory /
        ("ventusample-creative-session-oversized-" + std::to_string(nonce) + ".json");
    require(ventu::session::saveToFile(sessionPath, session, error),
        "session file store must atomically save a valid session");
    ventu::session::CreativeSession fileSession;
    require(ventu::session::loadFromFile(sessionPath, fileSession, error),
        "session file store must restore a saved session");
    require(ventu::session::canonicalJson(fileSession, error) == first,
        "file round-trip must preserve the canonical session exactly");

    auto replacementSession = session;
    replacementSession.seed += 1u;
    require(ventu::session::saveToFile(sessionPath, replacementSession, error),
        "session file store must atomically replace an existing session");
    require(ventu::session::loadFromFile(sessionPath, fileSession, error) &&
            fileSession.seed == replacementSession.seed,
        "atomic replacement must expose the complete newest session");

    {
        std::ofstream oversized(oversizedPath, std::ios::binary | std::ios::trunc);
        oversized.seekp(static_cast<std::streamoff>(ventu::session::MaxSessionFileBytes));
        oversized.put('x');
    }
    require(!ventu::session::loadFromFile(oversizedPath, fileSession, error),
        "session file store must reject files larger than its configured bound");
    std::error_code ignored;
    std::filesystem::remove(sessionPath, ignored);
    std::filesystem::remove(oversizedPath, ignored);

    auto invalid = sample();
    invalid.bpm = 250u;
    require(!ventu::session::validate(invalid, error), "out-of-range BPM must fail");
    invalid = sample();
    require(!ventu::session::registerSource(invalid,
        {"bad", "not-a-digest", "unknown"}, error), "invalid source digest must fail");
    invalid = sample();
    require(!ventu::session::appendEvent(invalid, "bad kind", "target", "x", error),
        "unbounded event identifiers must fail");
    require(!ventu::session::appendEvent(invalid, "parameter.change", "bpm", "bad\nvalue", error),
        "control characters must fail");
    std::cout << "VentuSample creative session tests passed.\n";
    auto timelineBase = sample();
    require(ventu::session::appendEvent(timelineBase, "parameter.change", "bpm", "93", error),
        "timeline base event must append");
    ventu::session::TimelineBranch branch;
    branch.branchId = "branch-100-bpm";
    branch.sessionId = timelineBase.sessionId;
    branch.baseEventCount = timelineBase.events.size();
    branch.edits.push_back({"bpm", "93", "100"});
    require(ventu::session::validateBranch(branch, error), "valid creative branch must validate");

    ventu::session::MergePreview merge;
    require(ventu::session::previewMerge(branch, timelineBase, merge, error),
        "clean branch merge preview must be computed");
    require(merge.state == ventu::session::MergeState::Ready &&
            merge.stagedEvents.size() == 1u && merge.stagedEvents[0].value == "100",
        "non-conflicting branch must produce a staged merge event");
    require(timelineBase.events.size() == 1u && timelineBase.events[0].value == "93",
        "merge preview must not mutate the source session");

    auto concurrentlyEdited = timelineBase;
    require(ventu::session::appendEvent(concurrentlyEdited, "parameter.change", "bpm", "105", error),
        "concurrent edit must append");
    require(ventu::session::previewMerge(branch, concurrentlyEdited, merge, error),
        "conflicting branch merge preview must be computed");
    require(merge.state == ventu::session::MergeState::Conflict &&
            merge.stagedEvents.empty() && !merge.conflicts.empty(),
        "concurrent target edit must be surfaced instead of overwritten");

    auto alreadyApplied = timelineBase;
    require(ventu::session::appendEvent(alreadyApplied, "parameter.change", "bpm", "100", error),
        "already-applied branch value must append");
    require(ventu::session::previewMerge(branch, alreadyApplied, merge, error),
        "idempotent merge preview must be computed");
    require(merge.state == ventu::session::MergeState::NoChanges,
        "branch already present in current history must be a no-op");

    branch.edits.push_back({"bpm", "100", "110"});
    require(!ventu::session::validateBranch(branch, error),
        "duplicate target edits in one branch must fail");

    return 0;
}
