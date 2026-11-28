#include "array_ops.h"
#include "../JavaBind_CustomConf.h"
#include "arr_jhandle_def.h"
#include "mlpCCore/arrop/arrop.h"

#ifndef MULTI_PROCESS
#define MT_SUPPORT 0
#else
#define MT_SUPPORT 1
#endif

JNIEXPORT void JNICALL Java_array_ops_vadd
  (JNIEnv *env, jclass _namespace, jobject v1o, jobject v2o, jobject voo){
    //边界检查: 操作数对象均不能为null, 否则随后取类/字段会直接崩溃
    if(!v1o || !v2o || !voo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"operand arr object is null");
        return;
    }

    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, v1o);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");
    arr_jhandle *v1 = (arr_jhandle*)jniops(env)GetLongField(env,v1o,binder_handle_memva_def),
                *v2 = (arr_jhandle*)jniops(env)GetLongField(env,v2o,binder_handle_memva_def),
                *vo = (arr_jhandle*)jniops(env)GetLongField(env,voo,binder_handle_memva_def);

    //边界检查: 原生句柄必须有效(未构造或已cleanup时为0)
    if(!v1 || !v2 || !vo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr native handle is null");
        return;
    }
    //边界检查: 以 v1 的长度为准遍历, 需保证 in2/out 容量不小于 in1, 避免越界读写
    if(v2->size < v1->size || vo->size < v1->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"operand size mismatch");
        return;
    }

    //边界检查: usemt 为 array.ops 的静态字段, 必须直接以类句柄查询;
    //用 GetObjectClass 只会得到 java.lang.Class, 从而取不到 usemt 并导致崩溃
    jclass ops_namespace_javadef = _namespace;
    jfieldID mt_option_va_def = jniops(env)GetStaticFieldID(env,ops_namespace_javadef,"usemt","Z");

    //边界检查: usemt 字段缺失(字段ID为空)时清掉待抛异常并降级为单线程, 避免空ID解引用崩溃
    jboolean mt_option_in_java = 0;
    if(mt_option_va_def){
        mt_option_in_java = jniops(env)GetStaticBooleanField(env,ops_namespace_javadef,mt_option_va_def);
    }else{
        jniops(env)ExceptionClear(env);
    }

    if(MT_SUPPORT && mt_option_in_java){
        arr_add_mt(v1->data, v2->data, v1->size, vo->data);
    }else{
        arr_add(v1->data, v2->data, v1->size, vo->data);
    }
}

JNIEXPORT void JNICALL Java_array_ops_vsub
  (JNIEnv *env, jclass _namespace, jobject v1o, jobject v2o, jobject voo){
    //边界检查: 操作数对象均不能为null, 否则随后取类/字段会直接崩溃
    if(!v1o || !v2o || !voo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"operand arr object is null");
        return;
    }

    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, v1o);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");
    arr_jhandle *v1 = (arr_jhandle*)jniops(env)GetLongField(env,v1o,binder_handle_memva_def),
                *v2 = (arr_jhandle*)jniops(env)GetLongField(env,v2o,binder_handle_memva_def),
                *vo = (arr_jhandle*)jniops(env)GetLongField(env,voo,binder_handle_memva_def);

    //边界检查: 原生句柄必须有效(未构造或已cleanup时为0)
    if(!v1 || !v2 || !vo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr native handle is null");
        return;
    }
    //边界检查: 以 v1 的长度为准遍历, 需保证 in2/out 容量不小于 in1, 避免越界读写
    if(v2->size < v1->size || vo->size < v1->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"operand size mismatch");
        return;
    }

    //边界检查: usemt 为 array.ops 的静态字段, 必须直接以类句柄查询;
    //用 GetObjectClass 只会得到 java.lang.Class, 从而取不到 usemt 并导致崩溃
    jclass ops_namespace_javadef = _namespace;
    jfieldID mt_option_va_def = jniops(env)GetStaticFieldID(env,ops_namespace_javadef,"usemt","Z");

    //边界检查: usemt 字段缺失(字段ID为空)时清掉待抛异常并降级为单线程, 避免空ID解引用崩溃
    jboolean mt_option_in_java = 0;
    if(mt_option_va_def){
        mt_option_in_java = jniops(env)GetStaticBooleanField(env,ops_namespace_javadef,mt_option_va_def);
    }else{
        jniops(env)ExceptionClear(env);
    }

    if(MT_SUPPORT && mt_option_in_java){
        arr_sub_mt(v1->data, v2->data, v1->size, vo->data);
    }else{
        arr_sub(v1->data, v2->data, v1->size, vo->data);
    }
}

