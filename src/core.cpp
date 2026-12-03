#include "hexlens/core.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace hexlens {

namespace {

template <typename T>
T readScalar(const std::vector<uint8_t>& d, size_t off, bool bigEndian) {
    uint64_t raw = 0;
    if (bigEndian) {
        for (size_t i = 0; i < sizeof(T); ++i) raw = (raw << 8) | d[off + i];
    } else {
        for (size_t i = 0; i < sizeof(T); ++i) raw |= static_cast<uint64_t>(d[off + i]) << (8 * i);
    }
    T val{};
    std::memcpy(&val, &raw, sizeof(T));
    return val;
}

std::string trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

bool parseJsonLine(const std::string& line, Annotation& out) {
    auto findNum = [&](const std::string& key, size_t& val) -> bool {
        auto pos = line.find("\"" + key + "\":");
        if (pos == std::string::npos) return false;
        pos += key.size() + 3;
        while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) ++pos;
        size_t end = pos;
        while (end < line.size() && std::isdigit(static_cast<unsigned char>(line[end]))) ++end;
        if (end == pos) return false;
        val = std::stoull(line.substr(pos, end - pos));
        return true;
    };
    if (!findNum("offset", out.offset) || !findNum("length", out.length)) return false;

    auto lpos = line.find("\"label\":");
    if (lpos == std::string::npos) return false;
    auto q1 = line.find('"', lpos + 8);
    if (q1 == std::string::npos) return false;
    std::string raw;
    for (size_t i = q1 + 1; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            raw += line[i];
            raw += line[++i];
        } else if (line[i] == '"') {
            break;
        } else {
            raw += line[i];
        }
    }
    out.label = unescapeJson(raw);
    return true;
}

}  // namespace

std::vector<uint8_t> readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open file: " + path);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),
                                std::istreambuf_iterator<char>());
}

std::string sidecarPathFor(const std::string& filePath) {
    return filePath + ".annotations.jsonl";
}

std::string escapeJson(const std::string& s) {
    std::ostringstream oss;
    for (unsigned char c : s) {
        switch (c) {
            case '"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (c < 0x20) {
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c) << std::dec;
                } else {
                    oss << static_cast<char>(c);
                }
        }
    }
    return oss.str();
}

std::string unescapeJson(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char next = s[++i];
            switch (next) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                default: out += next; break;
            }
        } else {
            out += s[i];
        }
    }
    return out;
}

std::vector<Annotation> loadAnnotations(const std::string& sidecarPath) {
    std::vector<Annotation> list;
    std::ifstream in(sidecarPath);
    if (!in) return list;
    std::string line;
    while (std::getline(in, line)) {
        Annotation ann;
        if (parseJsonLine(line, ann)) list.push_back(std::move(ann));
    }
    return list;
}

void saveAnnotations(const std::string& sidecarPath, const std::vector<Annotation>& annotations) {
    std::ofstream out(sidecarPath, std::ios::trunc);
    if (!out) throw std::runtime_error("cannot write annotation file: " + sidecarPath);
    for (const auto& a : annotations) {
        out << "{\"offset\":" << a.offset << ",\"length\":" << a.length
            << ",\"label\":\"" << escapeJson(a.label) << "\"}\n";
    }
    if (!out.good()) throw std::runtime_error("failed writing annotation file: " + sidecarPath);
}

void appendAnnotation(const std::string& sidecarPath, const Annotation& ann) {
    std::ofstream out(sidecarPath, std::ios::app);
    if (!out) throw std::runtime_error("cannot write annotation file: " + sidecarPath);
    out << "{\"offset\":" << ann.offset << ",\"length\":" << ann.length
        << ",\"label\":\"" << escapeJson(ann.label) << "\"}\n";
    if (!out.good()) throw std::runtime_error("failed writing annotation file: " + sidecarPath);
}

