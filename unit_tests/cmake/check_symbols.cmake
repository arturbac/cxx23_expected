# Checks with nm, in which file the vtable and the typeinfo of cxx23::bad_expected_access<void> have their definition.
# -DNM=<nm> -DEXPECT=defined|undefined -DFILES=<file|...>
# defined: a definition in one of the files; gcc emits the vtable of the explicit specialization as a weak symbol also
# in the translation unit of its key function, so a weak definition counts.
# undefined: no definition in any of the files, only references.
foreach(variable NM EXPECT FILES)
  if(NOT DEFINED ${variable})
    message(FATAL_ERROR "check_symbols.cmake: -D${variable}= is missing")
  endif()
endforeach()

set(symbols "vtable for cxx23::bad_expected_access<void>" "typeinfo for cxx23::bad_expected_access<void>")
string(
  REPLACE "|"
          ";"
          files
          "${FILES}")

foreach(symbol IN LISTS symbols)
  set(strong_in)
  set(weak_in)
  foreach(file IN LISTS files)
    execute_process(
      COMMAND ${NM} -C ${file}
      OUTPUT_VARIABLE nm_output
      RESULT_VARIABLE nm_result)
    if(NOT
       nm_result
       EQUAL
       0)
      message(FATAL_ERROR "check_symbols.cmake: ${NM} -C ${file} ended with ${nm_result}")
    endif()
    string(
      REPLACE "\n"
              ";"
              nm_lines
              "${nm_output}")
    foreach(line IN LISTS nm_lines)
      if(line MATCHES "^[0-9a-fA-F]* *([A-Za-z]) ${symbol}$")
        set(type ${CMAKE_MATCH_1})
        # U, v, w: only a reference (v and w are weak references without a definition); V, W, u: weak definition
        if(type MATCHES "^[VWu]$")
          list(APPEND weak_in ${file})
        elseif(NOT type MATCHES "^[Uvw]$")
          list(APPEND strong_in ${file})
        endif()
      endif()
    endforeach()
  endforeach()

  if(EXPECT STREQUAL "defined")
    if(NOT strong_in AND NOT weak_in)
      message(FATAL_ERROR "${symbol}: no definition in ${files}")
    endif()
    message(STATUS "${symbol}: defined in ${strong_in} ${weak_in}")
  elseif(EXPECT STREQUAL "undefined")
    if(strong_in OR weak_in)
      message(FATAL_ERROR "${symbol}: defined in ${strong_in} ${weak_in}")
    endif()
    message(STATUS "${symbol}: not defined in ${files}")
  else()
    message(FATAL_ERROR "check_symbols.cmake: EXPECT=${EXPECT}, expected defined or undefined")
  endif()
endforeach()
