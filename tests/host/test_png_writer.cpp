// Host-side tests for gfx::PngWriter (#19), by decoding what it writes.
//
// The decoder here shares nothing with the encoder: CRC and Adler are the
// bit-at-a-time definitions, and the inflater reads fixed-Huffman blocks
// with matches at any distance. gen-doc-images.py --screenshots checks the
// same files against Python's zlib, on real screens; this covers what those
// never contain -- noise, long runs, tiny buffers and a failing card.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "gfx/png_writer.hpp"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool cond, const char* what) {
    ++g_checks;
    if (!cond) {
        std::printf("FAIL: %s\n", what);
        ++g_failures;
    }
}

using Bytes = std::vector<uint8_t>;

struct Out {
    Bytes file;
    int calls = 0;
    int fail_at = -1;
    size_t largest = 0;
};

bool collect(void* ctx, const uint8_t* data, size_t len) {
    auto* out = static_cast<Out*>(ctx);
    if (out->calls++ == out->fail_at) {
        return false;
    }
    out->largest = len > out->largest ? len : out->largest;
    out->file.insert(out->file.end(), data, data + len);
    return true;
}

uint32_t be32(const uint8_t* p) {
    return (uint32_t{p[0]} << 24) | (uint32_t{p[1]} << 16) | (uint32_t{p[2]} << 8) | p[3];
}

uint32_t slow_crc(const uint8_t* p, size_t n) {
    uint32_t c = 0xFFFFFFFFU;
    for (size_t i = 0; i < n; ++i) {
        c ^= p[i];
        for (int k = 0; k < 8; ++k) {
            c = (c & 1U) != 0 ? (c >> 1) ^ 0xEDB88320U : c >> 1;
        }
    }
    return ~c;
}

struct BitReader {
    const Bytes& d;
    size_t pos;
    bool overrun = false;
    unsigned bit() {
        if (pos / 8 >= d.size()) {
            overrun = true;
            return 0;
        }
        const unsigned b = (d[pos / 8] >> (pos % 8)) & 1U;
        ++pos;
        return b;
    }
    unsigned lsb(int n) {
        unsigned v = 0;
        for (int i = 0; i < n; ++i) {
            v |= bit() << i;
        }
        return v;
    }
    unsigned msb(int n) {
        unsigned v = 0;
        for (int i = 0; i < n; ++i) {
            v = (v << 1) | bit();
        }
        return v;
    }
};

bool inflate_fixed(const Bytes& z, Bytes& raw) {
    if (z.size() < 6 || z[0] != 0x78 || ((z[0] * 256) + z[1]) % 31 != 0) {
        return false;
    }
    BitReader r{z, 16};
    if (r.lsb(1) != 1 || r.lsb(2) != 1) {
        return false;
    }
    while (!r.overrun) {
        unsigned code = r.msb(7);
        unsigned sym = 0;
        if (code <= 0x17) {
            sym = 256 + code;
        } else {
            code = (code << 1) | r.bit();
            if (code >= 0x30 && code <= 0xBF) {
                sym = code - 0x30;
            } else if (code >= 0xC0 && code <= 0xC7) {
                sym = 280 + code - 0xC0;
            } else {
                code = (code << 1) | r.bit();
                sym = 144 + code - 0x190;
            }
        }
        if (sym < 256) {
            raw.push_back(static_cast<uint8_t>(sym));
            continue;
        }
        if (sym == 256) {
            break;
        }
        // Length: RFC 1951's table, generated from its own rule.
        unsigned len = 0;
        if (sym == 285) {
            len = 258;
        } else if (sym < 265) {
            len = sym - 254;
        } else {
            const unsigned extra = (sym - 261) / 4;
            len = ((4 + (sym - 265) % 4) << extra) + 3 + r.lsb(static_cast<int>(extra));
        }
        const unsigned d = r.msb(5);
        if (d >= 4) {
            return false;  // The encoder only ever emits distance 1
        }
        if (raw.size() < d + 1) {
            return false;
        }
        for (unsigned i = 0; i < len; ++i) {
            raw.push_back(raw[raw.size() - (d + 1)]);
        }
    }
    if (r.overrun) {
        return false;
    }
    uint32_t a = 1;
    uint32_t b = 0;
    for (const uint8_t v : raw) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    const size_t end = (r.pos + 7) / 8;
    return end + 4 == z.size() && be32(&z[end]) == ((b << 16) | a);
}

