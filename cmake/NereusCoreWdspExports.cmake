# Give NereusCore.dll's import library the WDSP API on Windows (MSVC).
#
# CMake's WINDOWS_EXPORT_ALL_SYMBOLS scans only objects that belong to the
# target itself, so the symbols of the static wdsp_static library linked into
# NereusCore never reach NereusCore.lib.  A test or executable that calls WDSP
# directly then pulls its own copy of wdsp_static.lib, with its own ch[]/rxa[]
# state, while the Core's wrappers use the copy inside NereusCore.dll.
#
# NereusCore's generated pre-link step runs CMake's __create_def over the
# object list in objects.txt.  PRE_LINK commands run before that step, so
# adding the wdsp_static objects to the list here makes __create_def export
# WDSP through NereusCore as it already does on ELF/Mach-O platforms.
if(NOT DEFINED NEREUS_CORE_OBJECTS_FILE OR NOT EXISTS "${NEREUS_CORE_OBJECTS_FILE}")
    return()
endif()
if(NOT DEFINED NEREUS_WDSP_OBJECT_DIR OR NOT IS_DIRECTORY "${NEREUS_WDSP_OBJECT_DIR}")
    return()
endif()

file(STRINGS "${NEREUS_CORE_OBJECTS_FILE}" _nereus_existing)
file(GLOB _nereus_wdsp_objs "${NEREUS_WDSP_OBJECT_DIR}/*.obj")
set(_nereus_add)
foreach(_nereus_obj IN LISTS _nereus_wdsp_objs)
    file(TO_CMAKE_PATH "${_nereus_obj}" _nereus_norm)
    if(NOT _nereus_norm IN_LIST _nereus_existing)
        list(APPEND _nereus_add "${_nereus_norm}")
    endif()
endforeach()
if(_nereus_add)
    file(READ "${NEREUS_CORE_OBJECTS_FILE}" _nereus_raw)
    if(NOT _nereus_raw MATCHES "\n$")
        file(APPEND "${NEREUS_CORE_OBJECTS_FILE}" "\n")
    endif()
    foreach(_nereus_obj IN LISTS _nereus_add)
        file(APPEND "${NEREUS_CORE_OBJECTS_FILE}" "${_nereus_obj}\n")
    endforeach()
endif()
