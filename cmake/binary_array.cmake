# A binary file as a C++ array the program carries: -DIN=<file> -DOUT=<file.cpp> -DNAME=<symbol>. Writes
# `extern const unsigned char NAME[]` and `extern const size_t NAME_size`, again whenever IN changes (the build's
# custom command). Used for port/gs/shared/full_letters.zst.
file(READ "${IN}" hex HEX)
string(LENGTH "${hex}" digits)
math(EXPR size "${digits} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
string(REGEX REPLACE "((0x[0-9a-f][0-9a-f],){32})" "\\1\n" bytes "${bytes}")
file(WRITE "${OUT}.new"
    "// Made by cmake/binary_array.cmake: do not edit\n"
    "#include <cstddef>\n"
    "extern const unsigned char ${NAME}[];\n"
    "extern const size_t ${NAME}_size;\n"
    "const unsigned char ${NAME}[] = {\n${bytes}0};\n"
    "const size_t ${NAME}_size = ${size};\n")
file(COPY_FILE "${OUT}.new" "${OUT}" ONLY_IF_DIFFERENT)
file(REMOVE "${OUT}.new")
