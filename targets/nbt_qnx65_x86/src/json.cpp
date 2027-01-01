#include "json.hpp"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <limits>

namespace alpina {
namespace json {

bool read_file(const std::string& path, size_t limit, std::string& text) {
    if (path.find('\0') != std::string::npos) return false;
    int fd;
    do {
        fd = open(path.c_str(), O_RDONLY | O_NONBLOCK);
    } while (fd < 0 && errno == EINTR);
    if (fd < 0) return false;
    struct Guard {
        explicit Guard(int file) : fd(file) {}
        ~Guard() { close(fd); }
        int fd;
    } guard(fd);
    struct stat st;
    int rc;
    do {
        rc = fstat(fd, &st);
    } while (rc < 0 && errno == EINTR);
    if (rc != 0 || !S_ISREG(st.st_mode) || st.st_size < 0 ||
        static_cast<uint64_t>(st.st_size) > limit) return false;
    text.clear();
    char bytes[8192];
    for (;;) {
        const ssize_t n = ::read(fd, bytes, sizeof bytes);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 || static_cast<size_t>(n) > limit - text.size()) return false;
        if (n == 0) return true;
        text.append(bytes, static_cast<size_t>(n));
    }
}

const Value* Value::get(const std::string& key) const {
    const Fields::const_iterator it = fields.find(key);
    return it == fields.end() ? NULL : &it->second;
}

void Reader::whitespace() {
    while (pos_ < text_.size()) {
        const char c = text_[pos_];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') break;
        ++pos_;
    }
}

bool Reader::done() {
    whitespace();
    return pos_ == text_.size();
}

bool Reader::take(char token) {
    whitespace();
    if (pos_ == text_.size() || text_[pos_] != token) return false;
    ++pos_;
    return true;
}

bool Reader::literal(const char* word) {
    const size_t n = std::strlen(word);
    if (text_.compare(pos_, n, word) != 0) return false;
    pos_ += n;
    return true;
}

bool Reader::hex4(unsigned& value) {
    value = 0;
    if (text_.size() - pos_ < 4) return false;
    for (unsigned i = 0; i < 4; ++i) {
        const char c = text_[pos_++];
        value *= 16;
        if (c >= '0' && c <= '9') value += static_cast<unsigned>(c - '0');
        else if (c >= 'a' && c <= 'f') value += static_cast<unsigned>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') value += static_cast<unsigned>(c - 'A' + 10);
        else return false;
    }
    return true;
}

// Validate raw UTF-8, including overlong sequences, surrogates and the upper bound.
bool valid_utf8(const std::string& s) {
    for (size_t i = 0; i < s.size();) {
        const unsigned lead = static_cast<unsigned char>(s[i++]);
        if (lead <= 0x7f) continue;
        if (lead < 0xc2 || lead > 0xf4) return false;
        const unsigned n = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        if (s.size() - i < n) return false;
        unsigned code = lead & (0x3f >> n);
        for (unsigned j = 0; j < n; ++j) {
            const unsigned c = static_cast<unsigned char>(s[i++]);
            if ((c & 0xc0) != 0x80) return false;
            code = (code << 6) | (c & 0x3f);
        }
        if ((n == 2 && code < 0x800) || (n == 3 && code < 0x10000) ||
            (code >= 0xd800 && code <= 0xdfff) || code > 0x10ffff) return false;
    }
    return true;
}

static void append_codepoint(std::string& out, unsigned code) {
    if (code < 0x80) {
        out += static_cast<char>(code);
        return;
    }
    const unsigned n = code < 0x800 ? 1 : code < 0x10000 ? 2 : 3;
    const unsigned prefix = n == 1 ? 0xc0 : n == 2 ? 0xe0 : 0xf0;
    out += static_cast<char>(prefix | (code >> (6 * n)));
    for (unsigned i = n; i > 0; --i) {
        out += static_cast<char>(0x80 | ((code >> (6 * (i - 1))) & 0x3f));
    }
}

bool Reader::string(std::string& out) {
    if (!take('"')) return false;
    out.clear();
    while (pos_ < text_.size() && out.size() <= 4096) {
        const char c = text_[pos_++];
        if (c == '"') return valid_utf8(out);
        if (static_cast<unsigned char>(c) < 32) return false;
        if (c != '\\') {
            out += c;
            continue;
        }
        if (pos_ == text_.size()) return false;
        const char e = text_[pos_++];
        switch (e) {
            case '"': case '\\': case '/': out += e; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {
                unsigned code;
                if (!hex4(code)) return false;
                if (code >= 0xd800 && code <= 0xdbff) {
                    unsigned low;
                    if (!literal("\\u") || !hex4(low) || low < 0xdc00 || low > 0xdfff) return false;
                    code = 0x10000 + ((code - 0xd800) << 10) + low - 0xdc00;
                } else if (code >= 0xdc00 && code <= 0xdfff) return false;
                append_codepoint(out, code);
                break;
            }
            default: return false;
        }
    }
    return false;
}

bool Reader::key(std::string& out) {
    return string(out) && out.size() <= 128 && take(':');
}

bool Reader::read(Value& out) {
    nodes_ = 0;
    out = Value();
    return value(out, 0);
}

bool Reader::value(Value& out, unsigned depth) {
    if (depth > 8 || ++nodes_ > 1024 || done()) return false;
    if (take('{')) {
        out.kind = Value::Object;
        if (take('}')) return true;
        do {
            std::string name;
            if (!key(name) || out.get(name) || !value(out.fields[name], depth + 1)) return false;
        } while (take(','));
        return take('}');
    }
    if (take('[')) {
        out.kind = Value::Array;
        if (take(']')) return true;
        do {
            out.items.push_back(Value());
            if (!value(out.items.back(), depth + 1)) return false;
        } while (take(','));
        return take(']');
    }
    if (text_[pos_] == '"') {
        out.kind = Value::String;
        return string(out.text);
    }
    if (literal("null")) return true;
    if (literal("true")) { out.kind = Value::Boolean; out.number = 1; return true; }
    if (literal("false")) { out.kind = Value::Boolean; return true; }
    if (text_[pos_] < '0' || text_[pos_] > '9') return false;
    out.kind = Value::Unsigned;
    if (text_[pos_] == '0') { ++pos_; return true; }
    while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') {
        const unsigned digit = static_cast<unsigned>(text_[pos_++] - '0');
        if (out.number > (std::numeric_limits<uint64_t>::max() - digit) / 10) return false;
        out.number = out.number * 10 + digit;
    }
    return true;
}

} // namespace json
} // namespace alpina
