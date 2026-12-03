#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hexlens {

struct Annotation {
    size_t offset = 0;
    size_t length = 0;
    std::string label;
};

struct DiffEntry {
    size_t offset = 0;
    uint8_t byteA = 0;
    uint8_t byteB = 0;
};

struct DiffResult {
    std::vector<DiffEntry> diffs;
    size_t sizeA = 0;
    size_t sizeB = 0;
    bool identical() const { return diffs.empty() && sizeA == sizeB; }
};

struct StructField {
    std::string type;  // uint8, uint16, uint32, uint64, int8, int16, int32, int64, float, double, char[N]
    std::string name;
    size_t arrayLen = 1;
};

struct DecodedField {
    std::string name;
    std::string type;
    size_t offset = 0;
    size_t size = 0;
    std::string value;
};

std::vector<uint8_t> readFile(const std::string& path);
std::string sidecarPathFor(const std::string& filePath);
std::string escapeJson(const std::string& s);
std::string unescapeJson(const std::string& s);

std::vector<Annotation> loadAnnotations(const std::string& sidecarPath);
void saveAnnotations(const std::string& sidecarPath, const std::vector<Annotation>& annotations);
void appendAnnotation(const std::string& sidecarPath, const Annotation& ann);

std::string formatHexDump(const std::vector<uint8_t>& data, size_t start, size_t length);
DiffResult diffBuffers(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b);

std::vector<size_t> searchPattern(const std::vector<uint8_t>& data, const std::vector<uint8_t>& pattern);
std::vector<uint8_t> parseHexPattern(const std::string& hexStr);

std::vector<StructField> parseStructSpec(const std::string& spec);
std::vector<StructField> getPresetStruct(const std::string& presetName);
std::vector<DecodedField> applyStructOverlay(const std::vector<uint8_t>& data,
                                             size_t baseOffset,
                                             const std::vector<StructField>& fields,
                                             bool bigEndian = false);

}  // namespace hexlens
