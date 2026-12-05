#include "csvpeek/csv.h"
#include <cassert>
#include <iostream>
#include <sstream>

using namespace csvpeek;

int main() {
    {
        std::istringstream in("a,b,c\n1,2,3\n4,5,6\n");
        Table t = parse(in);
        assert(t.headers.size() == 3);
        assert(t.headers[0] == "a");
        assert(t.rows.size() == 2);
        assert(t.rows[1][2] == "6");
    }
    {
        std::istringstream in("a,b\n\"x,y\",z\n");
        Table t = parse(in);
        assert(t.rows[0][0] == "x,y");
        assert(t.rows[0][1] == "z");
    }
    {
        std::istringstream in("a\n\"a\"\"b\"\n");
        Table t = parse(in);
        assert(t.rows[0][0] == "a\"b");
    }
    {
        std::istringstream in("h1,h2\nv1,v2\n");
        Table t = parse(in);
        std::ostringstream out;
        write(t, out);
        assert(out.str() == "h1,h2\nv1,v2\n");
    }
    assert(isNumber("42") && isNumber("-3.14") && isNumber("+1.5") && !isNumber("abc") && !isNumber("") && !isNumber("1.2.3"));
    {
        std::istringstream in("name,age\nAlice,30\n");
        Table t = parse(in);
        assert(columnIndex(t, "age") == 1);
        assert(columnIndex(t, "1") == 1);
        assert(columnIndex(t, "nope") == -1);
    }
    {
        std::istringstream in("a,b\n1,2\n");
        Table t = parse(in);
        std::string j = toJson(t);
        assert(j.find("\"a\": \"1\"") != std::string::npos);
    }
    {
        // empty file
        std::istringstream in("");
        Table t = parse(in);
        assert(t.headers.empty() && t.rows.empty());
    }
    std::cout << "all tests passed\n";
    return 0;
}