JNIEXPORT void JNICALL Java_array_ops_vscale
  (JNIEnv *env, jclass _namespace, jobject v1o, jdouble scale, jobject voo){
    //边界检查: 操作数对象均不能为null, 否则随后取类/字段会直接崩溃
    if(!v1o || !voo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"operand arr object is null");
        return;
    }

    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, v1o);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");
    arr_jhandle *v1 = (arr_jhandle*)jniops(env)GetLongField(env,v1o,binder_handle_memva_def),
                *vo = (arr_jhandle*)jniops(env)GetLongField(env,voo,binder_handle_memva_def);

    //边界检查: 原生句柄必须有效(未构造或已cleanup时为0)
    if(!v1 || !vo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr native handle is null");
        return;
    }
    //边界检查: 以 v1 的长度为准遍历, 需保证 out 容量不小于 in1, 避免越界写
    if(vo->size < v1->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"operand size mismatch");
        return;
    }

    //边界检查: usemt 为 array.ops 的静态字段, 必须直接以类句柄查询;
    //用 GetObjectClass 只会得到 java.lang.Class, 从而取不到 usemt 并导致崩溃
    jclass ops_namespace_javadef = _namespace;
    jfieldID mt_option_va_def = jniops(env)GetStaticFieldID(env,ops_namespace_javadef,"usemt","Z");

    //边界检查: usemt 字段缺失(字段ID为空)时清掉待抛异常并降级为单线程, 避免空ID解引用崩溃
    jboolean mt_option_in_java = 0;
    if(mt_option_va_def){
        mt_option_in_java = jniops(env)GetStaticBooleanField(env,ops_namespace_javadef,mt_option_va_def);
    }else{
        jniops(env)ExceptionClear(env);
    }

    if(MT_SUPPORT && mt_option_in_java){
        arr_scale_mt(v1->data, float_to_qfix(scale), v1->size, vo->data);
    }else{
        arr_scale(v1->data, float_to_qfix(scale), v1->size, vo->data);
    }
}

JNIEXPORT void JNICALL Java_array_ops_vmul
  (JNIEnv *env, jclass _namespace, jobject v1o, jobject v2o, jobject voo){
    //边界检查: 操作数对象均不能为null, 否则随后取类/字段会直接崩溃
    if(!v1o || !v2o || !voo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"operand arr object is null");
        return;
    }

    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, v1o);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");
    arr_jhandle *v1 = (arr_jhandle*)jniops(env)GetLongField(env,v1o,binder_handle_memva_def),
                *v2 = (arr_jhandle*)jniops(env)GetLongField(env,v2o,binder_handle_memva_def),
                *vo = (arr_jhandle*)jniops(env)GetLongField(env,voo,binder_handle_memva_def);

    //边界检查: 原生句柄必须有效(未构造或已cleanup时为0)
    if(!v1 || !v2 || !vo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr native handle is null");
        return;
    }
    //边界检查: 以 v1 的长度为准遍历, 需保证 in2/out 容量不小于 in1, 避免越界读写
    if(v2->size < v1->size || vo->size < v1->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"operand size mismatch");
        return;
    }

    //边界检查: usemt 为 array.ops 的静态字段, 必须直接以类句柄查询;
    //用 GetObjectClass 只会得到 java.lang.Class, 从而取不到 usemt 并导致崩溃
    jclass ops_namespace_javadef = _namespace;
    jfieldID mt_option_va_def = jniops(env)GetStaticFieldID(env,ops_namespace_javadef,"usemt","Z");

    //边界检查: usemt 字段缺失(字段ID为空)时清掉待抛异常并降级为单线程, 避免空ID解引用崩溃
    jboolean mt_option_in_java = 0;
    if(mt_option_va_def){
        mt_option_in_java = jniops(env)GetStaticBooleanField(env,ops_namespace_javadef,mt_option_va_def);
    }else{
        jniops(env)ExceptionClear(env);
    }

    if(MT_SUPPORT && mt_option_in_java){
        arr_emul_mt(v1->data, v2->data, v1->size, vo->data);
    }else{
        arr_emul(v1->data, v2->data, v1->size, vo->data);
    }
}

