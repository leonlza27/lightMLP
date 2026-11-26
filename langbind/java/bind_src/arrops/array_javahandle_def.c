#include "array_arr.h"
#include "../JavaBind_CustomConf.h"

//用于给java用的qfix数组句柄
typedef struct arr_jhandle{
    qfix* data;
    uint32_t size;
}arr_jhandle;

static arr_jhandle *setup_jhandle(uint32_t len){
    arr_jhandle *handle = 0;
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
    free(handle->data);
    free(handle);
    handle->size = 0;
    handle = 0;
}

JNIEXPORT void JNICALL Java_array_arr_setup_1arr_1handle
  (JNIEnv *env, jobject jOb_this, jlong len){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arr = setup_jhandle(len);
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
    cleanup_jhandle(arr);
    jniops(env)SetLongField(env,jOb_this,binder_handle_memva_def,0);
}

JNIEXPORT void JNICALL Java_array_arr_fromarray
  (JNIEnv *env, jobject jOb_this, jdoubleArray arrin){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);
    size_t arrin_len = jniops(env)GetArrayLength(env, arrin);

    size_t effective_len = arrhandle->size > arrin_len? arrin_len : arrhandle->size;

    double *arrin_native = jniops(env)GetDoubleArrayElements(env, arrin, 0);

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
    size_t arrin_len = jniops(env)GetArrayLength(env, arrin);

    size_t effective_len = arrhandle->size > arrin_len? arrin_len : arrhandle->size;

    double *arrin_native = jniops(env)GetDoubleArrayElements(env, arrin, 0);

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

    return arrhandle->size;
}

JNIEXPORT jdouble JNICALL Java_array_arr_item
  (JNIEnv *env, jobject jOb_this, jlong idx){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);

    if(idx > arrhandle->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index value larger than capaciry");
        return 0.0f;
    }

    return qfix_to_float64(arrhandle->data[idx]);
}

JNIEXPORT void JNICALL Java_array_arr_setitem
  (JNIEnv *env, jobject jOb_this, jlong idx, jdouble val_in){
    jclass arrhandle_javadef = jniops(env)GetObjectClass(env, jOb_this);
    jfieldID binder_handle_memva_def = jniops(env)GetFieldID(env, arrhandle_javadef, "_handle", "J");

    arr_jhandle *arrhandle = (arr_jhandle*)jniops(env)GetLongField(env, jOb_this, binder_handle_memva_def);

    if(idx > arrhandle->size){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index value larger than capaciry");
        return;
    }

    arrhandle->data[idx] = float_to_qfix(val_in);
}