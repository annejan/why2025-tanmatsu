# Lua 5.4 (submodule lua/, tag v5.4.7) for CorsixTH. SPDX-License-Identifier: MIT
file(GLOB srcs ${CMAKE_CURRENT_SOURCE_DIR}/lua/l*.c)
list(FILTER srcs EXCLUDE REGEX "/(lua|luac|ltests)\\.c$")
idf_component_register(SRCS ${srcs} INCLUDE_DIRS lua)
# No warnings from upstream code.
target_compile_options(${COMPONENT_LIB} PRIVATE -w -O2)
# In C++ this toolchain's <limits.h> lacks LLONG_MAX, which luaconf.h needs; <climits> has it.
target_compile_options(${COMPONENT_LIB} INTERFACE $<$<COMPILE_LANGUAGE:CXX>:-include climits>)
