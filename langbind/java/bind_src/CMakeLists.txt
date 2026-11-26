set(JAVA_HOME $ENV{JAVA_HOME})

include_directories( #引入的头文件位置
	include
	${JAVA_HOME}/include
	${JAVA_HOME}/include/win32
    ${CMAKE_SOURCE_DIR}/
)

#arrops配置

add_library(arrops_jni SHARED arrops/arrop_tojava.c arrops/array_javahandle_def.c)

#多线程
target_compile_definitions(arrops_jni PRIVATE MULTI_PROCESS)
target_link_libraries(arrops_jni PRIVATE arrop_mt)
#一般计算
target_link_libraries(arrops_jni PRIVATE arrop_basic)

#core(待开发)