// hexlens-cpp — CLI hex viewer / annotator / differ
// GUI frontend (Dear ImGui) is wired up in CMakeLists.txt behind -DBUILD_GUI=ON
// but not yet implemented — this binary is the working CLI core.

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<uint8_t> readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open file: " + path);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),
                                std::istreambuf_iterator<char>());
}

void printHexDump(const std::vector<uint8_t>& data, size_t start, size_t length) {
    size_t end = std::min(data.size(), start + length);
    for (size_t row = start; row < end; row += 16) {
        std::cout << std::hex << std::setw(8) << std::setfill('0') << row << "  ";
        size_t rowEnd = std::min(end, row + 16);
        for (size_t i = row; i < row + 16; ++i) {
            if (i < rowEnd)
                std::cout << std::setw(2) << std::setfill('0') << (int)data[i] << ' ';
            else
                std::cout << "   ";
            if (i - row == 7) std::cout << ' ';
        }
        std::cout << " |";
        for (size_t i = row; i < rowEnd; ++i) {
            char c = (char)data[i];
            std::cout << (std::isprint((unsigned char)c) ? c : '.');
        }
        std::cout << "|\n";
    }
    std::cout << std::dec;
}

struct Annotation {
    size_t offset;
    size_t length;
    std::string label;
};

void appendAnnotation(const std::string& sidecarPath, const Annotation& a) {
    std::ofstream out(sidecarPath, std::ios::app);
    if (!out) throw std::runtime_error("cannot write annotation file: " + sidecarPath);
    out << "{\"offset\":" << a.offset << ",\"length\":" << a.length
        << ",\"label\":\"" << a.label << "\"}\n";
}

void printAnnotations(const std::string& sidecarPath) {
    std::ifstream in(sidecarPath);
    if (!in) {
        std::cout << "(no annotations yet: " << sidecarPath << " not found)\n";
        return;
    }
    std::string line;
    size_t n = 0;
    while (std::getline(in, line)) {
        std::cout << "[" << n++ << "] " << line << "\n";
    }
}

int diffFiles(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    size_t minLen = std::min(a.size(), b.size());
    size_t diffs = 0;
    for (size_t i = 0; i < minLen; ++i) {
        if (a[i] != b[i]) {
            std::cout << "0x" << std::hex << std::setw(8) << std::setfill('0') << i
                       << std::dec << "  A=" << std::hex << std::setw(2) << std::setfill('0')
                       << (int)a[i] << "  B=" << std::setw(2) << std::setfill('0') << (int)b[i]
                       << std::dec << "\n";
            ++diffs;
        }
    }
    if (a.size() != b.size()) {
        std::cout << "(files differ in length: " << a.size() << " vs " << b.size() << " bytes)\n";
    }
    std::cout << diffs << " differing byte(s) in common range\n";
    return diffs == 0 && a.size() == b.size() ? 0 : 1;
}

void printUsage() {
    std::cout <<
        "hexlens-cpp — hex viewer / annotator / differ\n\n"
        "Usage:\n"
        "  hexlens dump <file> [--start N] [--length N]\n"
        "  hexlens annotate <file> --start N --length N --label \"text\"\n"
        "  hexlens annotations <file>\n"
        "  hexlens diff <fileA> <fileB>\n";
}

std::string sidecarFor(const std::string& file) { return file + ".annotations.jsonl"; }

size_t argNum(const std::vector<std::string>& args, const std::string& flag, size_t def) {
    auto it = std::find(args.begin(), args.end(), flag);
    if (it != args.end() && (it + 1) != args.end()) return std::stoul(*(it + 1));
    return def;
}

std::string argStr(const std::vector<std::string>& args, const std::string& flag, const std::string& def) {
    auto it = std::find(args.begin(), args.end(), flag);
    if (it != args.end() && (it + 1) != args.end()) return *(it + 1);
    return def;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) {
        printUsage();
        return 1;
    }

    try {
        const std::string& cmd = args[0];
        if (cmd == "dump" && args.size() >= 2) {
            auto data = readFile(args[1]);
            size_t start = argNum(args, "--start", 0);
            size_t length = argNum(args, "--length", data.size());
            printHexDump(data, start, length);
        } else if (cmd == "annotate" && args.size() >= 2) {
            const std::string& file = args[1];
            size_t start = argNum(args, "--start", 0);
            size_t length = argNum(args, "--length", 0);
            std::string label = argStr(args, "--label", "(unlabeled)");
            appendAnnotation(sidecarFor(file), {start, length, label});
            std::cout << "Saved annotation to " << sidecarFor(file) << "\n";
        } else if (cmd == "annotations" && args.size() >= 2) {
            printAnnotations(sidecarFor(args[1]));
        } else if (cmd == "diff" && args.size() >= 3) {
            return diffFiles(readFile(args[1]), readFile(args[2]));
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
