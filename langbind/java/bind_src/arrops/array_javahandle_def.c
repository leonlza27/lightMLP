#include "array_arr.h"
#include "../JavaBind_CustomConf.h"
#include "arr_jhandle_def.h"

static arr_jhandle *setup_jhandle(uint32_t len){
    arr_jhandle *handle = 0;
    //边界检查: 长度为0时直接拒绝分配(malloc(0) 返回值依实现而定, 空数组也无意义)
    if(len == 0) return 0;
    handle = (arr_jhandle*)malloc(sizeof(arr_jhandle));
    if(!handle) return 0;
    handle->data = (qfix*)malloc(sizeof(qfix) * len);
    if(!handle->data){
        free(handle);
        return 0;
    }
    handle->size = len;
    return handle;
}

static void cleanup_jhandle(arr_jhandle *handle){
    //边界检查: 句柄为0(未初始化或已释放)时直接返回, 避免空指针解引用
    if(!handle) return;
    free(handle->data);
    free(handle);
    //注: 原实现在 free(handle) 之后仍写 handle->size/handle, 属"释放后使用"的未定义行为且无任何效果, 予以移除
}

JNIEXPORT void JNICALL Java_array_arr_setup_1arr_1handle
  (JNIEnv *env, jobject jOb_this, jlong len){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    //边界检查: 长度必须落在 [1, UINT32_MAX] 内; jlong 为负或超出 uint32_t 范围时会截断成错误容量
    if(len <= 0 || (uint64_t)len > 0xFFFFFFFFu){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IllegalArgumentException"),"array length must be in range [1, 4294967295]");
        return;
    }

    arr_jhandle *arr = setup_jhandle((uint32_t)len);
    if(!arr){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"cannot alloc a handle from native");
        return;
    }
    
    jniops(env)SetLongField(env,jOb_this,binder_handle_memva_def,(jlong)arr);

}

JNIEXPORT void JNICALL Java_array_arr_cleanup
  (JNIEnv *env, jobject jOb_this){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arr = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);
    //边界检查: 句柄为0说明已释放/未创建, 跳过释放以保证重复调用 cleanup 安全
    if(arr){
        cleanup_jhandle(arr);
        jniops(env)SetLongField(env,jOb_this,binder_handle_memva_def,0);
    }
}

JNIEXPORT void JNICALL Java_array_arr_fromarray
  (JNIEnv *env, jobject jOb_this, jdoubleArray arrin){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);

    //边界检查: 原生句柄与源数组都必须有效, 否则取长度/解引用会崩溃
    if(!arrhandle){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr handle is null");
        return;
    }
    if(!arrin){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"source array is null");
        return;
    }

    size_t arrin_len = jniops(env)GetArrayLength(env, arrin);

    size_t effective_len = arrhandle->size > arrin_len? arrin_len : arrhandle->size;

    double *arrin_native = jniops(env)GetDoubleArrayElements(env, arrin, 0);

    //边界检查: 固定Java数组失败(返回NULL)时不再遍历, 避免空指针解引用
    if(!arrin_native){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/OutOfMemoryError"),"cannot pin java double array");
        return;
    }

    for(size_t i = 0; i < effective_len; i++){
        arrhandle->data[i] = float_to_qfix(arrin_native[i]);
    }

    jniops(env)ReleaseDoubleArrayElements(env, arrin, arrin_native, 0);
}

JNIEXPORT void JNICALL Java_array_arr_toarray
  (JNIEnv *env, jobject jOb_this, jdoubleArray arrin){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);

    //边界检查: 原生句柄与目标数组都必须有效, 否则取长度/解引用会崩溃
    if(!arrhandle){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr handle is null");
        return;
    }
    if(!arrin){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"destination array is null");
        return;
    }

    size_t arrin_len = jniops(env)GetArrayLength(env, arrin);

    size_t effective_len = arrhandle->size > arrin_len? arrin_len : arrhandle->size;

    double *arrin_native = jniops(env)GetDoubleArrayElements(env, arrin, 0);

    //边界检查: 固定Java数组失败(返回NULL)时不再遍历, 避免空指针解引用
    if(!arrin_native){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/OutOfMemoryError"),"cannot pin java double array");
        return;
    }

    for(size_t i = 0; i < effective_len; i++){
        arrin_native[i] = qfix_to_float64(arrhandle->data[i]);
    }

    jniops(env)ReleaseDoubleArrayElements(env, arrin, arrin_native, 0);
}

JNIEXPORT jlong JNICALL Java_array_arr_len
  (JNIEnv *env, jobject jOb_this){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);

    //边界检查: 句柄无效时报错返回, 避免解引用空指针
    if(!arrhandle){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr handle is null");
        return 0;
    }

    return arrhandle->size;
}

JNIEXPORT jdouble JNICALL Java_array_arr_item
  (JNIEnv *env, jobject jOb_this, jlong idx){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);

    //边界检查: 句柄无效时报错返回, 避免解引用空指针
    if(!arrhandle){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr handle is null");
        return 0.0f;
    }

    //边界检查: 索引须落在 [0, size); 修正原判断(idx==size 亦越界), 并同时拒绝负索引
    if(idx < 0 || (uint64_t)idx >= (uint64_t)arrhandle->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index out of range");
        return 0.0f;
    }

    return qfix_to_float64(arrhandle->data[idx]);
}

JNIEXPORT void JNICALL Java_array_arr_setitem
  (JNIEnv *env, jobject jOb_this, jlong idx, jdouble val_in){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);

    //边界检查: 句柄无效时报错返回, 避免解引用空指针
    if(!arrhandle){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/NullPointerException"),"arr handle is null");
        return;
    }

    //边界检查: 索引须落在 [0, size); 修正原判断(idx==size 亦越界), 并同时拒绝负索引
    if(idx < 0 || (uint64_t)idx >= (uint64_t)arrhandle->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index out of range");
        return;
    }

    arrhandle->data[idx] = float_to_qfix(val_in);
}