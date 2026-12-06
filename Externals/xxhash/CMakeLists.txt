project(xxhash C)

add_library(xxhash STATIC xxHash/xxhash.c)
if(_M_X86_64)
  # Runtime selection of the fastest XXH3 implementation (SSE2, AVX2 or AVX512). All of them
  # produce the same hashes.
  target_sources(xxhash PRIVATE xxHash/xxh_x86dispatch.c)
endif()
target_include_directories(xxhash
PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/xxHash
)
add_library(xxhash::xxhash ALIAS xxhash)
