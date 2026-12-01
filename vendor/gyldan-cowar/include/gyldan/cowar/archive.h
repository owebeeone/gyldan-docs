#pragma once
#include "gyldan/cowar/gyldan_lock.h"
#include "gyldan/cowar/wire.h"
#include <functional>
#include <random>

namespace gyldan::cowar {
struct Options {
    std::optional<ByteCount> page;
    ByteCount output_limit = max_logical;
    Fidelity fidelity = Fidelity::safe;
    std::vector<std::string> excludes;
    bool allow_streams = false, omit_streams = false, omit_reparse = false, trusted_links = false;
};

// Match one byte-oriented bracket expression, including ranges and negation.
// An unterminated bracket is a literal '['.
inline bool bracket(std::string_view pattern, unsigned char value, std::size_t &consumed) {
    auto end = pattern.find(']', 1);
    if (end == pattern.npos || end == 1) {
        consumed = 1;
        return value == '[';
    }
    std::size_t i = 1;
    bool negate = pattern[i] == '!' || pattern[i] == '^';
    if (negate) {
        ++i;
    }
    bool matched = false;
    while (i < end) {
        auto low = static_cast<unsigned char>(pattern[i++]);
        auto high = low;
        if (i + 1 < end && pattern[i] == '-') {
            high = static_cast<unsigned char>(pattern[++i]);
            ++i;
        }
        matched |= (low <= value && value <= high);
    }
    consumed = end + 1;
    return negate ? !matched : matched;
}

inline bool glob(std::string_view pattern, std::string_view value) {
    std::size_t p = 0, v = 0, retry = 0, star = pattern.npos;
    while (v < value.size()) {
        std::size_t consumed = 1;
        if (p < pattern.size() && pattern[p] != '*' &&
            (pattern[p] == '['
                 ? bracket(pattern.substr(p), static_cast<unsigned char>(value[v]), consumed)
                 : pattern[p] == '?' || pattern[p] == value[v])) {
            p += consumed;
            ++v;
        } else if (p < pattern.size() && pattern[p] == '*') {
            star = p++;
            retry = v;
        } else if (star != pattern.npos) {
            p = star + 1;
            v = ++retry;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*') {
        ++p;
    }
    return p == pattern.size();
}

inline bool excluded(const Options &opt, const std::string &path, const std::string &leaf) {
    return std::ranges::any_of(opt.excludes, [&](const auto &pattern) {
        return glob(pattern, pattern.find('/') == pattern.npos ? leaf : path);
    });
}

inline std::string random_name() {
    std::random_device r;
    return ".cowar-" + std::to_string(r()) + "-" + std::to_string(r()) + "-" + std::to_string(r());
}

template <class IO> void erase_private(const Node &parent, const std::string &name) {
    Kind kind;
    {
        auto n = IO::child(parent, name);
        kind = n.kind;
        if (kind == Kind::directory) {
            for (auto &child : IO::names(n)) {
                erase_private<IO>(n, child);
            }
        }
    }
    IO::remove(parent, name, kind);
}

template <class IO, class Function>
void staged(const Node &dest, const std::string &name, Function fn) {
    IO::validate_name(name, IO::platform(), false);
    auto scratch = random_name();
    auto wrapper = IO::create(dest, scratch, Kind::directory);
    try {
        fn(wrapper);
        IO::sync(wrapper);
        IO::publish(wrapper, "result", dest, name);
    } catch (const std::exception &ex) {
        auto error = std::string(ex.what());
        wrapper.state.reset();
        try {
            erase_private<IO>(dest, scratch);
        } catch (const std::exception &cleanup) {
            throw std::runtime_error(error + "; private cleanup failed: " + cleanup.what());
        }
        throw;
    }
    try {
        IO::sync(wrapper);
        wrapper.state.reset();
        IO::remove(dest, scratch, Kind::directory);
        IO::sync(dest);
    } catch (const std::exception &ex) {
        throw std::runtime_error(
            std::string("installed; durability or private cleanup unconfirmed: ") + ex.what());
    }
}

// Place one bounded contiguous run. Both offsets must have equal residues to
// reach a simultaneous alignment boundary. Any leading/trailing bytes remain copyable.
template <class IO>
void transfer(const Node &src, ByteOffset from, const Node &dst, ByteOffset to, ByteView observed,
              Stats &stats) {
    auto alignment =
        std::max(NumberAccess::raw(IO::alignment(src)), NumberAccess::raw(IO::alignment(dst)));
    auto size = observed.size();
    std::size_t prefix = size, interior = 0;
    if (std::has_single_bit(alignment) &&
        NumberAccess::raw(from) % alignment == NumberAccess::raw(to) % alignment) {
        auto skip = (alignment - NumberAccess::raw(from) % alignment) % alignment;
        prefix = static_cast<std::size_t>(std::min<std::uint64_t>(skip, size));
        interior = static_cast<std::size_t>((size - prefix) / alignment * alignment);
    }
    auto write = [&](std::size_t start, std::size_t n) {
        if (n) {
            IO::write(dst, to + ByteCount::bytes(start), observed.subspan(start, n));
            stats.copied = stats.copied + ByteCount::bytes(n);
        }
    };
    write(0, prefix);
    if (interior) {
        auto step = ByteCount::bytes(prefix), amount = ByteCount::bytes(interior);
        if (IO::clone(src, from + step, dst, to + step, amount) == Clone::shared) {
            stats.cloned = stats.cloned + amount;
        } else {
            write(prefix, interior);
        }
    }
    write(prefix + interior, size - prefix - interior);
    auto actual = IO::read(dst, to, ByteCount::bytes(size));
    require(std::ranges::equal(actual, observed), "range differs from scanned bytes");
}

template <class IO> struct Reader {
    Node archive;
    ByteCount page;
    Manifest manifest;

    static Reader open(const Node &file) {
        require(file.kind == Kind::regular, "archive must be a regular seekable file");
        auto len = IO::length(file);
        require(len >= wire::header_size + wire::footer_size, "short archive");
        auto h = IO::read(file, ByteOffset::zero(), wire::header_size);
        auto [p, start] = wire::read_header(h);
        auto f = IO::read(file, ByteOffset::at(NumberAccess::raw(len) - 64), wire::footer_size);
        require(std::equal(wire::end_signature.begin(), wire::end_signature.end(), f.begin()),
                "invalid footer magic");
        wire::Decoder d{ByteView(f).subspan(8)};
        auto at = ByteOffset::at(d.template integer<base::WireU64>());
        auto size = ByteCount::bytes(d.template integer<base::WireU64>());
        require(size <= max_manifest && NumberAccess::raw(at) >= NumberAccess::raw(start) &&
                    d.template integer<base::WireU64>() == NumberAccess::raw(len) &&
                    NumberAccess::raw(at + size + wire::footer_size) == NumberAccess::raw(len),
                "invalid archive sections");
        auto bytes = IO::read(file, at, size);
        auto empty = wire::footer(at, size);
        auto hash = wire::commitment(h, bytes, empty);
        require(std::ranges::equal(hash, ByteView(f).last(32)), "structural digest mismatch");
        auto pad =
            IO::read(file, ByteOffset::at(32), ByteCount::bytes(NumberAccess::raw(start) - 32));
        require(std::ranges::all_of(pad, [](auto c) { return c == 0; }), "invalid header padding");
        return {file, p, wire::decode(bytes, p, at, ByteOffset::at(NumberAccess::raw(start)))};
    }

    Bytes checked(const Unit &u) const {
        auto b = IO::read(archive, u.offset, u.size);
        require(base::Sha256::of(b) == u.hash, "payload digest mismatch");
        require(std::ranges::any_of(b, [](auto v) { return v != 0; }), "zero payload unit");
        return b;
    }

    void verify() const {
        for (auto &u : manifest.units) {
            checked(u);
        }
    }
};

template <class IO, class Traits = StandardTraits> class Writer {
    Node file_, tails_;
    ByteCount page_;
    Manifest m_{IO::platform()};
    Stats &stats_;
    std::map<Digest, std::vector<UnitId>> buckets_;
    std::set<std::string> directories_, seen_files_;
    std::map<std::string, std::pair<ObjectId, Node>> links_;
    ByteOffset next_, tail_ = ByteOffset::zero();
    ByteCount logical_ = ByteCount::zero();
    std::size_t maps_ = 0;
    const Options &opt_;
    const Node &wrapper_;

    void scan_stream(const Node &src, Stream &stream) {
        auto length = IO::length(src);
        logical_ = logical_ + length;
        require(logical_ <= max_logical, "logical input limit exceeded");
        stream.size = length;
        Bytes pending;
        ByteOffset source_at = ByteOffset::zero(), dest_at = ByteOffset::zero();
        auto flush = [&] {
            if (!pending.empty()) {
                IO::resize(file_, ByteCount::bytes(NumberAccess::raw(next_)));
                transfer<IO>(src, source_at, file_, dest_at, pending, stats_);
                pending.clear();
            }
        };
        auto eof = ByteOffset::at(NumberAccess::raw(length));
        auto range_end = ByteOffset::zero();
        for (auto at = ByteOffset::zero(); at < eof;) {
            if (at >= range_end) {
                auto [first, end] = IO::data_range(src, at, eof);
                require(first >= at && first <= end && end <= eof && end > at,
                        "invalid allocated range");
                if (first == eof) {
                    break;
                }
                at = ByteOffset::at(NumberAccess::raw(first) / NumberAccess::raw(page_) *
                                    NumberAccess::raw(page_));
                range_end = end;
            }
            auto n = ByteCount::bytes(std::min(NumberAccess::raw(page_),
                                               NumberAccess::raw(length) - NumberAccess::raw(at)));
            auto data = IO::read(src, at, n);
            if (!std::ranges::all_of(data, [](auto b) { return b == 0; })) {
                auto &bucket = buckets_[Traits::bucket(data)];
                std::optional<UnitId> id;
                for (auto candidate : bucket) {
                    auto &unit = m_.units[candidate.value];
                    if (unit.size != n) {
                        continue;
                    }
                    if (n == page_ && !pending.empty() && unit.offset >= dest_at) {
                        auto index = NumberAccess::raw(distance(dest_at, unit.offset));
                        if (std::ranges::equal(ByteView(pending).subspan(index, data.size()),
                                               data)) {
                            id = candidate;
                            break;
                        }
                    } else if (IO::read(n == page_ ? file_ : tails_, unit.offset, n) == data) {
                        id = candidate;
                        break;
                    }
                }
                if (!id) {
                    if (n == page_ && !pending.empty() &&
                        (at != source_at + ByteCount::bytes(pending.size()) ||
                         pending.size() + data.size() > NumberAccess::raw(batch_size))) {
                        flush();
                    }
                    require(m_.units.size() < max_records, "too many payload units");
                    id = UnitId{static_cast<std::uint32_t>(m_.units.size())};
                    bucket.push_back(*id);
                    auto offset = n == page_ ? next_ : tail_;
                    m_.units.push_back({offset, n, Traits::digest::of(data)});
                    if (n == page_) {
                        if (pending.empty()) {
                            source_at = at;
                            dest_at = next_;
                        }
                        pending.insert(pending.end(), data.begin(), data.end());
                        next_ = next_ + n;
                    } else {
                        IO::write(tails_, tail_, data);
                        tail_ = tail_ + n;
                        stats_.copied = stats_.copied + n;
                    }
                }
                require(++maps_ <= max_records, "too many mapped pages");
                stream.pages.push_back({at, *id});
            }
            at = at + n;
        }
        flush();
        require(IO::length(src) == length, "stream length changed during capture");
    }

    ObjectId visit(const Node &n, const std::string &path, std::size_t depth,
                   CaptureLocks<IO> &locks) {
        require(depth <= max_depth && path.size() <= max_path, "input path limit exceeded");
        require(n.identity != wrapper_.identity, "archive staging intersects source tree");
        require(n.kind != Kind::unsupported, "unsupported source entry: " + display(path));
        if (n.kind == Kind::regular) {
            if (auto it = links_.find(n.identity); it != links_.end()) {
                return it->second.first;
            }
            require(seen_files_.insert(n.identity).second,
                    "unbound source identity reappeared during capture");
        }
        require(m_.objects.size() < max_records, "too many objects");
        ObjectId id{static_cast<std::uint32_t>(m_.objects.size())};
        auto info = IO::inventory(n);
        if (info.unknown_streams) {
            require(opt_.omit_streams, "indeterminate named stream inventory: " + display(path));
            info.losses.push_back("named stream inventory unknown; explicitly omitted");
        }
        for (auto &loss : info.losses) {
            require(opt_.fidelity != Fidelity::exact,
                    "exact capture: " + display(path) + " " + loss);
            m_.losses.push_back(path + " " + loss);
        }
        Object obj{n.kind, std::move(info.fields), info.target, {}};
        auto included = info.streams;
        if (opt_.omit_streams) {
            for (auto &s : included) {
                m_.losses.push_back(path + " omitted named stream " + s);
            }
            included.clear();
        }
        if (n.kind == Kind::regular) {
            for (auto name : included) {
                require(component(name), "invalid named stream");
            }
            auto streams = included;
            streams.insert(streams.begin(), "");
            for (auto &name : streams) {
                Stream stream{name};
                scan_stream(IO::stream(n, name, false), stream);
                obj.streams.push_back(std::move(stream));
            }
            if (IO::multiple_links(n)) {
                links_.emplace(n.identity, std::pair{id, n});
            }
        } else {
            require(included.empty(), "unrepresentable directory or link streams");
        }
        m_.objects.push_back(std::move(obj));
        if (n.kind == Kind::directory) {
            require(directories_.insert(n.identity).second, "aliased or cyclic directory");
            auto children = IO::names(n);
            auto members = locks.discover(n, children, [&](const std::string &name) {
                return !excluded(opt_, path.empty() ? name : path + "/" + name, name);
            });
            for (auto &name : children) {
                auto rel = path.empty() ? name : path + "/" + name;
                if (excluded(opt_, rel, name)) {
                    continue;
                }
                auto child = IO::child(n, name);
                if (child.kind == Kind::unsupported && opt_.omit_reparse) {
                    if (auto tag = IO::reparse_tag(child)) {
                        m_.omissions.push_back({id, name, *tag});
                        continue;
                    }
                }
                require(m_.entries.size() < max_records, "too many entries");
                auto entry = m_.entries.size();
                m_.entries.push_back({id, {}, name});
                locks.check(members, name, child);
                auto child_id = visit(child, rel, depth + 1, locks);
                locks.check(members, name, child);
                m_.entries[entry].object = child_id;
                require(IO::child(n, name).identity == child.identity, "source entry replaced");
            }
            require(IO::names(n) == children, "directory membership changed");
        }
        auto after = IO::inventory(n);
        require(info.unknown_streams == after.unknown_streams && info.streams == after.streams &&
                    info.target == after.target,
                "source inventory changed");
        // Access timestamps can change as a consequence of reading. Other observed
        // metadata changes are recorded without promising a single capture instant.
        auto &before = m_.objects[id.value].fields;
        bool changed = false;
        for (auto &[key, value] : before) {
            if (key == "posix.atime" || key == "win.atime") {
                continue;
            }
            auto it = after.fields.find(key);
            if (it == after.fields.end() || it->second != value) {
                changed = true;
                break;
            }
        }
        if (after.fields.size() != before.size() || changed) {
            m_.losses.push_back(path + " metadata changed during live observation");
            require(opt_.fidelity != Fidelity::exact, "metadata changed during exact capture");
        }
        return id;
    }

  public:
    Writer(Node file, Node tails, ByteCount p, Stats &stats, const Options &opt,
           const Node &wrapper)
        : file_(std::move(file)), tails_(std::move(tails)), page_(p), stats_(stats),
          next_(ByteOffset::at(NumberAccess::raw(p))), opt_(opt), wrapper_(wrapper) {}

    Manifest run(const Node &root) {
        valid_page(page_);
        m_.exclusions = opt_.excludes;
        auto alignment = IO::alignment(file_);
        auto payload_base =
            std::has_single_bit(NumberAccess::raw(alignment)) && alignment <= max_page
                ? std::max(page_, alignment)
                : page_;
        next_ = ByteOffset::at(NumberAccess::raw(payload_base));
        auto h = wire::header(page_, payload_base);
        IO::resize(file_, payload_base);
        IO::write(file_, ByteOffset::zero(), h);
        CaptureLocks<IO> locks;
        visit(root, "", 1, locks);
        auto tail_start = next_;
        for (auto &u : m_.units) {
            if (u.size != page_) {
                auto b = IO::read(tails_, u.offset, u.size);
                u.offset = tail_start + ByteCount::bytes(NumberAccess::raw(u.offset));
                IO::write(file_, u.offset, b);
            }
        }
        auto start = tail_start + ByteCount::bytes(NumberAccess::raw(tail_));
        auto bytes = wire::encode(m_);
        auto size = ByteCount::bytes(bytes.size());
        auto f = wire::footer(start, size);
        auto hash = wire::commitment(h, bytes, f);
        std::copy(hash.begin(), hash.end(), f.begin() + 32);
        IO::write(file_, start, bytes);
        IO::write(file_, start + size, f);
        Reader<IO>::open(file_).verify();
        IO::sync(file_);
        locks.verify();
        return std::move(m_);
    }
};
} // namespace gyldan::cowar
