find_package(Python3 COMPONENTS Interpreter Development REQUIRED)

set(PYINCLUDE $ENV{PYTHON_INCLUDE})

message(STATUS "pyinclude ${PYINCLUDE}")

include_directories( #引入的头文件位置
	include
	${PYINCLUDE}
    ${CMAKE_SOURCE_DIR}/
)

#配置得分两版
#单线程
add_library(core SHARED pyinclude_entry.c normal/arrop_topy.c)
target_link_libraries(core PRIVATE lmlpcore_basic arrop_basic)

#多线程,得开-MULTI_PROCESS宏
add_library(core_mt SHARED pyinclude_entry.c normal/arrop_topy.c multi_processed/arrop_topy.c)
target_compile_definitions(core PRIVATE MULTI_PROCESS)
target_link_libraries(core PRIVATE lmlpcore_mt arrop_mt)