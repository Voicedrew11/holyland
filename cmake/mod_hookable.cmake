# Mods' side of the game's code (docs/port/MODDING.md, "Hooks" and "Stability"), run at configure on the patched
# copy of the decomp before it is compiled.
#
# Every function of the game's code can be hooked. A hook writes over the function's start (port/platform/mod_hooks.c),
# so a call the compiler inlined, or sent to a copy it specialised, would never reach it: the game's code is compiled
# with KF4_HOOK_EVERY_CALL_FLAGS (CMakeLists.txt: no function inlined unless declared inline, and on gcc none of the
# cross-function changes noipa stops).
#
# kf4_mods_unstatic: a mod finds a function by name, from the program's exports, which have no static functions; and
# the compiler may change a static function's parameters, since it sees every call. So the game's static functions
# are made exported, in the patched copy: `static` taken off each file-scope function's definition and declarations.
# Left static, and not hookable: the `static inline` helpers the patches add (wrap_angle: the game inlined those too),
# which the compiler still inlines, and a static name two files define (a helper a patch copied; the configure's log
# names them).
#
# kf4_mods_game_interface: the game's interface for mods, as one ID: a hash of the game's headers (patched), every
# function's prototype (any can be hooked) and the RmlUi version a plugin's C++ is built against. A plugin carries the
# ID it was built with (modding/holyland_mod.cmake); Holyland warns when it differs. modding/game_interface.txt holds
# the ID as last accepted: the mods_game_interface test fails when the build's differs, so a change that can break
# mods is seen.

# a file-scope static function's declaration or definition: `static`, its type, its name, then '(' (a variable's
# name is never followed by one)
set(KF4_MOD_STATIC_FUNCTION "\nstatic ([A-Za-z_][A-Za-z0-9_ \t*]*[ *])([A-Za-z_][A-Za-z0-9_]*)\\(")

# the static functions a file defines or declares, each once
function(kf4_mods_static_names text out_var)
    string(REGEX MATCHALL "${KF4_MOD_STATIC_FUNCTION}" found "\n${text}")
    set(names)
    foreach(match IN LISTS found)
        string(REGEX REPLACE "${KF4_MOD_STATIC_FUNCTION}" "\\1" type "${match}")
        string(REGEX REPLACE "${KF4_MOD_STATIC_FUNCTION}" "\\2" name "${match}")
        if(NOT type MATCHES "^inline[ \t]")
            list(APPEND names ${name})
        endif()
    endforeach()
    list(REMOVE_DUPLICATES names)
    set(${out_var} ${names} PARENT_SCOPE)
endfunction()

# A name two files define static (a helper a patch copied) would be defined twice once exported: it stays static
# in both, and can't be hooked.
function(kf4_mods_unstatic game_dir)
    file(GLOB_RECURSE sources ${game_dir}/*.c)
    set(all)
    foreach(source IN LISTS sources)
        file(READ ${source} text)
        kf4_mods_static_names("${text}" names)
        list(APPEND all ${names})
    endforeach()
    list(SORT all)
    set(previous "")
    set(twice)
    foreach(name IN LISTS all)
        if(name STREQUAL previous)
            list(APPEND twice ${name})
        endif()
        set(previous ${name})
    endforeach()
    foreach(source IN LISTS sources)
        file(READ ${source} text)
        kf4_mods_static_names("${text}" names)
        if(NOT names)
            continue()
        endif()
        set(text "\n${text}")
        foreach(name IN LISTS names)
            if(NOT name IN_LIST twice)
                string(REGEX REPLACE "\nstatic ([A-Za-z_][A-Za-z0-9_ \t*]*[ *]${name}\\()" "\n\\1" text "${text}")
            endif()
        endforeach()
        string(SUBSTRING "${text}" 1 -1 text)
        file(WRITE ${source} "${text}")
    endforeach()
    list(REMOVE_DUPLICATES twice)
    if(twice)
        message(STATUS "Mods: static in more than one game file, so not hookable: ${twice}")
    endif()
endfunction()

function(kf4_mods_game_interface game_dir rmlui_file out_var)
    file(GLOB_RECURSE headers RELATIVE ${game_dir} ${game_dir}/*.h)
    list(SORT headers)
    set(all "")
    foreach(header IN LISTS headers)
        file(READ ${game_dir}/${header} text)
        string(APPEND all "== ${header}\n${text}")
    endforeach()
    # every function's definition line: its prototype (the decomp writes each on one line)
    file(GLOB_RECURSE sources RELATIVE ${game_dir} ${game_dir}/*.c)
    list(SORT sources)
    foreach(source IN LISTS sources)
        file(READ ${game_dir}/${source} text)
        string(REGEX MATCHALL "\n[A-Za-z_][A-Za-z0-9_ \t*]*[ *][A-Za-z_][A-Za-z0-9_]*\\([^\n;{}]*\\)[ \t]*{" protos
            "\n${text}")
        string(APPEND all "== ${source}\n${protos}\n")
    endforeach()
    file(READ ${rmlui_file} text)
    string(REGEX MATCH "RMLUI_VERSION=\\\\\"([^\\\\]*)\\\\\"" m "${text}")
    string(APPEND all "== rmlui ${CMAKE_MATCH_1}\n")
    string(REPLACE "\r" "" all "${all}") # (the same on a Windows checkout)
    string(SHA256 hash "${all}")
    string(SUBSTRING ${hash} 0 12 hash)
    set(${out_var} ${hash} PARENT_SCOPE)
endfunction()
