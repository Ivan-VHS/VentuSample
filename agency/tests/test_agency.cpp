#include "ventu/agency.hpp"

#include <cassert>
#include <iostream>

using namespace ventu::agency;

int main() {
    Session session({{"bpm", "93"}, {"swing", "58"}});
    const auto first = session.apply({{"swing", "62"}}, {}, "producer", "change pocket", 10, 0);
    const auto draft = session.preview({{"bpm", "88"}});
    assert(session.state().at("bpm") == "93");
    session.accept_preview(draft, "producer", "try alternate tempo", 20);
    session.undo_to(first, "producer", 30);
    assert(session.state().at("bpm") == "93");
    assert(session.state().at("swing") == "62");
    assert(session.export_open().find("ventusample.session.v1") != std::string::npos);

    ActionRegistry actions;
    actions.add("gain", Action{{"level"}, {"result"}, "session.edit", false,
        [](const Values& values) { return Values{{"result", values.at("level") + "dB"}}; }});
    actions.add("print", Action{{"result"}, {"receipt"}, "file.export", true,
        [](const Values& values) { return Values{{"receipt", values.at("result")}}; }});
    auto result = actions.run_chain({"gain"}, {{"level", "3"}}, {"session.edit"});
    assert(result.at("result") == "3dB");
    const auto proposal = actions.propose("print", {{"result", "3dB"}}, "Print final mix");
    bool blocked = false;
    try { (void)actions.confirm(proposal, false, {"file.export"}); }
    catch (const std::runtime_error&) { blocked = true; }
    assert(blocked);
    assert(actions.confirm(proposal, true, {"file.export"}).at("receipt") == "3dB");

    const auto ui = adapt(Context{true, true, true, true});
    assert(ui.target_px >= 56 && ui.voice_primary && ui.captions);
    AttentionBudget attention;
    assert(attention.admit("day-1", 1, false));
    assert(!attention.admit("day-1", 1, false));
    assert(attention.admit("day-1", 1, true));

    PrivacyLedger privacy;
    privacy.record({"session-1", "source-sample", "tempo-detection", "local", 1});
    assert(privacy.inspect("session-1").size() == 1);
    privacy.forget("session-1");
    assert(privacy.inspect("session-1").empty());

    ScopedMemory memory;
    memory.put("tempo", "93", "session", "arranger", 100);
    assert(memory.get("tempo", "session", "arranger", 50).value() == "93");
    assert(!memory.get("tempo", "session", "other", 50));
    validate_extension({"session.read", "session.preview"}, {"audio.read"}, {"audio.read"});
    std::cout << "ventusample agency: PASS\n";
}
