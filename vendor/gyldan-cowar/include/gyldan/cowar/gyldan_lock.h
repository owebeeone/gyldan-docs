#pragma once
#include "gyldan/cowar/native.h"
#include <gyldan/base/crc32c.h>
#include <gyldan/base/uuid.h>

namespace gyldan::cowar {
// The catalog common header, independent of kind-specific journal/segment payloads.
// Only the CRC-covered authority identity is needed to coordinate a byte copy.
template <class IO> std::optional<std::string> writer_lock_name(const Node &file) {
    if (file.kind != Kind::regular) {
        return {};
    }
    constexpr std::array<std::uint8_t, 8> signature{0x89, 0x47, 0x59, 0x4c, 0x0d, 0x0a, 0x1a, 0x0a};
    const auto length = IO::length(file);
    if (length < ByteCount::bytes(signature.size())) {
        return {};
    }
    const auto prefix = IO::read(file, ByteOffset::zero(), std::min(length, ByteCount::bytes(32)));
    if (!std::ranges::equal(ByteView(prefix).first(signature.size()), signature)) {
        return {};
    }
    require(prefix.size() == 32 && base::read<base::WireU16>(prefix, ByteOffset::at(28)) == 1,
            "unsupported or truncated Gyldan common header");
    const auto total = base::read<base::WireU32>(prefix, ByteOffset::at(20));
    const auto common = base::read<base::WireU32>(prefix, ByteOffset::at(24));
    require(common >= 104 && common <= total && total <= 65536 && common % 8 == 0 &&
                total % 8 == 0 && ByteCount::bytes(total) <= length,
            "invalid Gyldan header bounds");
    auto bytes = IO::read(file, ByteOffset::zero(), ByteCount::bytes(common));
    require(std::ranges::equal(prefix, ByteView(bytes).first(32)) &&
                NumberAccess::raw(base::Crc32c::of(ByteView(bytes).first(common - 4))) ==
                    base::read<base::WireU32>(bytes, ByteOffset::at(common - 4)),
            "Gyldan header changed or checksum failed");
    auto kind = std::string_view(reinterpret_cast<const char *>(bytes.data() + 8), 8);
    auto role = base::read<base::WireU16>(bytes, ByteOffset::at(80));
    require((kind == "journal " && (role == 1 || role == 2)) || (kind == "root    " && role == 3) ||
                (kind == "segment " && role == 4),
            "unrecognized Gyldan file authority");
    auto uuid = [&](ByteOffset at) {
        base::Uuid::Bytes raw{};
        std::ranges::copy(ByteView(bytes).subspan(NumberAccess::raw(at), raw.size()), raw.begin());
        auto id = base::Uuid::from_bytes(raw);
        require(!id.is_nil(), "missing Gyldan header identity");
        auto compact = id.text();
        std::erase(compact, '-');
        return compact;
    };
    return ".gyldan-" + uuid(ByteOffset::at(32)) + "-" + uuid(ByteOffset::at(64)) + "-writer.lock";
}

template <class IO> class CaptureLocks {
    struct Binding {
        Node parent, lease;
        std::string name;
    };

    std::map<std::pair<std::string, std::string>, Binding> held_;

  public:
    using Members = std::map<std::string, std::string>;

    template <class Included>
    Members discover(const Node &dir, const std::vector<std::string> &children, Included included) {
        Members members;
        std::set<std::string> wanted;
        for (const auto &name : children) {
            if (included(name)) {
                if (auto lock = writer_lock_name<IO>(IO::child(dir, name))) {
                    members.emplace(name, *lock);
                    wanted.insert(*lock);
                }
            }
        }
        for (const auto &name : wanted) {
            require(std::binary_search(children.begin(), children.end(), name),
                    "missing Gyldan unit writer lock: " + name);
            auto key = std::pair(dir.identity, name);
            if (auto found = held_.find(key); found != held_.end()) {
                require(IO::child(dir, name).identity == found->second.lease.identity,
                        "Gyldan writer lock replaced");
                continue;
            }
            require(held_.size() < max_records, "too many Gyldan unit locks");
            auto lease = IO::lock_writer(dir, name);
            held_.emplace(std::move(key), Binding{dir, std::move(lease), name});
        }
        return members;
    }

    static void check(const Members &members, const std::string &name, const Node &file) {
        auto lock = writer_lock_name<IO>(file);
        auto found = members.find(name);
        require(lock ? found != members.end() && *lock == found->second : found == members.end(),
                "Gyldan unit membership changed during capture");
    }

    void verify() const {
        for (const auto &[key, binding] : held_) {
            require(IO::child(binding.parent, binding.name).identity == binding.lease.identity,
                    "Gyldan writer lock replaced");
        }
    }
};
} // namespace gyldan::cowar
