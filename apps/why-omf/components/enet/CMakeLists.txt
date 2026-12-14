# ENet (MIT, enet/LICENSE): reliable UDP, for OpenOMF's network play. Built for lwIP's BSD sockets.
set(E ${CMAKE_CURRENT_LIST_DIR}/enet)
if(NOT EXISTS ${E}/host.c)
    message(FATAL_ERROR "enet is missing. Run: git submodule update --init apps/why-omf/components/enet/enet")
endif()
idf_component_register(
    SRCS ${E}/callbacks.c ${E}/compress.c ${E}/host.c ${E}/list.c ${E}/packet.c ${E}/peer.c ${E}/protocol.c ${E}/unix.c
    INCLUDE_DIRS enet/include
    PRIV_REQUIRES lwip)
target_compile_definitions(${COMPONENT_LIB} PRIVATE HAS_FCNTL=1 HAS_SOCKLEN_T=1 HAS_GETADDRINFO=1
    HAS_INET_PTON=1 HAS_INET_NTOP=1)
target_compile_options(${COMPONENT_LIB} PRIVATE -w -O2 -include ${CMAKE_CURRENT_LIST_DIR}/port/enet_lwip.h)
