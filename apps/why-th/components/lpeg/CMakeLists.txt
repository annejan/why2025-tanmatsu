# LPeg 1.1 (submodule lpeg/) for CorsixTH. SPDX-License-Identifier: MIT
file(GLOB srcs ${CMAKE_CURRENT_SOURCE_DIR}/lpeg/lp*.c)
idf_component_register(SRCS ${srcs} INCLUDE_DIRS lpeg REQUIRES lua)
target_compile_options(${COMPONENT_LIB} PRIVATE -w)