std::string formatHexDump(const std::vector<uint8_t>& data, size_t start, size_t length) {
    if (start >= data.size() || length == 0) return "";
    size_t avail = data.size() - start;
    size_t end = start + std::min(avail, length);
    std::ostringstream oss;
    for (size_t row = start; row < end; row += 16) {
        oss << std::hex << std::setw(8) << std::setfill('0') << row << "  ";
        size_t rowEnd = std::min(end, row + 16);
        for (size_t i = row; i < row + 16; ++i) {
            if (i < rowEnd)
                oss << std::setw(2) << std::setfill('0') << static_cast<int>(data[i]) << ' ';
            else
                oss << "   ";
            if (i - row == 7) oss << ' ';
        }
        oss << " |";
        for (size_t i = row; i < rowEnd; ++i) {
            unsigned char c = data[i];
            oss << (std::isprint(c) ? static_cast<char>(c) : '.');
        }
        oss << "|\n";
    }
    return oss.str();
}

DiffResult diffBuffers(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    DiffResult res;
    res.sizeA = a.size();
    res.sizeB = b.size();
    size_t minLen = std::min(a.size(), b.size());
    for (size_t i = 0; i < minLen; ++i) {
        if (a[i] != b[i]) res.diffs.push_back({i, a[i], b[i]});
    }
    return res;
}

std::vector<size_t> searchPattern(const std::vector<uint8_t>& data, const std::vector<uint8_t>& pattern) {
    std::vector<size_t> hits;
    if (pattern.empty() || pattern.size() > data.size()) return hits;
    auto it = data.begin();
    while (true) {
        it = std::search(it, data.end(), pattern.begin(), pattern.end());
        if (it == data.end()) break;
        hits.push_back(static_cast<size_t>(std::distance(data.begin(), it)));
        ++it;
    }
    return hits;
}

std::vector<uint8_t> parseHexPattern(const std::string& hexStr) {
    std::vector<uint8_t> out;
    std::string cleaned;
    for (char c : hexStr) {
        if (!std::isspace(static_cast<unsigned char>(c))) cleaned += c;
    }
    if (cleaned.size() % 2 != 0) throw std::runtime_error("hex pattern must have an even number of hex digits");
    for (size_t i = 0; i < cleaned.size(); i += 2) {
        out.push_back(static_cast<uint8_t>(std::stoul(cleaned.substr(i, 2), nullptr, 16)));
    }
    return out;
}

std::vector<StructField> parseStructSpec(const std::string& spec) {
    std::vector<StructField> fields;
    std::istringstream iss(spec);
    std::string item;
    while (std::getline(iss, item, ';')) {
        item = trim(item);
        if (item.empty()) continue;
        std::istringstream fss(item);
        std::string typeTok, nameTok;
        if (!(fss >> typeTok >> nameTok))
            throw std::runtime_error("invalid struct field (expected 'type name'): " + item);
        StructField sf;
        sf.type = typeTok;
        sf.name = nameTok;
        auto lb = nameTok.find('[');
        auto rb = nameTok.find(']');
        if (lb != std::string::npos && rb != std::string::npos && rb > lb) {
            sf.name = nameTok.substr(0, lb);
            sf.arrayLen = std::stoull(nameTok.substr(lb + 1, rb - lb - 1));
        }
        fields.push_back(std::move(sf));
    }
    return fields;
}

std::vector<StructField> getPresetStruct(const std::string& presetName) {
    if (presetName == "elf64_ehdr") {
        return parseStructSpec(
            "char magic[4]; uint8 class; uint8 data; uint8 version; uint8 osabi; "
            "uint8 pad[8]; uint16 type; uint16 machine; uint32 e_version; "
            "uint64 entry; uint64 phoff; uint64 shoff");
    }
    if (presetName == "pe_dos_hdr") {
        return parseStructSpec(
            "char magic[2]; uint16 cblp; uint16 cp; uint16 crlc; uint16 cparhdr");
    }
    if (presetName == "ipv4_hdr") {
        return parseStructSpec(
            "uint8 ver_ihl; uint8 tos; uint16 total_len; uint16 id; uint16 flags_frag; "
            "uint8 ttl; uint8 proto; uint16 checksum; uint32 src_ip; uint32 dst_ip");
    }
    if (presetName == "pcap_hdr") {
        return parseStructSpec(
            "uint32 magic; uint16 ver_major; uint16 ver_minor; int32 thiszone; "
            "uint32 sigfigs; uint32 snaplen; uint32 network");
    }
    throw std::runtime_error("unknown struct preset: " + presetName +
                             " (available: elf64_ehdr, pe_dos_hdr, ipv4_hdr, pcap_hdr)");
}

