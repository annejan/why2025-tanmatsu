# LuaFileSystem 1.8 (submodule luafilesystem/) for CorsixTH. SPDX-License-Identifier: MIT
idf_component_register(SRCS luafilesystem/src/lfs.c lfs_esp.c INCLUDE_DIRS luafilesystem/src REQUIRES lua)
target_compile_options(${COMPONENT_LIB} PRIVATE -w)
