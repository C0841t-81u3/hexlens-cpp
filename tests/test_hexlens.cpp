#include "hexlens/core.hpp"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <vector>

int main() {
    // Test JSON escaping round-trip
    std::string sidecar = "/tmp/hexlens_test.annotations.jsonl";
    std::remove(sidecar.c_str());
    hexlens::appendAnnotation(sidecar, {16, 4, "magic \"ELF\" \\ test"});
    auto anns = hexlens::loadAnnotations(sidecar);
    assert(anns.size() == 1);
    assert(anns[0].offset == 16 && anns[0].length == 4);
    assert(anns[0].label == "magic \"ELF\" \\ test");
    std::remove(sidecar.c_str());

    // Test diff
    std::vector<uint8_t> a = {0x7f, 'E', 'L', 'F', 2};
    std::vector<uint8_t> b = {0x7f, 'E', 'L', 'F', 1};
    auto diff = hexlens::diffBuffers(a, b);
    assert(!diff.identical());
    assert(diff.diffs.size() == 1 && diff.diffs[0].offset == 4);

    // Test pattern search
    auto pat = hexlens::parseHexPattern("45 4c 46");
    auto hits = hexlens::searchPattern(a, pat);
    assert(hits.size() == 1 && hits[0] == 1);

    // Test struct overlay
    auto fields = hexlens::parseStructSpec("char magic[4]; uint8 cls");
    auto decoded = hexlens::applyStructOverlay(a, 0, fields, false);
    assert(decoded.size() == 2);
    assert(decoded[1].value.find("2") != std::string::npos);

    std::cout << "hexlens_tests: ALL PASSED\n";
    return 0;
}
