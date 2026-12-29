// The little of TOML that the recompiler's settings use, in place of the library it asks for (toml++), so that all the setup brings is
// built from what is in this project: tables, lists of tables, and a word, a number or a yes or no in each line.
#pragma once

#include <charconv>
#include <cstdint>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace toml {

struct source_position {
    std::uint32_t line = 0;
    std::uint32_t column = 1;
};

struct source_region {
    source_position begin;
};

class parse_error : public std::runtime_error {
public:
    parse_error(const std::string& what, std::uint32_t line) : std::runtime_error(what) { region_.begin.line = line; }
    std::string_view description() const { return what(); }
    const source_region& source() const { return region_; }

private:
    source_region region_;
};

class table;
class array;

class node {
public:
    enum class Kind { Text, Number, Truth, Table, Array };

    Kind kind = Kind::Text;
    std::string text;
    std::int64_t number = 0;
    bool truth = false;
    std::shared_ptr<table> as_a_table;
    std::shared_ptr<array> as_a_list;

    template <typename T>
    std::optional<T> value() const {
        if constexpr (std::is_same_v<T, bool>) {
            if (kind == Kind::Truth) return truth;
        } else if constexpr (std::is_integral_v<T>) {
            if (kind == Kind::Number) return static_cast<T>(number);
        } else {
            if (kind == Kind::Text) return T(text);
        }
        return std::nullopt;
    }

    bool is_table() const { return kind == Kind::Table; }
    const table* as_table() const { return kind == Kind::Table ? as_a_table.get() : nullptr; }
    const array* as_array() const { return kind == Kind::Array ? as_a_list.get() : nullptr; }
};

// A place that may have nothing.
class node_view {
public:
    explicit node_view(const node* to) : to_(to) {}
    explicit operator bool() const { return to_ != nullptr; }
    bool is_table() const { return to_ && to_->is_table(); }
    const table* as_table() const { return to_ ? to_->as_table() : nullptr; }
    const array* as_array() const { return to_ ? to_->as_array() : nullptr; }

    template <typename T>
    std::optional<T> value() const {
        return to_ ? to_->template value<T>() : std::nullopt;
    }

    template <typename T, typename Other>
    T value_or(Other other) const {
        const std::optional<T> found = value<T>();
        return found ? *found : static_cast<T>(other);
    }

    template <typename T>
    T value_or(T other) const {
        const std::optional<T> found = value<T>();
        return found ? *found : other;
    }

private:
    const node* to_;
};

class array {
public:
    std::vector<node> nodes;

    std::size_t size() const { return nodes.size(); }
    const node& operator[](std::size_t at) const { return nodes[at]; }
};

class table {
public:
    std::map<std::string, node, std::less<>> nodes;

    const node* get(std::string_view key) const {
        const auto found = nodes.find(key);
        return found == nodes.end() ? nullptr : &found->second;
    }

    bool contains(std::string_view key) const { return get(key) != nullptr; }
    node_view operator[](std::string_view key) const { return node_view(get(key)); }
    node_view at_path(std::string_view key) const { return node_view(get(key)); }
};

namespace impl {

inline std::string trimmed(const std::string& text) {
    const std::size_t from = text.find_first_not_of(" \t\r");
    return from == std::string::npos ? std::string() : text.substr(from, text.find_last_not_of(" \t\r") - from + 1);
}

// Up to a # that is not between quotes.
inline std::string without_comment(const std::string& line) {
    bool quoted = false;
    for (std::size_t at = 0; at < line.size(); ++at) {
        if (line[at] == '"') quoted = !quoted;
        else if (line[at] == '#' && !quoted) return line.substr(0, at);
    }
    return line;
}

inline node read_value(const std::string& text, std::uint32_t line) {
    node read;
    if (text.size() >= 2 && text.front() == '"' && text.back() == '"') {
        read.text = text.substr(1, text.size() - 2);
        if (read.text.find_first_of("\"\\") != std::string::npos) throw parse_error("a text with \\ or \" inside is not read here", line);
        return read;
    }
    if (text == "true" || text == "false") {
        read.kind = node::Kind::Truth;
        read.truth = text == "true";
        return read;
    }
    std::string digits;
    for (const char letter : text) {
        if (letter != '_') digits += letter;
    }
    const bool hex = digits.size() > 2 && digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X');
    const char* from = digits.c_str() + (hex ? 2 : 0);
    const char* end = digits.c_str() + digits.size();
    const auto [stopped, error] = std::from_chars(from, end, read.number, hex ? 16 : 10);
    if (error != std::errc() || stopped != end || from == end) throw parse_error("not a value that is read here: " + text, line);
    read.kind = node::Kind::Number;
    return read;
}

}  // namespace impl

inline table parse_file(std::string_view path) {
    std::ifstream file{std::string(path)};
    if (!file) throw parse_error("the file cannot be opened", 0);
    table root;
    table* in = &root;
    std::string line;
    for (std::uint32_t number = 1; std::getline(file, line); ++number) {
        line = impl::trimmed(impl::without_comment(line));
        if (line.empty()) continue;
        if (line.size() > 4 && line.compare(0, 2, "[[") == 0 && line.compare(line.size() - 2, 2, "]]") == 0) {
            node& list = root.nodes[impl::trimmed(line.substr(2, line.size() - 4))];
            if (!list.as_a_list) {
                list.kind = node::Kind::Array;
                list.as_a_list = std::make_shared<array>();
            }
            node one;
            one.kind = node::Kind::Table;
            one.as_a_table = std::make_shared<table>();
            in = one.as_a_table.get();
            list.as_a_list->nodes.push_back(std::move(one));
        } else if (line.front() == '[' && line.back() == ']') {
            node& one = root.nodes[impl::trimmed(line.substr(1, line.size() - 2))];
            if (one.as_a_table) throw parse_error("a table twice", number);
            one.kind = node::Kind::Table;
            one.as_a_table = std::make_shared<table>();
            in = one.as_a_table.get();
        } else {
            const std::size_t equals = line.find('=');
            if (equals == std::string::npos) throw parse_error("a line with no =", number);
            in->nodes[impl::trimmed(line.substr(0, equals))] = impl::read_value(impl::trimmed(line.substr(equals + 1)), number);
        }
    }
    return root;
}

}  // namespace toml
