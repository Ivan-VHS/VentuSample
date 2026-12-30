#include "audio_script.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#ifndef VENTUSAMPLE_VAS_EXAMPLE_PATH
#error "VENTUSAMPLE_VAS_EXAMPLE_PATH must point to a checked-in .vas fixture"
#endif

int main() {
    std::ifstream input(VENTUSAMPLE_VAS_EXAMPLE_PATH, std::ios::binary);
    if (!input) {
        std::cerr << "cannot open VAS fixture\n";
        return 2;
    }
    const std::string source(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>());

    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    if (!ventu::compileAudioScript(source, program, diagnostic)) {
        std::cerr << diagnostic.code << ": " << diagnostic.message
                  << " at " << diagnostic.line << ":" << diagnostic.column << "\n";
        return 3;
    }
    if (program.name != "East Coast sample bus / 93 BPM" ||
        program.chain.size() != 3u) {
        std::cerr << "compiled fixture does not match its expected chain shape\n";
        return 4;
    }
    return 0;
}
