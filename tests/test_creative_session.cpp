#include "creative_session.hpp"

#include <cstdlib>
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
    return 0;
}
