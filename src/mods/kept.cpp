// What features keep on the host, as the lives left or where the view has eased to, goes with each saved state (patches/0032-a-smooth-rewind.patch) and comes back with it: a rewind to
// before a death gives the life back, and finds the view where it was. See keep in mods.h.
//
// What goes after a state: a number of this session, then each thing kept, with a number made from its name, its size and its bytes. What is not there, or has another size, stays as it is.
#include "mods.h"

#include <chrono>
#include <cstring>
#include <deque>

namespace {

struct Item {
    std::uint32_t name;
    bool here;
    std::function<void(std::vector<std::uint8_t>&)> save;
    std::function<void(const std::uint8_t*, std::size_t)> load;
};
std::deque<Item>& items() {
    static std::deque<Item> all;
    return all;
}

std::uint32_t number_of(const char* name) {
    std::uint32_t number = 2166136261u;
    for (; *name != '\0'; ++name) number = (number ^ static_cast<std::uint8_t>(*name)) * 16777619u;
    return number;
}

std::uint32_t session() {
    static const std::uint32_t number = static_cast<std::uint32_t>(std::chrono::system_clock::now().time_since_epoch().count()) | 1u;
    return number;
}

void put(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}

std::uint32_t get(const std::uint8_t* from) {
    std::uint32_t value;
    std::memcpy(&value, from, 4u);
    return value;
}

void save_all(std::vector<std::uint8_t>& out) {
    put(out, session());
    std::vector<std::uint8_t> bytes;
    for (const Item& item : items()) {
        bytes.clear();
        item.save(bytes);
        put(out, item.name);
        put(out, static_cast<std::uint32_t>(bytes.size()));
        out.insert(out.end(), bytes.begin(), bytes.end());
    }
}

void load_all(const std::uint8_t* data, std::size_t size) {
    if (size < 4u) return;
    const bool mine = get(data) == session();
    for (std::size_t at = 4u; at + 8u <= size;) {
        const std::uint32_t name = get(data + at), length = get(data + at + 4u);
        at += 8u;
        if (length > size - at) return;
        for (const Item& item : items()) {
            if (item.name == name && (mine || !item.here)) item.load(data + at, length);
        }
        at += length;
    }
}

}  // namespace

void msa::keep_as(const char* name, bool here, std::function<void(std::vector<std::uint8_t>&)> save, std::function<void(const std::uint8_t*, std::size_t)> load) {
    for (const Item& item : items()) {
        if (item.name == number_of(name)) return;
    }
    items().push_back({number_of(name), here, std::move(save), std::move(load)});
    gbarecomp::g_runtime_extra_save = save_all;
    gbarecomp::g_runtime_extra_load = load_all;
}
