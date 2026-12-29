project(expected_unit_tests LANGUAGES CXX)
include(${cxx23_expected_SOURCE_DIR}/cmake/get_cpm.cmake)
include(CheckCXXCompilerFlag)

if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "Clang")
  set(CXX23_EXPECTED_COMPILE_OPTIONS
      -Weverything
      -Werror
      -Wno-c++98-compat
      -Wno-c++98-compat-pedantic
      -Wno-pre-c++14-compat
      -Wno-pre-c++17-compat
      -Wno-pre-c++20-compat-pedantic
      -Wno-c++20-compat
      -Wno-unused-parameter
      -Wno-padded
      -Wno-unused-command-line-argument)
  check_cxx_compiler_flag(-Wunsafe-buffer-usage WUNSAFE_BUFFER_USAGE)
  if(WUNSAFE_BUFFER_USAGE)
    list(
      APPEND
      CXX23_EXPECTED_COMPILE_OPTIONS
      -Wunsafe-buffer-usage)
  endif()
  check_cxx_compiler_flag(-Wswitch-default WNO_SWITCH_DEFAULT)
  if(WNO_SWITCH_DEFAULT)
    list(
      APPEND
      CXX23_EXPECTED_COMPILE_OPTIONS
      -Wno-switch-default)
  endif()
endif()
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "GNU")
  set(CXX23_EXPECTED_COMPILE_OPTIONS
      -Wall
      -Wextra
      -Werror)
endif()

# ----------------------------------------------------------------
# boost-ext/ut
# ----------------------------------------------------------------
cpmaddpackage(
  ut
  GITHUB_REPOSITORY
  arturbac/ut-ext
  GIT_TAG
  master
  EXCLUDE_FROM_ALL
  YES)
# -Weverything is for the code of this library
set_target_properties(ut PROPERTIES SYSTEM ON)

add_custom_target(unit_tests)
add_library(cxx23_expected_ut_core)
target_sources(cxx23_expected_ut_core PRIVATE unit_test_core.cc)
target_link_libraries(cxx23_expected_ut_core PUBLIC cxx23_expected::cxx23_expected Boost::ut)
target_include_directories(cxx23_expected_ut_core PUBLIC ut_core)
target_compile_options(cxx23_expected_ut_core PUBLIC ${CXX23_EXPECTED_COMPILE_OPTIONS})
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "Clang"
   OR CMAKE_CXX_COMPILER_ID
      STREQUAL
      "AppleClang")
  target_compile_options(
    cxx23_expected_ut_core
    PUBLIC -Wno-disabled-macro-expansion
           -Wno-used-but-marked-unused
           -Wno-global-constructors
           -Wno-exit-time-destructors
           -Wno-ctad-maybe-unsupported
           -Wno-weak-vtables
           # clang-cl takes an option of the clang driver only behind /clang:
           $<IF:$<BOOL:${MSVC}>,/clang:-fconstexpr-backtrace-limit=0,-fconstexpr-backtrace-limit=0>
           -Wno-misleading-indentation
           # a copy that is not elided in a constexpr function of the tests
           -Wno-nrvo)
endif()
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "GNU")
  target_compile_options(
    cxx23_expected_ut_core
    PUBLIC -Wno-misleading-indentation
           -Wno-attributes
           -Wno-unused-parameter
           -Wno-unknown-pragmas)
endif()

function(add_unittest name)
  add_executable(${name})
  target_sources(${name} PRIVATE ${name}.cc)
  target_link_libraries(${name} PRIVATE cxx23_expected_ut_core)
  add_dependencies(unit_tests ${name})
  add_test(NAME ${name}_test COMMAND ${name})
endfunction()

add_unittest(expected_ut)
add_unittest(expected_conformance_ut)

# An ignored result has to give a warning of the compiler with every C++ library.
if(MSVC)
  add_library(compile_fail_expected_ignored OBJECT EXCLUDE_FROM_ALL compile_fail/expected_ignored.cc)
  target_include_directories(compile_fail_expected_ignored PRIVATE ${cxx23_expected_SOURCE_DIR}/include)
  target_compile_features(compile_fail_expected_ignored PRIVATE cxx_std_23)
  # The warnings of an ignored result are errors here, so the object never exists and every run compiles the case again.
  target_compile_options(compile_fail_expected_ignored PRIVATE /WX)
  add_test(
    NAME expected_ignored
    COMMAND
      ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target compile_fail_expected_ignored --config $<CONFIG>)
  # one build at a time in the directory of the build, see add_compile_fail_test
  set_tests_properties(expected_ignored PROPERTIES RESOURCE_LOCK build_directory)
  set_tests_properties(expected_ignored PROPERTIES PASS_REGULAR_EXPRESSION
                                                    "expected_ignored\\.cc\\(9[,)][^\n]*nodiscard.*expected_ignored\\.cc\\(10[,)][^\n]*nodiscard")
