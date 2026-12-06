#include "csvpeek/csv.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace csvpeek;

static void usage() {
    std::cout << "csvpeek - a small CSV toolkit\n"
              << "Usage:\n"
              << "  csvpeek view FILE [--delim C]\n"
              << "  csvpeek columns FILE [--delim C]\n"
              << "  csvpeek select FILE -c COLS [--delim C]\n"
              << "  csvpeek filter FILE -c COL OP VALUE [--delim C]\n"
              << "  csvpeek sort FILE -c COL [--desc] [--numeric] [--delim C]\n"
              << "  csvpeek stats FILE -c COL [--delim C]\n"
              << "  csvpeek tojson FILE [--delim C]\n"
              << "OP: eq ne contains gt lt gte lte\n";
}

static Table loadTable(const std::string& path, char delim) {
    std::ifstream f(path);
    if (!f) { std::cerr << "cannot open: " << path << "\n"; std::exit(2); }
    return parse(f, delim);
}

static char parseDelimArg(int argc, char** argv, int& i) {
    char d = ',';
    if (i + 1 < argc) {
        std::string v = argv[++i];
        if (v == "\\t") d = '\t';
        else if (v == "\\n") d = '\n';
        else if (v == "\\r") d = '\r';
        else if (!v.empty()) d = v[0];
    }
    return d;
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    std::string cmd = argv[1];
    if (cmd == "--help" || cmd == "-h") { usage(); return 0; }

    if (cmd == "view") {
        if (argc < 3) { usage(); return 1; }
        std::string path = argv[2];
        char delim = ',';
        int i = 3;
        while (i < argc) {
            if (std::string(argv[i]) == "--delim") delim = parseDelimArg(argc, argv, i);
            ++i;
        }
        Table t = loadTable(path, delim);
        std::vector<size_t> widths(t.headers.size(), 0);
        for (size_t c = 0; c < t.headers.size(); ++c) widths[c] = t.headers[c].size();
        for (const auto& r : t.rows)
            for (size_t c = 0; c < t.headers.size() && c < r.size(); ++c)
                widths[c] = std::max(widths[c], r[c].size());
        auto printRow = [&](const std::vector<std::string>& r) {
            for (size_t c = 0; c < t.headers.size(); ++c) {
                std::string v = (c < r.size()) ? r[c] : std::string();
                std::cout << v;
                if (c + 1 < t.headers.size()) std::cout << std::string(widths[c] - v.size() + 2, ' ');
            }
            std::cout << "\n";
        };
        printRow(t.headers);
        for (size_t c = 0; c < t.headers.size(); ++c) {
            std::cout << std::string(widths[c], '-');
            if (c + 1 < t.headers.size()) std::cout << "  ";
        }
        std::cout << "\n";
        for (const auto& r : t.rows) printRow(r);
        return 0;
    }

    if (cmd == "columns") {
        if (argc < 3) { usage(); return 1; }
        char delim = ',';
        int i = 3;
        while (i < argc) {
            if (std::string(argv[i]) == "--delim") delim = parseDelimArg(argc, argv, i);
            ++i;
        }
        Table t = loadTable(argv[2], delim);
        for (size_t c = 0; c < t.headers.size(); ++c)
            std::cout << c << ": " << t.headers[c] << "\n";
        return 0;
    }

    if (cmd == "select") {
        if (argc < 3) { usage(); return 1; }
        std::string path = argv[2];
        char delim = ',';
        std::string cols;
        int i = 3;
        while (i < argc) {
            std::string a = argv[i];
            if (a == "-c" || a == "--columns") {
                if (i + 1 < argc) cols = argv[++i];
                else { std::cerr << "missing value for " << a << "\n"; return 1; }
            } else if (a == "--delim") delim = parseDelimArg(argc, argv, i);
            ++i;
        }
        Table t = loadTable(path, delim);
        std::vector<int> idxs;
        std::stringstream ss(cols);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            int ci = columnIndex(t, tok);
            if (ci < 0) { std::cerr << "unknown column: " << tok << "\n"; return 2; }
            idxs.push_back(ci);
        }
        Table out;
        for (int ci : idxs) out.headers.push_back(t.headers[ci]);
        for (const auto& r : t.rows) {
            std::vector<std::string> nr;
            for (int ci : idxs) nr.push_back(ci < (int)r.size() ? r[ci] : std::string());
            out.rows.push_back(nr);
        }
        write(out, std::cout, delim);
        return 0;
    }

    if (cmd == "filter") {
        if (argc < 3) { usage(); return 1; }
        std::string path = argv[2];
        char delim = ',';
        std::string col, op, val;
        std::vector<std::string> positional;
        int i = 3;
        while (i < argc) {
            std::string a = argv[i];
            if (a == "-c" || a == "--column") {
                if (i + 1 < argc) col = argv[++i];
                else { std::cerr << "missing value for " << a << "\n"; return 1; }
            } else if (a == "-o" || a == "--op") {
                if (i + 1 < argc) op = argv[++i];
                else { std::cerr << "missing value for " << a << "\n"; return 1; }
            } else if (a == "-v" || a == "--value") {
                if (i + 1 < argc) val = argv[++i];
                else { std::cerr << "missing value for " << a << "\n"; return 1; }
            } else if (a == "--delim") delim = parseDelimArg(argc, argv, i);
            else positional.push_back(a);
            ++i;
        }
        if (col.empty() && positional.size() >= 3) {
            col = positional[0];
            op = positional[1];
            val = positional[2];
        } else if (!col.empty() && op.empty() && positional.size() >= 2) {
            op = positional[0];
            val = positional[1];
        } else if (!col.empty() && !op.empty() && val.empty() && positional.size() >= 1) {
            val = positional[0];
        }
        Table t = loadTable(path, delim);
        int ci = columnIndex(t, col);
        if (ci < 0) { std::cerr << "unknown column: " << col << "\n"; return 2; }
        if (op.empty()) { std::cerr << "missing op\n"; usage(); return 1; }
        static const std::vector<std::string> validOps = {
            "eq", "ne", "contains", "gt", "lt", "gte", "lte"
        };
        if (std::find(validOps.begin(), validOps.end(), op) == validOps.end()) {
            std::cerr << "unknown op: " << op << "\n";
            return 2;
        }

        auto match = [&](const std::string& cell) -> bool {
            if (op == "eq") return cell == val;
            if (op == "ne") return cell != val;
            if (op == "contains") return cell.find(val) != std::string::npos;
            bool num = isNumber(cell) && isNumber(val);
            if (op == "gt") return num ? toNumber(cell) > toNumber(val) : cell > val;
            if (op == "lt") return num ? toNumber(cell) < toNumber(val) : cell < val;
            if (op == "gte") return num ? toNumber(cell) >= toNumber(val) : cell >= val;
            if (op == "lte") return num ? toNumber(cell) <= toNumber(val) : cell <= val;
            return false;
        };

        Table out = t;
        out.rows.clear();
        for (const auto& r : t.rows) {
            std::string cell = (ci < (int)r.size()) ? r[ci] : std::string();
            if (match(cell)) out.rows.push_back(r);
        }
        write(out, std::cout, delim);
        return 0;
    }

    if (cmd == "sort") {
        if (argc < 3) { usage(); return 1; }
        std::string path = argv[2];
        char delim = ',';
        std::string col;
        bool desc = false, numeric = false;
        int i = 3;
        while (i < argc) {
            std::string a = argv[i];
            if (a == "-c" || a == "--column") {
                if (i + 1 < argc) col = argv[++i];
                else { std::cerr << "missing value for " << a << "\n"; return 1; }
            } else if (a == "--desc") desc = true;
            else if (a == "--numeric") numeric = true;
            else if (a == "--delim") delim = parseDelimArg(argc, argv, i);
            ++i;
        }
        Table t = loadTable(path, delim);
        int ci = columnIndex(t, col);
        if (ci < 0) { std::cerr << "unknown column: " << col << "\n"; return 2; }
        std::stable_sort(t.rows.begin(), t.rows.end(), [&](const std::vector<std::string>& a, const std::vector<std::string>& b) {
            std::string va = (ci < (int)a.size()) ? a[ci] : std::string();
            std::string vb = (ci < (int)b.size()) ? b[ci] : std::string();
            bool bothNumbers = numeric && isNumber(va) && isNumber(vb);
            bool less = bothNumbers ? toNumber(va) < toNumber(vb) : va < vb;
            if (desc) {
                bool greater = bothNumbers ? toNumber(va) > toNumber(vb) : va > vb;
                return greater;
            }
            return less;
        });
        write(t, std::cout, delim);
        return 0;
    }

    if (cmd == "stats") {
        if (argc < 3) { usage(); return 1; }
        std::string path = argv[2];
        char delim = ',';
        std::string col;
        int i = 3;
        while (i < argc) {
            std::string a = argv[i];
            if (a == "-c" || a == "--column") {
                if (i + 1 < argc) col = argv[++i];
                else { std::cerr << "missing value for " << a << "\n"; return 1; }
            } else if (a == "--delim") delim = parseDelimArg(argc, argv, i);
            ++i;
        }
        Table t = loadTable(path, delim);
        int ci = columnIndex(t, col);
        if (ci < 0) { std::cerr << "unknown column: " << col << "\n"; return 2; }
        int count = 0, numeric = 0;
        double sum = 0, mn = 0, mx = 0;
        bool hasNum = false;
        for (const auto& r : t.rows) {
            std::string cell = (ci < (int)r.size()) ? r[ci] : std::string();
            ++count;
            if (isNumber(cell)) {
                double v = toNumber(cell);
                if (!hasNum) { mn = mx = v; hasNum = true; }
                else { mn = std::min(mn, v); mx = std::max(mx, v); }
                sum += v;
                ++numeric;
            }
        }
        std::cout << "column: " << t.headers[ci] << "\n";
        std::cout << "count: " << count << "\n";
        std::cout << "numeric: " << numeric << "\n";
        if (numeric > 0) {
            std::cout << "min: " << mn << "\n";
            std::cout << "max: " << mx << "\n";
            std::cout << "sum: " << sum << "\n";
            std::cout << "mean: " << (sum / numeric) << "\n";
        }
        std::vector<std::string> uniq;
        for (const auto& r : t.rows) {
            std::string cell = (ci < (int)r.size()) ? r[ci] : std::string();
            if (std::find(uniq.begin(), uniq.end(), cell) == uniq.end()) uniq.push_back(cell);
        }
        std::cout << "distinct: " << uniq.size() << "\n";
        return 0;
    }

    if (cmd == "tojson") {
        if (argc < 3) { usage(); return 1; }
        std::string path = argv[2];
        char delim = ',';
        int i = 3;
        while (i < argc) {
            if (std::string(argv[i]) == "--delim") delim = parseDelimArg(argc, argv, i);
            ++i;
        }
        Table t = loadTable(path, delim);
        std::cout << toJson(t);
        return 0;
    }

    std::cerr << "unknown command: " << cmd << "\n";
    usage();
    return 1;
}