// Decodes to the RGB bytes, or empty on anything malformed.
Bytes decode(const Bytes& f, int w, int h) {
    static const uint8_t kSig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    if (f.size() < 8 || std::memcmp(f.data(), kSig, 8) != 0) {
        return {};
    }
    Bytes z;
    bool ended = false;
    for (size_t p = 8; p < f.size();) {
        if (ended || p + 12 > f.size()) {
            return {};
        }
        const size_t n = be32(&f[p]);
        if (p + 12 + n > f.size() || be32(&f[p + 8 + n]) != slow_crc(&f[p + 4], n + 4)) {
            return {};
        }
        const uint8_t* tag = &f[p + 4];
        const uint8_t* body = tag + 4;
        if (std::memcmp(tag, "IHDR", 4) == 0) {
            if (p != 8 || n != 13 || be32(body) != static_cast<uint32_t>(w) ||
                be32(body + 4) != static_cast<uint32_t>(h) || body[8] != 8 || body[9] != 2) {
                return {};
            }
        } else if (std::memcmp(tag, "IDAT", 4) == 0) {
            z.insert(z.end(), body, body + n);
        } else if (std::memcmp(tag, "IEND", 4) == 0) {
            ended = n == 0;
        } else {
            return {};
        }
        p += 12 + n;
    }
    Bytes raw;
    const size_t stride = static_cast<size_t>(w) * 3;
    if (!ended || !inflate_fixed(z, raw) || raw.size() != (stride + 1) * static_cast<size_t>(h)) {
        return {};
    }
    Bytes rgb(stride * static_cast<size_t>(h));
    for (size_t y = 0; y < static_cast<size_t>(h); ++y) {
        if (raw[y * (stride + 1)] != 2) {
            return {};
        }
        for (size_t i = 0; i < stride; ++i) {
            const uint8_t up = y > 0 ? rgb[(y - 1) * stride + i] : 0;
            rgb[y * stride + i] = static_cast<uint8_t>(raw[y * (stride + 1) + 1 + i] + up);
        }
    }
    return rgb;
}

Bytes expected(const std::vector<uint16_t>& px) {
    Bytes rgb;
    for (const uint16_t c : px) {
        const unsigned r = c >> 11;
        const unsigned g = (c >> 5) & 0x3F;
        const unsigned b = c & 0x1F;
        rgb.push_back(static_cast<uint8_t>(r * 8 + r / 4));
        rgb.push_back(static_cast<uint8_t>(g * 4 + g / 16));
        rgb.push_back(static_cast<uint8_t>(b * 8 + b / 4));
    }
    return rgb;
}

bool encode(const std::vector<uint16_t>& px, int w, int h, size_t cap, Out& out) {
    // Exactly the size promised, so a sanitizer sees any overrun.
    Bytes buf(cap);
    gfx::PngWriter png(buf.data(), cap, &collect, &out);
    png.begin(w, h);
    for (int y = 0; y < h; ++y) {
        png.row(&px[static_cast<size_t>(y) * static_cast<size_t>(w)]);
    }
    return png.finish();
}

void round_trip(const std::vector<uint16_t>& px, int w, int h, const char* what) {
    const size_t smallest = gfx::PngWriter::min_buffer(w);
    for (const size_t cap : {smallest, smallest + 1, smallest + 13, size_t{8192}}) {
        Out out;
        check(encode(px, w, h, cap, out), what);
        check(decode(out.file, w, h) == expected(px), what);
        check(out.largest <= cap, "no piece is larger than the buffer");
    }
}

std::vector<uint16_t> noise(int n, uint32_t seed) {
    std::vector<uint16_t> px(static_cast<size_t>(n));
    for (auto& p : px) {
        seed = seed * 1664525U + 1013904223U;
        p = static_cast<uint16_t>(seed >> 13);
    }
    return px;
}

}  // namespace

int main() {
    round_trip(std::vector<uint16_t>(320 * 320, 0), 320, 320, "all black");
    round_trip(std::vector<uint16_t>(320 * 320, 0xFFFF), 320, 320, "all white");
    round_trip(noise(320 * 320, 7), 320, 320, "noise, the worst case for size");
    round_trip({0x1234}, 1, 1, "one pixel");

    // Every run length across each deflate length code and the 258 limit.
    for (int w = 1; w <= 180; ++w) {
        std::vector<uint16_t> px(static_cast<size_t>(w) * 2, 0);
        px.back() = 0xFFFF;
        round_trip(px, w, 2, "run lengths");
    }

    // A card that fails at any point must be reported by finish().
    const auto px = noise(64 * 64, 3);
    Out whole;
    encode(px, 64, 64, gfx::PngWriter::min_buffer(64), whole);
    check(whole.calls > 3, "small buffer means several pieces");
    for (int at = 0; at < whole.calls; ++at) {
        Out out;
        out.fail_at = at;
        check(!encode(px, 64, 64, gfx::PngWriter::min_buffer(64), out), "sink failure reported");
        check(out.calls == at + 1, "nothing written after a failure");
    }

    // Misuse.
    uint8_t buf[256];
    Out out;
    gfx::PngWriter small(buf, gfx::PngWriter::min_buffer(320) - 1, &collect, &out);
    check(!small.begin(320, 320), "buffer too small is refused");
    gfx::PngWriter shortfall(buf, sizeof(buf), &collect, &out);
    shortfall.begin(8, 2);
    shortfall.row(px.data());
    check(!shortfall.finish(), "missing rows are refused");
    gfx::PngWriter extra(buf, sizeof(buf), &collect, &out);
    extra.begin(8, 1);
    extra.row(px.data());
    check(!extra.row(px.data()), "extra rows are refused");
    check(!extra.finish(), "and stay refused");

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
