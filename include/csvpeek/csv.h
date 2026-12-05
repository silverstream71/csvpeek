#pragma once
#include <string>
#include <vector>
#include <istream>
#include <ostream>

namespace csvpeek {

struct Table {
    std::vector<std::string> headers;
    std::vector<std::vector<std::string>> rows;
};

Table parse(std::istream& in, char delim = ',');
void write(const Table& t, std::ostream& out, char delim = ',');
std::string toJson(const Table& t);

bool isNumber(const std::string& s);
double toNumber(const std::string& s);

int columnIndex(const Table& t, const std::string& spec);

} // namespace csvpeek
