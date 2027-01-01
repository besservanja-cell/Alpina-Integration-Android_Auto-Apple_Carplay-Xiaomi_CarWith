#ifndef ALPINA_JSON_HPP
#define ALPINA_JSON_HPP

#include <stdint.h>
#include <map>
#include <string>
#include <vector>

namespace alpina {
namespace json {

// Restricted to the JSON types used by the vehicle config and replay v1.
// Parse one small tree at a time (one checkpoint for a large tape).
struct Value {
    enum Kind { Null, Boolean, Unsigned, String, Object, Array };
    typedef std::map<std::string, Value> Fields;
    Kind kind;
    uint64_t number;
    std::string text;
    Fields fields;
    std::vector<Value> items;

    Value() : kind(Null), number(0) {}
    const Value* get(const std::string& key) const;
};

class Reader {
public:
    explicit Reader(const std::string& input) : text_(input), pos_(0), nodes_(0) {}
    bool read(Value& out);
    bool take(char token);
    bool key(std::string& out);
    bool done();

private:
    const std::string& text_;
    size_t pos_;
    size_t nodes_;
    void whitespace();
    bool literal(const char* word);
    bool hex4(unsigned& value);
    bool string(std::string& out);
    bool value(Value& out, unsigned depth);
};

bool read_file(const std::string& path, size_t limit, std::string& text);
bool valid_utf8(const std::string& s);

} // namespace json
} // namespace alpina
#endif
