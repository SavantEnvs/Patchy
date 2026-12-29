// One libFuzzer harness source for every Patchy file-format reader. The reader is picked at
// compile time by -DREADER_<name> (mayhem/cmake/mayhem_targets.cmake builds one binary each).
// Each reader is a static function over a byte span; the documented failure for damaged input
// is a thrown std::exception (or an empty optional with an error string), which is not a bug.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>
#include <string>
#include <vector>

#include "core/document.hpp"

#if defined(READER_psd)
#include "psd/psd_document_io.hpp"
#elif defined(READER_aseprite)
#include "formats/aseprite_document_io.hpp"
#elif defined(READER_tga)
#include "formats/tga_document_io.hpp"
#elif defined(READER_pdf)
#include "formats/pdf_document_io.hpp"
#elif defined(READER_pdf_layers)
#include "formats/pdf_photoshop_layers.hpp"
#elif defined(READER_svg)
#include "formats/svg_document_io.hpp"
#elif defined(READER_xcf)
#include "formats/xcf_document_io.hpp"
#elif defined(READER_kra)
#include "formats/kra_document_io.hpp"
#elif defined(READER_ora)
#include "formats/ora_document_io.hpp"
#elif defined(READER_af)
#include "formats/af_document_io.hpp"
#elif defined(READER_pdn)
#include "formats/pdn_document_io.hpp"
#elif defined(READER_bmp)
#include "formats/bmp_document_io.hpp"
#elif defined(READER_pcx)
#include "formats/pcx_document_io.hpp"
#elif defined(READER_ico)
#include "formats/ico_document_io.hpp"
#elif defined(READER_ilbm)
#include "formats/ilbm_document_io.hpp"
#elif defined(READER_abr)
#include "psd/abr_reader.hpp"
#elif defined(READER_asl)
#include "psd/asl_io.hpp"
#elif defined(READER_grd)
#include "psd/grd_io.hpp"
#elif defined(READER_csh)
#include "psd/csh_io.hpp"
#elif defined(READER_pat)
#include "psd/pat_reader.hpp"
#else
#error "define one READER_<name>"
#endif

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::span<const std::uint8_t> bytes(data, size);
  try {
#if defined(READER_psd)
    (void)patchy::psd::DocumentIo::read(bytes);
#elif defined(READER_aseprite)
    (void)patchy::aseprite::DocumentIo::read(bytes);
#elif defined(READER_tga)
    (void)patchy::tga::DocumentIo::read(bytes);
#elif defined(READER_pdf)
    (void)patchy::pdf::read_page_as_vectors(bytes, patchy::pdf::VectorReadOptions{});
#elif defined(READER_pdf_layers)
    (void)patchy::pdf::read_photoshop_layers(bytes);
#elif defined(READER_svg)
    (void)patchy::svg::DocumentIo::read(bytes);
#elif defined(READER_xcf)
    (void)patchy::xcf::DocumentIo::read(bytes);
#elif defined(READER_kra)
    (void)patchy::kra::DocumentIo::read(bytes);
#elif defined(READER_ora)
    (void)patchy::ora::DocumentIo::read(bytes);
#elif defined(READER_af)
    (void)patchy::af::DocumentIo::read(bytes);
#elif defined(READER_pdn)
    (void)patchy::pdn::DocumentIo::read(bytes);
#elif defined(READER_bmp)
    (void)patchy::bmp::DocumentIo::read(bytes);
#elif defined(READER_pcx)
    (void)patchy::pcx::DocumentIo::read(bytes);
#elif defined(READER_ico)
    (void)patchy::ico::DocumentIo::read(bytes);
#elif defined(READER_ilbm)
    (void)patchy::ilbm::DocumentIo::read(bytes);
#else
    std::string error;
#if defined(READER_abr)
    (void)patchy::psd::read_abr(bytes, error);
#elif defined(READER_asl)
    (void)patchy::psd::read_asl(bytes, error);
#elif defined(READER_grd)
    (void)patchy::psd::read_grd(bytes, error);
#elif defined(READER_csh)
    (void)patchy::psd::read_csh(bytes, error);
#elif defined(READER_pat)
    (void)patchy::psd::read_pat(bytes, error);
#endif
#endif
  } catch (const std::exception&) {
  }
  return 0;
}