else()
  separate_arguments(expected_compiler_flags NATIVE_COMMAND "${CMAKE_CXX_FLAGS}")
  add_test(
    NAME expected_ignored
    COMMAND
      ${CMAKE_CXX_COMPILER} ${expected_compiler_flags} -std=c++${CMAKE_CXX_STANDARD} -fsyntax-only
      -I${cxx23_expected_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/expected_ignored.cc)
  set_tests_properties(expected_ignored PROPERTIES PASS_REGULAR_EXPRESSION
                                                    "expected_ignored\\.cc:9:[^\n]*nodiscard.*expected_ignored\\.cc:10:[^\n]*nodiscard")
  if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_test(
      NAME expected_dangling
      COMMAND
        ${CMAKE_CXX_COMPILER} ${expected_compiler_flags} -std=c++${CMAKE_CXX_STANDARD} -fsyntax-only
        -I${cxx23_expected_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/expected_dangling.cc)
    set_tests_properties(expected_dangling PROPERTIES PASS_REGULAR_EXPRESSION
                                                      "expected_dangling\\.cc:8:[^\n]*temporary.*expected_dangling\\.cc:9:[^\n]*temporary")
    # the tests above build with -Wno-weak-vtables, this one checks the pragma of expected.h without it
    add_test(
      NAME expected_weak_vtables
      COMMAND
        ${CMAKE_CXX_COMPILER} ${expected_compiler_flags} -std=c++${CMAKE_CXX_STANDARD} -fsyntax-only
        -Werror=weak-vtables -I${cxx23_expected_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/compile_pass/expected_weak_vtables.cc)
    # the declaration of the static library has an out-of-line key function, so no pragma is needed there
    add_test(
      NAME expected_weak_vtables_static
      COMMAND
        ${CMAKE_CXX_COMPILER} ${expected_compiler_flags} -std=c++${CMAKE_CXX_STANDARD} -fsyntax-only
        -Werror=weak-vtables -DCXX23_EXPECTED_STATIC_LIBRARY -I${cxx23_expected_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/compile_pass/expected_weak_vtables.cc)
  endif()
endif()

# A wrong use of the class has to stop the compilation with the text of its static_assert.
function(add_compile_fail_test name text)
  if(MSVC)
    add_library(compile_fail_${name} OBJECT EXCLUDE_FROM_ALL compile_fail/${name}.cc)
    target_include_directories(compile_fail_${name} PRIVATE ${cxx23_expected_SOURCE_DIR}/include)
    target_compile_features(compile_fail_${name} PRIVATE cxx_std_23)
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target compile_fail_${name}
                                  --config $<CONFIG>)
    set_tests_properties(${name} PROPERTIES RESOURCE_LOCK build_directory)
  else()
    add_test(
      NAME ${name}
      COMMAND
        ${CMAKE_CXX_COMPILER} ${expected_compiler_flags} -std=c++${CMAKE_CXX_STANDARD} -fsyntax-only
        -I${cxx23_expected_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/${name}.cc)
  endif()
  set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${text}")
endfunction()

add_compile_fail_test(expected_void_error_type "not a valid type for expected error type")
add_compile_fail_test(expected_and_then_error_type
                      "the function of and_then returns an expected with the same error type")
add_compile_fail_test(expected_or_else_result_type "the function of or_else returns an expected")

# Every header compiles alone: it includes everything that it uses. One source with one include per header.
add_library(cxx23_expected_headers_alone OBJECT)
foreach(header IN LISTS CXX23_EXPECTED_HEADERS)
  string(
    MAKE_C_IDENTIFIER
    "${header}"
    header_id)
  set(header_source ${CMAKE_CURRENT_BINARY_DIR}/headers_alone/${header_id}.cc)
  file(
    CONFIGURE
    OUTPUT
    ${header_source}
    CONTENT
    "#include <${header}>\n")
  target_sources(cxx23_expected_headers_alone PRIVATE ${header_source})
endforeach()
target_link_libraries(cxx23_expected_headers_alone PRIVATE cxx23_expected::cxx23_expected)
target_compile_options(cxx23_expected_headers_alone PRIVATE ${CXX23_EXPECTED_COMPILE_OPTIONS})
add_dependencies(unit_tests cxx23_expected_headers_alone)

# The static library (option CXX23_EXPECTED_STATIC) has, with the Itanium ABI (clang, gcc), the only definition of the
# vtable and the typeinfo of bad_expected_access<void>; a translation unit of a user that throws and catches
# bad_expected_access<E> has only references to them. Header-only: every such translation unit has a weak copy. The
# MSVC ABI has no key function and keeps the vftable, the RTTI and the deleting destructor in the translation unit, so
# the test is not for MSVC.
add_library(cxx23_expected_vtable_user OBJECT compile_pass/expected_vtable_user.cc)
target_link_libraries(cxx23_expected_vtable_user PRIVATE cxx23_expected::cxx23_expected)
target_compile_options(cxx23_expected_vtable_user PRIVATE ${CXX23_EXPECTED_COMPILE_OPTIONS})
add_dependencies(unit_tests cxx23_expected_vtable_user)
if(CXX23_EXPECTED_STATIC)
  # the source of the library with the same warnings as the tests
  target_compile_options(cxx23_expected PRIVATE ${CXX23_EXPECTED_COMPILE_OPTIONS})
  if(NOT MSVC AND CMAKE_NM)
    add_test(
      NAME expected_static_symbols_library
      COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DEXPECT=defined -DFILES=$<TARGET_FILE:cxx23_expected> -P
              ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_symbols.cmake)
    add_test(
      NAME expected_static_symbols_user
      COMMAND
        ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DEXPECT=undefined
        "-DFILES=$<JOIN:$<TARGET_OBJECTS:cxx23_expected_vtable_user>,|>" -P
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_symbols.cmake)
  else()
    message(STATUS "cxx23_expected: the tests of the symbols of the static library are skipped (MSVC or no nm)")
  endif()
endif()

# cmake --install installs only the library: ut-ext of the unit tests stays out. The build directory of cxx23_expected,
# not of the top project: in a parent project the installation of the parent is not part of this test.
add_test(
  NAME expected_install
  COMMAND
    ${CMAKE_COMMAND} -DBUILD_DIR=${cxx23_expected_BINARY_DIR} -DPREFIX=${CMAKE_CURRENT_BINARY_DIR}/install_test
    -DCONFIG=$<CONFIG> -DSTATIC=${CXX23_EXPECTED_STATIC} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_install.cmake)