JNIEXPORT void JNICALL Java_array_ops_mmul
  (JNIEnv *env, jclass _namespace, jobject v1o, jobject v2o, jlong m, jlong k, jlong n, jobject voo){
    //边界检查: 操作数对象均不能为null, 否则随后取类/字段会直接崩溃
    if(!v1o || !v2o || !voo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"operand arr object is null");
        return;
    }

    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, v1o);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");
    arr_jhandle *v1 = (arr_jhandle*)jniops(env)GetLongField(env,v1o,binder_handle_memva_def),
                *v2 = (arr_jhandle*)jniops(env)GetLongField(env,v2o,binder_handle_memva_def),
                *vo = (arr_jhandle*)jniops(env)GetLongField(env,voo,binder_handle_memva_def);

    //边界检查: 原生句柄必须有效(未构造或已cleanup时为0)
    if(!v1 || !v2 || !vo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr native handle is null");
        return;
    }
    //边界检查: 维度必须非负且能放入 arr_mmul 形参(uint16_t), 否则会被截断后越界
    if(m < 0 || k < 0 || n < 0 || m > 0xFFFF || k > 0xFFFF || n > 0xFFFF){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"matrix dimension out of range [0, 65535]");
        return;
    }
    //边界检查: 输入/输出容量必须分别容纳 m*k、k*n、m*n 个元素
    if((uint64_t)v1->size < (uint64_t)m * (uint64_t)k ||
       (uint64_t)v2->size < (uint64_t)k * (uint64_t)n ||
       (uint64_t)vo->size < (uint64_t)m * (uint64_t)n){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"matrix dimension exceeds arr capacity");
        return;
    }

    //边界检查: usemt 为 array.ops 的静态字段, 必须直接以类句柄查询;
    //用 GetObjectClass 只会得到 java.lang.Class, 从而取不到 usemt 并导致崩溃
    jclass ops_namespace_javadef = _namespace;
    jfieldID mt_option_va_def = jniops(env)GetStaticFieldID(env,ops_namespace_javadef,"usemt","Z");

    //边界检查: usemt 字段缺失(字段ID为空)时清掉待抛异常并降级为单线程, 避免空ID解引用崩溃
    jboolean mt_option_in_java = 0;
    if(mt_option_va_def){
        mt_option_in_java = jniops(env)GetStaticBooleanField(env,ops_namespace_javadef,mt_option_va_def);
    }else{
        jniops(env)ExceptionClear(env);
    }

    if(MT_SUPPORT && mt_option_in_java){
        arr_mmul_mt(v1->data, v2->data, m, k, n, vo->data);
    }else{
        arr_mmul(v1->data, v2->data, m, k, n, vo->data);
    }
}

JNIEXPORT void JNICALL Java_array_ops_mtpose
  (JNIEnv *env, jclass _namespace, jobject v1o, jlong m, jlong n, jobject voo){
    //边界检查: 操作数对象均不能为null, 否则随后取类/字段会直接崩溃
    if(!v1o || !voo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"operand arr object is null");
        return;
    }

    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, v1o);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");
    arr_jhandle *v1 = (arr_jhandle*)jniops(env)GetLongField(env,v1o,binder_handle_memva_def),
                *vo = (arr_jhandle*)jniops(env)GetLongField(env,voo,binder_handle_memva_def);

    //边界检查: 原生句柄必须有效(未构造或已cleanup时为0)
    if(!v1 || !vo){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr native handle is null");
        return;
    }
    //边界检查: 维度必须非负且能放入 arr_mtpose 形参(uint16_t), 否则会被截断后越界
    if(m < 0 || n < 0 || m > 0xFFFF || n > 0xFFFF){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"matrix dimension out of range [0, 65535]");
        return;
    }
    //边界检查: 输入/输出容量必须容纳 m*n 个元素
    if((uint64_t)v1->size < (uint64_t)m * (uint64_t)n ||
       (uint64_t)vo->size < (uint64_t)m * (uint64_t)n){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"matrix dimension exceeds arr capacity");
        return;
    }

    //边界检查: usemt 为 array.ops 的静态字段, 必须直接以类句柄查询;
    //用 GetObjectClass 只会得到 java.lang.Class, 从而取不到 usemt 并导致崩溃
    jclass ops_namespace_javadef = _namespace;
    jfieldID mt_option_va_def = jniops(env)GetStaticFieldID(env,ops_namespace_javadef,"usemt","Z");

    //边界检查: usemt 字段缺失(字段ID为空)时清掉待抛异常并降级为单线程, 避免空ID解引用崩溃
    jboolean mt_option_in_java = 0;
    if(mt_option_va_def){
        mt_option_in_java = jniops(env)GetStaticBooleanField(env,ops_namespace_javadef,mt_option_va_def);
    }else{
        jniops(env)ExceptionClear(env);
    }

    if(MT_SUPPORT && mt_option_in_java){
        arr_mtpose_mt(v1->data, m, n, vo->data);
    }else{
        arr_mtpose(v1->data, m, n, vo->data);
    }
    
}