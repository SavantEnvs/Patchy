# Loaded with -DCMAKE_PROJECT_INCLUDE=<this file> by mayhem/build.sh; upstream files stay untouched.
#
# 1) Two upstream sources are rejected by clang 19 on libstdc++ 14 and accepted by g++ 14 (reasons
#    inline below): patchy_formats drops them and links objects g++ builds instead.
# 2) Adds the fuzz harness executables (or, with -DMAYHEM_ORACLE=ON, the functional oracle).
# project() in a vendored subproject includes this file again; act once, for the top project.
get_property(_mayhem_seen GLOBAL PROPERTY MAYHEM_TARGETS_DONE)
if(_mayhem_seen)
  return()
endif()
set_property(GLOBAL PROPERTY MAYHEM_TARGETS_DONE TRUE)

function(_mayhem_setup)
  # Files clang 19 cannot compile against libstdc++ 14 (upstream is built with other toolchains);
  # g++ 14 accepts them, with the same sanitizer and DWARF-3 flags. The test/oracle build is not
  # sanitized (SANITIZER_FLAGS is only forwarded for the fuzz build).
  separate_arguments(gxx_flags UNIX_COMMAND "$ENV{MAYHEM_GXX_FLAGS}")
  foreach(rel IN ITEMS
      src/formats/metadata/jumbf.cpp      # std::vector<std::pair<CborItem, CborItem>> inside CborItem
      src/formats/pdf_document_io.cpp)    # std::optional<Text>::emplace() with Text still incomplete
    get_filename_component(base "${rel}" NAME_WE)
    set(obj "${CMAKE_BINARY_DIR}/mayhem_gxx_${base}.o")
    get_target_property(srcs patchy_formats SOURCES)
    list(REMOVE_ITEM srcs "${rel}")
    set_target_properties(patchy_formats PROPERTIES SOURCES "${srcs}")
    add_custom_command(OUTPUT "${obj}"
      COMMAND g++ -std=c++20 ${gxx_flags} -I "${CMAKE_SOURCE_DIR}/src" -I "${CMAKE_SOURCE_DIR}/src/formats/miniz"
              -c "${CMAKE_SOURCE_DIR}/${rel}" -o "${obj}"
      DEPENDS "${CMAKE_SOURCE_DIR}/${rel}" VERBATIM)
    set_source_files_properties("${obj}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    target_sources(patchy_formats PRIVATE "${obj}")
  endforeach()

  # patchy_psd calls into patchy_formats (psd_document_io.cpp -> aseprite cel standardizing) while
  # patchy_formats links patchy_psd: upstream never declares the back edge because its executables
  # link both. Declare it here and let CMake repeat the two static libraries on the link line.
  target_link_libraries(patchy_psd PUBLIC patchy_formats)
  set_target_properties(patchy_psd patchy_formats PROPERTIES LINK_INTERFACE_MULTIPLICITY 3)

  set(outdir "${CMAKE_SOURCE_DIR}")
  if(MAYHEM_ORACLE)
    add_executable(mayhem_oracle "${CMAKE_SOURCE_DIR}/mayhem/oracle.cpp")
    target_link_libraries(mayhem_oracle PRIVATE patchy_formats patchy_psd patchy_core)
    target_include_directories(mayhem_oracle PRIVATE "${CMAKE_SOURCE_DIR}/src")
    set_target_properties(mayhem_oracle PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out")
    return()
  endif()

  set(readers psd aseprite tga pdf pdf_layers svg xcf kra ora af pdn bmp pcx ico ilbm abr asl grd csh pat)
  # mayhem/build.sh builds only this target: the harnesses and what they link, not the vendored
  # libraries nothing here uses (G'MIC alone takes many minutes with SanCov).
  add_custom_target(mayhem_fuzzers)
  foreach(r IN LISTS readers)
    foreach(kind fuzz standalone)
      if(kind STREQUAL "fuzz")
        set(t "fuzz_${r}")
        add_executable(${t} mayhem/fuzz_reader.cpp ${MAYHEM_LSAN_OFF_SRC})
        target_link_options(${t} PRIVATE $ENV{LIB_FUZZING_ENGINE})
      else()
        set(t "fuzz_${r}-standalone")
        add_executable(${t} mayhem/fuzz_reader.cpp ${MAYHEM_LSAN_OFF_SRC} $ENV{STANDALONE_FUZZ_MAIN})
      endif()
      target_compile_definitions(${t} PRIVATE READER_${r})
      target_include_directories(${t} PRIVATE "${CMAKE_SOURCE_DIR}/src")
      # patchy_psd and patchy_formats reference each other: link them as a rescanned group.
      target_link_libraries(${t} PRIVATE patchy_formats patchy_psd patchy_core)
      set_target_properties(${t} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${outdir}")
      add_dependencies(mayhem_fuzzers ${t})
    endforeach()
  endforeach()
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mayhem_setup)
