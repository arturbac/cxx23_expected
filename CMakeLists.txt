cmake_minimum_required(VERSION 3.31)

project(
  cxx23_expected
  VERSION 1.0.0
  LANGUAGES CXX
  HOMEPAGE_URL "https://github.com/arturbac/cxx23_expected")

# The library has no modules
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if(PROJECT_SOURCE_DIR
   STREQUAL
   PROJECT_BINARY_DIR)
  message(
    FATAL_ERROR
      "In-source builds not allowed. Please make a new directory (called a build directory) and run CMake from there.")
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(PROJECT_IS_TOP_LEVEL)
  message(STATUS "cxx23_expected v${PROJECT_VERSION}")
endif()

# The tests are built only when this is the top project; a project above takes only the library.
option(
  CXX23_EXPECTED_ENABLE_TESTS
  "unit tests available from CTest"
  ${PROJECT_IS_TOP_LEVEL})

if(NOT
   DEFINED
   CMAKE_CXX_STANDARD
   OR CMAKE_CXX_STANDARD
      LESS
      23)
  set(CMAKE_CXX_STANDARD 23)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# OFF: header-only. ON: a static library with one definition of what() and the destructor of bad_expected_access<void>
# instead of weak copies in every translation unit that uses them; with the Itanium ABI (clang, gcc) also of its vtable
# and typeinfo, with the MSVC ABI (cl, clang-cl) the vftable, the RTTI and the deleting destructor stay in the
# translation units.
option(
  CXX23_EXPECTED_STATIC
  "build cxx23_expected as a static library"
  OFF)

if(CXX23_EXPECTED_STATIC)
  add_library(cxx23_expected STATIC)
  target_sources(cxx23_expected PRIVATE ${PROJECT_SOURCE_DIR}/source/expected.cc)
  # the library goes also into shared libraries of the users
  set_target_properties(cxx23_expected PROPERTIES POSITION_INDEPENDENT_CODE ON)
  # every translation unit that includes the header has to see it, so the class is declared the same everywhere
  target_compile_definitions(cxx23_expected PUBLIC CXX23_EXPECTED_STATIC_LIBRARY)
  set(cxx23_expected_scope PUBLIC)
else()
  add_library(cxx23_expected INTERFACE)
  set(cxx23_expected_scope INTERFACE)
endif()
add_library(
  cxx23_expected::cxx23_expected
  ALIAS
  cxx23_expected)
target_compile_features(cxx23_expected ${cxx23_expected_scope} cxx_std_23)
# gcc warns about every attribute of clang in the header
target_compile_options(cxx23_expected ${cxx23_expected_scope} $<$<CXX_COMPILER_ID:GNU>:-Wno-attributes=clang::>)
# relative to include/; the tests compile every header alone
set(CXX23_EXPECTED_HEADERS
    cxx23/expected.h
    cxx23/expected_fwd.h
    cxx23/concepts/both_trivially_copy_constructible.h
    cxx23/concepts/both_trivially_destructible.h
    cxx23/concepts/both_trivially_move_constructible.h
    cxx23/concepts/constructible.h
    cxx23/concepts/converts_from_expected.h
    cxx23/concepts/equal_as_bool.h
    cxx23/concepts/error_operand.h
    cxx23/concepts/expected_constraint.h
    cxx23/concepts/expected_conv_constr.h
    cxx23/concepts/expected_copy_assign.h
    cxx23/concepts/expected_copy_conv_constr.h
    cxx23/concepts/expected_default_constr.h
    cxx23/concepts/expected_equal_as_bool.h
    cxx23/concepts/expected_move_assign.h
    cxx23/concepts/expected_move_conv_constr.h
    cxx23/concepts/expected_unexpected_assign.h
    cxx23/concepts/expected_value_assign.h
    cxx23/concepts/expected_value_constr.h
    cxx23/concepts/explicit_trivially_relocatable.h
    cxx23/concepts/is_expected.h
    cxx23/concepts/is_unexpected.h
    cxx23/concepts/not_expected.h
    cxx23/concepts/not_same_as.h
    cxx23/concepts/nothrow_constructible_from.h
    cxx23/concepts/or_default.h
    cxx23/concepts/swap_constraints.h
    cxx23/concepts/trivially_relocatable.h
    cxx23/concepts/unexpected_constraint.h
    cxx23/concepts/unexpected_error_constr.h
    cxx23/concepts/value_equal_as_bool.h
    cxx23/concepts/value_operand.h
    cxx23/concepts/void_expected_copy_assign.h
    cxx23/concepts/void_expected_copy_conv_constr.h
    cxx23/concepts/void_expected_equal_as_bool.h
    cxx23/concepts/void_expected_move_assign.h
    cxx23/concepts/void_expected_move_conv_constr.h
    cxx23/concepts/void_expected_unexpected_assign.h
    cxx23/detail/error_from_invoke_t.h
    cxx23/detail/expected_from_invoke_t.h
    cxx23/detail/relocate_by_memcpy.h
    cxx23/detail/relocation_guard_t.h
    cxx23/detail/revert_address_t.h
    cxx23/detail/revert_if_except_t.h
    cxx23/detail/value_from_invoke_t.h)
list(
  TRANSFORM CXX23_EXPECTED_HEADERS
  PREPEND ${PROJECT_SOURCE_DIR}/include/
  OUTPUT_VARIABLE cxx23_expected_header_paths)
target_sources(
  cxx23_expected
  ${cxx23_expected_scope}
  FILE_SET
  HEADERS
  BASE_DIRS
  ${PROJECT_SOURCE_DIR}/include
  FILES
  ${cxx23_expected_header_paths})

install(
  TARGETS cxx23_expected
  EXPORT cxx23_expected_targets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  INCLUDES
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  FILE_SET HEADERS)

# a header-only package fits every architecture, a static library only the one it was built for
if(CXX23_EXPECTED_STATIC)
  set(cxx23_expected_arch_independent)
else()
  set(cxx23_expected_arch_independent ARCH_INDEPENDENT)
endif()

configure_package_config_file(
  cmake/cxx23_expectedConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/cxx23_expectedConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cxx23_expected)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/cxx23_expectedConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion ${cxx23_expected_arch_independent})

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/cxx23_expectedConfig.cmake
              ${CMAKE_CURRENT_BINARY_DIR}/cxx23_expectedConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cxx23_expected)
install(
  EXPORT cxx23_expected_targets
  FILE cxx23_expectedTargets.cmake
  NAMESPACE cxx23_expected::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cxx23_expected)

if(CXX23_EXPECTED_ENABLE_TESTS)
  enable_testing()
  add_subdirectory(unit_tests)
endif()
