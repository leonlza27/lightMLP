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
add_library(core_jni SHARED core/modelhandledef_tojava.c) #TIP:现阶段只有对modldef_handle的测试,无多线程配置
#loadmodel/savemodel/dump_asCHeader由模型文件导出库lmlp_fioop提供
target_link_libraries(core_jni PRIVATE lmlp_fioop)
#绑定源码经JavaBind_CustomConf.h先于mlp.h包含了qfix_op.h, 使builtin_ac_callback.h内
#`#define exp_qf_needed`+二次包含不再展开, 需在此预定义该宏以获得exp_qfix声明
target_compile_definitions(core_jni PRIVATE exp_qf_needed)

#core(待开发)