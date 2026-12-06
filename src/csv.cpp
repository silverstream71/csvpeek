#include "csvpeek/csv.h"
#include <cctype>
#include <cstdio>
#include <sstream>

namespace csvpeek {

static void normalize(Table& t) {
    for (auto& r : t.rows) {
        if (r.size() < t.headers.size()) r.resize(t.headers.size());
        else if (r.size() > t.headers.size()) r.resize(t.headers.size());
    }
}

Table parse(std::istream& in, char delim) {
    Table t;
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::vector<std::vector<std::string>> records;
    std::vector<std::string> record;
    std::string field;
    bool inQuotes = false;
    bool fieldHasContent = false;
    for (size_t i = 0; i < data.size(); ++i) {
        char c = data[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < data.size() && data[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += c;
            }
        } else {
            if (c == '"') {
                inQuotes = true;
                fieldHasContent = true;
            } else if (c == delim) {
                record.push_back(field);
                field.clear();
                fieldHasContent = false;
            } else if (c == '\n') {
                if (!(record.empty() && field.empty() && !fieldHasContent)) {
                    record.push_back(field);
                    records.push_back(record);
                }
                record.clear();
                field.clear();
                fieldHasContent = false;
            } else if (c == '\r') {
                if (i + 1 < data.size() && data[i + 1] == '\n') {
                    // Skip the CR in a CRLF sequence; LF ends the record.
                } else {
                    if (!(record.empty() && field.empty() && !fieldHasContent)) {
                        record.push_back(field);
                        records.push_back(record);
                    }
                    record.clear();
                    field.clear();
                    fieldHasContent = false;
                }
            } else {
                field += c;
                fieldHasContent = true;
            }
        }
    }
    if (!(record.empty() && field.empty() && !fieldHasContent)) {
        record.push_back(field);
        records.push_back(record);
    }
    if (records.empty()) return t;
    t.headers = records[0];
    for (size_t i = 1; i < records.size(); ++i) t.rows.push_back(records[i]);
    normalize(t);
    return t;
}

void write(const Table& t, std::ostream& out, char delim) {
    auto writeField = [&](const std::string& f) {
        bool needQuote = f.find(delim) != std::string::npos ||
                         f.find('"') != std::string::npos ||
                         f.find('\n') != std::string::npos ||
                         f.find('\r') != std::string::npos;
        if (needQuote) {
            out << '"';
            for (char c : f) {
                if (c == '"') out << "\"\"";
                else out << c;
            }
            out << '"';
        } else {
            out << f;
        }
    };
    for (size_t i = 0; i < t.headers.size(); ++i) {
        if (i) out << delim;
        writeField(t.headers[i]);
    }
    out << '\n';
    for (const auto& r : t.rows) {
        for (size_t i = 0; i < t.headers.size(); ++i) {
            if (i) out << delim;
            writeField(i < r.size() ? r[i] : std::string());
        }
        out << '\n';
    }
}

static std::string jsonEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if ((unsigned char)c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

std::string toJson(const Table& t) {
    std::ostringstream ss;
    ss << "[\n";
    for (size_t r = 0; r < t.rows.size(); ++r) {
        ss << "  {";
        for (size_t c = 0; c < t.headers.size(); ++c) {
            if (c) ss << ", ";
            std::string val = (c < t.rows[r].size()) ? t.rows[r][c] : std::string();
            ss << "\"" << jsonEscape(t.headers[c]) << "\": \"" << jsonEscape(val) << "\"";
        }
        ss << "}";
        if (r + 1 < t.rows.size()) ss << ",";
        ss << "\n";
    }
    ss << "]\n";
    return ss.str();
}

bool isNumber(const std::string& s) {
    if (s.empty()) return false;
    size_t i = 0;
    if (s[0] == '-' || s[0] == '+') i = 1;
    bool dot = false, digit = false;
    for (; i < s.size(); ++i) {
        if (s[i] == '.') {
            if (dot) return false;
            dot = true;
        } else if (std::isdigit((unsigned char)s[i])) {
            digit = true;
        } else {
            return false;
        }
    }
    return digit;
}

double toNumber(const std::string& s) {
    return std::stod(s);
}

int columnIndex(const Table& t, const std::string& spec) {
    try {
        size_t pos = 0;
        int idx = std::stoi(spec, &pos);
        if (pos == spec.size()) {
            if (idx >= 0 && idx < (int)t.headers.size()) return idx;
            return -1;
        }
    } catch (...) {}
    for (size_t i = 0; i < t.headers.size(); ++i) {
        if (t.headers[i] == spec) return (int)i;
    }
    return -1;
}

} // namespace csvpeek
