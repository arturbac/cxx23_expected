# Installs the build into a directory of the build and checks that the installation has the header, the files of the
# CMake package, with STATIC the archive of the library, and no file of ut-ext: the unit tests take ut-ext with
# EXCLUDE_FROM_ALL, so cmake --install leaves it out.
# -DBUILD_DIR=<build directory> -DPREFIX=<directory for the installation> [-DCONFIG=<configuration>] [-DSTATIC=ON|OFF]
foreach(variable BUILD_DIR PREFIX)
  # an empty value is refused too: file(REMOVE_RECURSE) below needs the directory of the installation
  if("${${variable}}" STREQUAL "")
    message(FATAL_ERROR "check_install.cmake: -D${variable}= is missing")
  endif()
endforeach()

# a build of one configuration without CMAKE_BUILD_TYPE has an empty configuration
set(config_option)
if(CONFIG)
  set(config_option --config ${CONFIG})
endif()

file(REMOVE_RECURSE ${PREFIX})
execute_process(
  COMMAND ${CMAKE_COMMAND} --install ${BUILD_DIR} --prefix ${PREFIX} ${config_option}
  OUTPUT_VARIABLE install_output
  ERROR_VARIABLE install_output
  RESULT_VARIABLE install_result)
if(NOT
   install_result
   EQUAL
   0)
  message(FATAL_ERROR "check_install.cmake: cmake --install ended with ${install_result}\n${install_output}")
endif()

if(NOT EXISTS ${PREFIX}/include/cxx23/expected.h)
  message(FATAL_ERROR "check_install.cmake: include/cxx23/expected.h is not installed\n${install_output}")
endif()

# the directory of the libraries depends on the platform (lib, lib64): the pattern lib*
foreach(package_file cxx23_expectedConfig.cmake cxx23_expectedConfigVersion.cmake cxx23_expectedTargets.cmake)
  file(GLOB matches ${PREFIX}/lib*/cmake/cxx23_expected/${package_file})
  if(NOT matches)
    message(FATAL_ERROR "check_install.cmake: ${package_file} of the CMake package is not installed\n${install_output}")
  endif()
endforeach()
if(STATIC)
  # libcxx23_expected.a with gcc and clang, cxx23_expected.lib with cl and clang-cl
  file(GLOB archives ${PREFIX}/lib*/libcxx23_expected.a ${PREFIX}/lib*/cxx23_expected.lib)
  if(NOT archives)
    message(FATAL_ERROR "check_install.cmake: the archive of the library is not installed\n${install_output}")
  endif()
endif()

file(
  GLOB_RECURSE installed
  RELATIVE ${PREFIX}
  ${PREFIX}/*)
set(from_ut_ext)
foreach(file IN LISTS installed)
  # ut-ext installed include/ut-<version>/, lib*/cmake/ut/, lib*/cmake/ut-<version>/ and libut.a
  if(file MATCHES "(^|/)(ut-[0-9]|ut/|boost/|libut\\.|ut\\.lib$)")
    list(APPEND from_ut_ext ${file})
  endif()
endforeach()
if(from_ut_ext)
  message(FATAL_ERROR "check_install.cmake: files of ut-ext installed: ${from_ut_ext}")
endif()
list(LENGTH installed installed_count)
message(STATUS "check_install.cmake: ${installed_count} files installed, none of ut-ext")