std::vector<DecodedField> applyStructOverlay(const std::vector<uint8_t>& data,
                                             size_t baseOffset,
                                             const std::vector<StructField>& fields,
                                             bool bigEndian) {
    std::vector<DecodedField> out;
    size_t cursor = baseOffset;
    for (const auto& f : fields) {
        DecodedField df;
        df.name = f.name;
        df.type = f.type + (f.arrayLen > 1 ? "[" + std::to_string(f.arrayLen) + "]" : "");
        df.offset = cursor;

        auto need = [&](size_t bytes) -> bool {
            if (cursor > data.size() || bytes > data.size() - cursor) {
                df.size = 0;
                df.value = "<out of bounds>";
                return false;
            }
            df.size = bytes;
            return true;
        };

        std::ostringstream val;
        if (f.type == "char") {
            if (need(f.arrayLen)) {
                val << "\"";
                for (size_t i = 0; i < f.arrayLen; ++i) {
                    unsigned char c = data[cursor + i];
                    if (std::isprint(c)) val << static_cast<char>(c);
                    else val << "\\x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c) << std::dec;
                }
                val << "\"";
                cursor += f.arrayLen;
            }
        } else if (f.type == "uint8") {
            if (need(f.arrayLen)) {
                if (f.arrayLen == 1) {
                    val << static_cast<unsigned>(data[cursor]) << " (0x" << std::hex << std::setw(2)
                        << std::setfill('0') << static_cast<unsigned>(data[cursor]) << std::dec << ")";
                } else {
                    for (size_t i = 0; i < f.arrayLen; ++i) {
                        if (i) val << ' ';
                        val << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned>(data[cursor + i]);
                    }
                }
                cursor += f.arrayLen;
            }
        } else if (f.type == "int8") {
            if (need(1)) { val << static_cast<int>(static_cast<int8_t>(data[cursor])); cursor += 1; }
        } else if (f.type == "uint16") {
            if (need(2)) {
                auto v = readScalar<uint16_t>(data, cursor, bigEndian);
                val << v << " (0x" << std::hex << v << std::dec << ")";
                cursor += 2;
            }
        } else if (f.type == "int16") {
            if (need(2)) { val << readScalar<int16_t>(data, cursor, bigEndian); cursor += 2; }
        } else if (f.type == "uint32") {
            if (need(4)) {
                auto v = readScalar<uint32_t>(data, cursor, bigEndian);
                val << v << " (0x" << std::hex << v << std::dec << ")";
                cursor += 4;
            }
        } else if (f.type == "int32") {
            if (need(4)) { val << readScalar<int32_t>(data, cursor, bigEndian); cursor += 4; }
        } else if (f.type == "uint64") {
            if (need(8)) {
                auto v = readScalar<uint64_t>(data, cursor, bigEndian);
                val << v << " (0x" << std::hex << v << std::dec << ")";
                cursor += 8;
            }
        } else if (f.type == "int64") {
            if (need(8)) { val << readScalar<int64_t>(data, cursor, bigEndian); cursor += 8; }
        } else if (f.type == "float") {
            if (need(4)) { val << readScalar<float>(data, cursor, bigEndian); cursor += 4; }
        } else if (f.type == "double") {
            if (need(8)) { val << readScalar<double>(data, cursor, bigEndian); cursor += 8; }
        } else {
            throw std::runtime_error("unsupported struct field type: " + f.type);
        }

        if (df.value.empty()) df.value = val.str();
        out.push_back(std::move(df));
    }
    return out;
}

}  // namespace hexlens
