// Functional oracle for mayhem/test.sh: known input -> known output through Patchy's real
// readers (committed fixtures plus hand-built byte streams). Built by build.sh with the
// project's NORMAL flags. Prints one `ORACLE_PASS <name>` / `ORACLE_FAIL <name>` line per case;
// test.sh turns those into CTRF counts, so a neutered binary (no output) cannot pass.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "core/document.hpp"
#include "formats/af_document_io.hpp"
#include "formats/aseprite_document_io.hpp"
#include "formats/bmp_document_io.hpp"
#include "formats/ico_document_io.hpp"
#include "formats/ora_document_io.hpp"
#include "formats/pcx_document_io.hpp"
#include "formats/pdn_document_io.hpp"
#include "formats/svg_document_io.hpp"
#include "formats/tga_document_io.hpp"
#include "formats/xcf_document_io.hpp"
#include "psd/psd_document_io.hpp"

namespace {

std::filesystem::path g_root;
bool g_print = false;
int g_failed = 0;

std::vector<std::uint8_t> slurp(const std::string& rel) {
  std::ifstream in(g_root / rel, std::ios::binary);
  if (!in) {
    throw std::runtime_error("missing fixture " + rel);
  }
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::uint64_t fnv(const std::uint8_t* p, std::size_t n) {
  std::uint64_t h = 1469598103934665603ULL;
  for (std::size_t i = 0; i < n; ++i) {
    h = (h ^ p[i]) * 1099511628211ULL;
  }
  return h;
}

// width x height x layer-count x FNV-1a of the bottom layer's pixel bytes.
struct Summary {
  int width, height;
  std::size_t layers;
  std::uint64_t hash;
};

Summary summarize(const patchy::Document& d) {
  std::uint64_t h = 0;
  if (!d.layers().empty()) {
    const auto bytes = d.layers().front().pixels().data();
    h = fnv(bytes.data(), bytes.size());
  }
  return {d.width(), d.height(), d.layers().size(), h};
}

void report(const char* name, bool ok) {
  std::printf("%s %s\n", ok ? "ORACLE_PASS" : "ORACLE_FAIL", name);
  if (!ok) {
    ++g_failed;
  }
}

void expect(const char* name, const patchy::Document& d, Summary want) {
  const auto got = summarize(d);
  if (g_print) {
    std::printf("GOLDEN %s {%d, %d, %zu, 0x%llxULL}\n", name, got.width, got.height, got.layers,
                static_cast<unsigned long long>(got.hash));
    return;
  }
  report(name, got.width == want.width && got.height == want.height && got.layers == want.layers &&
                   got.hash == want.hash);
}

template <class F>
void guarded(const char* name, F&& f) {
  try {
    f();
  } catch (const std::exception& e) {
    std::printf("error in %s: %s\n", name, e.what());
    report(name, false);
  }
}

void le16(std::vector<std::uint8_t>& b, unsigned v) { b.push_back(v & 255); b.push_back((v >> 8) & 255); }
void le32(std::vector<std::uint8_t>& b, std::uint32_t v) { le16(b, v & 0xffff); le16(b, v >> 16); }

}  // namespace

int main(int argc, char** argv) {
  g_root = argc > 1 ? argv[1] : "test-fixtures";
  g_print = argc > 2 && std::string(argv[2]) == "--print";

  // Hand-built 2x1 24-bit BMP: pixels (B,G,R) = (10,20,30) and (40,50,60), rows padded to 4.
  guarded("bmp_24bit_2x1_pixels", [] {
    std::vector<std::uint8_t> b{'B', 'M'};
    le32(b, 54 + 8); le32(b, 0); le32(b, 54);
    le32(b, 40); le32(b, 2); le32(b, 1); le16(b, 1); le16(b, 24); le32(b, 0); le32(b, 8);
    le32(b, 2835); le32(b, 2835); le32(b, 0); le32(b, 0);
    for (auto v : {10, 20, 30, 40, 50, 60, 0, 0}) b.push_back(v);
    const auto d = patchy::bmp::DocumentIo::read(b);
    const auto* p0 = d.layers().front().pixels().pixel(0, 0);
    const auto* p1 = d.layers().front().pixels().pixel(1, 0);
    report("bmp_24bit_2x1_pixels", d.width() == 2 && d.height() == 1 && p0[0] == 30 && p0[1] == 20 &&
                                       p0[2] == 10 && p1[0] == 60 && p1[1] == 50 && p1[2] == 40);
  });

  // Hand-built 2x1 24-bit raw TGA (bottom-left origin): BGR (1,2,3), (4,5,6).
  guarded("tga_24bit_raw_2x1_pixels", [] {
    std::vector<std::uint8_t> t{0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    le16(t, 2); le16(t, 1); t.push_back(24); t.push_back(0);
    for (auto v : {1, 2, 3, 4, 5, 6}) t.push_back(v);
    const auto d = patchy::tga::DocumentIo::read(t);
    const auto* p0 = d.layers().front().pixels().pixel(0, 0);
    const auto* p1 = d.layers().front().pixels().pixel(1, 0);
    report("tga_24bit_raw_2x1_pixels", d.width() == 2 && d.height() == 1 && p0[0] == 3 && p0[1] == 2 &&
                                           p0[2] == 1 && p1[0] == 6 && p1[1] == 5 && p1[2] == 4);
  });

  guarded("bmp_rejects_truncated", [] {
    bool threw = false;
    try {
      (void)patchy::bmp::DocumentIo::read(std::vector<std::uint8_t>{'B', 'M', 1, 2});
    } catch (const std::exception&) {
      threw = true;
    }
    report("bmp_rejects_truncated", threw);
  });

#define FIX(NAME, REL, EXPR, ...)                                      \
  guarded(NAME, [&] {                                                  \
    const auto bytes = slurp(REL);                                     \
    expect(NAME, EXPR, Summary __VA_ARGS__);                           \
  })
#include "oracle_goldens.inc"
#undef FIX

  if (!g_print) {
    std::printf("ORACLE_DONE failed=%d\n", g_failed);
  }
  return g_failed == 0 ? 0 : 1;
}
