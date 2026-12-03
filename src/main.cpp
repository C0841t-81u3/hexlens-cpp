// hexlens-cpp — CLI hex viewer, annotator, struct overlay decoder, and binary differ

#include "hexlens/core.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

size_t argNum(const std::vector<std::string>& args, const std::string& flag, size_t def) {
    auto it = std::find(args.begin(), args.end(), flag);
    if (it != args.end() && (it + 1) != args.end()) return std::stoull(*(it + 1), nullptr, 0);
    return def;
}

std::string argStr(const std::vector<std::string>& args, const std::string& flag, const std::string& def) {
    auto it = std::find(args.begin(), args.end(), flag);
    if (it != args.end() && (it + 1) != args.end()) return *(it + 1);
    return def;
}

bool hasFlag(const std::vector<std::string>& args, const std::string& flag) {
    return std::find(args.begin(), args.end(), flag) != args.end();
}

void printUsage() {
    std::cout <<
        "hexlens-cpp — hex viewer / annotator / struct overlay / differ\n\n"
        "Usage:\n"
        "  hexlens dump <file> [--start N] [--length N]\n"
        "  hexlens annotate <file> --start N --length N --label \"text\"\n"
        "  hexlens annotations <file>\n"
        "  hexlens overlay <file> [--start N] (--preset NAME | --spec \"type name; ...\") [--be]\n"
        "  hexlens search <file> (--hex \"7f 45 4c 46\" | --ascii \"text\")\n"
        "  hexlens diff <fileA> <fileB>\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty() || args[0] == "--help" || args[0] == "-h") {
        printUsage();
        return args.empty() ? 1 : 0;
    }

    try {
        const std::string& cmd = args[0];
        if (cmd == "dump" && args.size() >= 2) {
            auto data = hexlens::readFile(args[1]);
            size_t start = argNum(args, "--start", 0);
            size_t length = argNum(args, "--length", data.size());
            std::cout << hexlens::formatHexDump(data, start, length);
        } else if (cmd == "annotate" && args.size() >= 2) {
            const std::string& file = args[1];
            size_t start = argNum(args, "--start", 0);
            size_t length = argNum(args, "--length", 0);
            std::string label = argStr(args, "--label", "(unlabeled)");
            std::string sidecar = hexlens::sidecarPathFor(file);
            hexlens::appendAnnotation(sidecar, {start, length, label});
            std::cout << "Saved annotation to " << sidecar << "\n";
        } else if (cmd == "annotations" && args.size() >= 2) {
            std::string sidecar = hexlens::sidecarPathFor(args[1]);
            auto list = hexlens::loadAnnotations(sidecar);
            if (list.empty()) {
                std::cout << "(no annotations in " << sidecar << ")\n";
            } else {
                for (size_t i = 0; i < list.size(); ++i) {
                    std::cout << "[" << i << "] offset=0x" << std::hex << list[i].offset
                              << std::dec << " length=" << list[i].length
                              << " label=\"" << list[i].label << "\"\n";
                }
            }
        } else if (cmd == "overlay" && args.size() >= 2) {
            auto data = hexlens::readFile(args[1]);
            size_t start = argNum(args, "--start", 0);
            bool be = hasFlag(args, "--be");
            std::string preset = argStr(args, "--preset", "");
            std::string spec = argStr(args, "--spec", "");
            std::vector<hexlens::StructField> fields;
            if (!preset.empty()) fields = hexlens::getPresetStruct(preset);
            else if (!spec.empty()) fields = hexlens::parseStructSpec(spec);
            else throw std::runtime_error("overlay requires --preset NAME or --spec \"...\"");

            auto decoded = hexlens::applyStructOverlay(data, start, fields, be);
            std::cout << std::left << std::setw(12) << "OFFSET" << std::setw(14) << "TYPE"
                      << std::setw(16) << "FIELD" << "VALUE\n";
            for (const auto& f : decoded) {
                std::cout << "0x" << std::right << std::hex << std::setw(8) << std::setfill('0') << f.offset
                          << std::dec << std::setfill(' ') << "  "
                          << std::left << std::setw(14) << f.type << std::setw(16) << f.name
                          << f.value << "\n";
            }
        } else if (cmd == "search" && args.size() >= 2) {
            auto data = hexlens::readFile(args[1]);
            std::string hexArg = argStr(args, "--hex", "");
            std::string ascArg = argStr(args, "--ascii", "");
            std::vector<uint8_t> pat;
            if (!hexArg.empty()) pat = hexlens::parseHexPattern(hexArg);
            else if (!ascArg.empty()) pat.assign(ascArg.begin(), ascArg.end());
            else throw std::runtime_error("search requires --hex or --ascii");

            auto hits = hexlens::searchPattern(data, pat);
            for (size_t off : hits) {
                std::cout << "0x" << std::right << std::hex << std::setw(8) << std::setfill('0') << off
                          << std::dec << std::setfill(' ') << " (" << off << ")\n";
            }
            std::cout << hits.size() << " match(es)\n";
        } else if (cmd == "diff" && args.size() >= 3) {
            auto res = hexlens::diffBuffers(hexlens::readFile(args[1]), hexlens::readFile(args[2]));
            for (const auto& d : res.diffs) {
                std::cout << "0x" << std::right << std::hex << std::setw(8) << std::setfill('0') << d.offset
                          << "  A=" << std::setw(2) << static_cast<int>(d.byteA)
                          << "  B=" << std::setw(2) << static_cast<int>(d.byteB)
                          << std::dec << std::setfill(' ') << "\n";
            }
            if (res.sizeA != res.sizeB) {
                std::cout << "(files differ in length: " << res.sizeA << " vs " << res.sizeB << " bytes)\n";
            }
            std::cout << res.diffs.size() << " differing byte(s) in common range\n";
            return res.identical() ? 0 : 1;
        } else {
            printUsage();
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
