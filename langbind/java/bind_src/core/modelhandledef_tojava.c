#include "core_modelcfg.h"
#include "../JavaBind_CustomConf.h"
#include "mlpCCore/mlp/mlp.h"
#include "mlpCCore/mlp/filedump.h"
#include <string.h>

#define check_uint16(num) (0<=(num) && (num) < 0xFFFF)

typedef struct lyrconf_jhandle_native{
    uint32_t lyrs;
    netLyrConf *netlyrdef;
}lyrconf_jhanfle_native;

JNIEXPORT void JNICALL Java_core_modelcfg_setupmodel
  (JNIEnv *env, jobject jOb_this, jobjectArray defsrc){
    if(!defsrc){ //传进来null直接返回
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "modeldef array is needed for initlize model handle");
    }
    size_t len = jniops(env)GetArrayLength(env, defsrc);
    if(!len){   //空数组直接报错
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "modeldef array is needed for initlize model handle");
    }
    
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, jOb_this);
    jclass lyrdef_javahandle_def = jniops(env)GetObjectClass(env,jniops(env)GetObjectArrayElement(env,defsrc,0));

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    jfieldID lyrdef_jhandle_actp_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "actp_cva", "Z");
    jfieldID lyrdef_jhandle_indim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "indim", "I");
    jfieldID lyrdef_jhandle_outdim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "outdim", "I");
    jfieldID lyrdef_jhandle_dexa_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "dexa", "D");

    lyrconf_jhanfle_native *this_handle = (lyrconf_jhanfle_native*)malloc(sizeof(lyrconf_jhanfle_native));
    if(!this_handle){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model handle on native cannot be alloced");
    }

    size_t total_size = len * sizeof(netLyrConf);

    for(size_t i = 0; i < len; i++){
        jobject cur_lyrdef_jh = jniops(env)GetObjectArrayElement(env,defsrc, i);
        int32_t indi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_indim_memva_pos);
        int32_t outdi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_outdim_memva_pos);
        if(!check_uint16(indi) || !check_uint16(outdi)){
            jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "some of dim inputs below 0 or larger than 65535");
            goto err_alloc_lyrconf;
        }
        total_size += outdi * (indi + 1);
    }
    
    this_handle->netlyrdef = (netLyrConf*)malloc(total_size);
    if(!this_handle->netlyrdef){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model layers on native cannot be alloced");
        goto err_alloc_lyrconf;
    }
    char *wb_start = (char*)this_handle->netlyrdef + len * sizeof(netLyrConf);

    for(size_t i = 0; i < len; i++){
        jobject cur_lyrdef_jh = jniops(env)GetObjectArrayElement(env,defsrc, i);
        uint16_t indi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_indim_memva_pos);
        uint16_t outdi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_outdim_memva_pos);
        this_handle->netlyrdef[i].acTp = jniops(env)GetByteField(env, cur_lyrdef_jh, lyrdef_jhandle_actp_memva_pos);
        this_handle->netlyrdef[i].in_dim = indi;
        this_handle->netlyrdef[i].out_dim = outdi;
        this_handle->netlyrdef[i].dExtra = float_to_qfix(jniops(env)GetDoubleField(env,cur_lyrdef_jh, lyrdef_jhandle_dexa_memva_pos));
        this_handle->netlyrdef[i].weights = (qfix*)wb_start;
        wb_start += outdi * indi;
        this_handle->netlyrdef[i].bias = (qfix*)wb_start;
        wb_start += outdi;
    }

    this_handle->lyrs = len;

    jniops(env)SetLongField(env, jOb_this, modeldef_jhandle_handle_memva_pos, (jlong)this_handle);
    jniops(env)SetObjectField(env, jOb_this, modeldef_jhandle_arr_lyrdef_obref_memva_pos, defsrc);
    return;

    err_alloc_lyrconf:
    free(this_handle);
    
}

JNIEXPORT void JNICALL Java_core_modelcfg_cleanup
  (JNIEnv *env, jobject jOb_this){
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, jOb_this);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, jOb_this, modeldef_jhandle_handle_memva_pos);
    free(handle_this->netlyrdef);
    free(handle_this);
    jniops(env)SetLongField(env, jOb_this, modeldef_jhandle_handle_memva_pos, 0);
    jniops(env)SetObjectField(env, jOb_this, modeldef_jhandle_arr_lyrdef_obref_memva_pos, 0);
}

JNIEXPORT void JNICALL Java_core_modelcfg_write_1model_1values
  (JNIEnv *env, jclass _namespace, jobject mdef_jh, jlong idx, jdoubleArray arr_w_in, jdoubleArray arr_b_in){
    if(!arr_w_in && !arr_b_in) return;  //java侧w_values与b_values为可选参数,都为null时直接退出
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, mdef_jh, modeldef_jhandle_handle_memva_pos);
    if(idx >= handle_this->lyrs || idx < 0){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index out of range");
        return;
    }
    size_t b_size = handle_this->netlyrdef[idx].out_dim, w_size = b_size * handle_this->netlyrdef[idx].in_dim;
    if(arr_w_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_w_in);
        effective_size = effective_size > w_size ? w_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_w_in, 0);
        for(size_t i = 0; i < effective_size; i++) handle_this->netlyrdef[idx].weights[i] = float_to_qfix(arr_src[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_w_in, arr_src, 0);
    }
    if(arr_b_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_b_in);
        effective_size = effective_size > b_size ? b_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_b_in, 0);
        for(size_t i = 0; i < effective_size; i++) handle_this->netlyrdef[idx].bias[i] = float_to_qfix(arr_src[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_b_in, arr_src, 0);
    }
}

JNIEXPORT void JNICALL Java_core_modelcfg_dump_1model_1values
  (JNIEnv *env, jclass _namespace, jobject mdef_jh, jlong idx, jdoubleArray arr_w_in, jdoubleArray arr_b_in){
    if(!arr_w_in && !arr_b_in) return;  //java侧w_values与b_values为可选参数,都为null时直接退出
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, mdef_jh, modeldef_jhandle_handle_memva_pos);
    if(idx >= handle_this->lyrs || idx < 0){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index out of range");
        return;
    }
    size_t b_size = handle_this->netlyrdef[idx].out_dim, w_size = b_size * handle_this->netlyrdef[idx].in_dim;
    if(arr_w_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_w_in);
        effective_size = effective_size > w_size ? w_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_w_in, 0);
        for(size_t i = 0; i < effective_size; i++) arr_src[i] = qfix_to_float64(handle_this->netlyrdef[idx].weights[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_w_in, arr_src, 0);
    }
    if(arr_b_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_b_in);
        effective_size = effective_size > b_size ? b_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_b_in, 0);
        for(size_t i = 0; i < effective_size; i++) arr_src[i] = qfix_to_float64(handle_this->netlyrdef[idx].bias[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_b_in, arr_src, 0);
    }
}

JNIEXPORT jobjectArray JNICALL Java_core_modelcfg_dump_1model_1def
  (JNIEnv *env, jclass _namespace, jobject mdef_jh){
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    return jniops(env)GetObjectField(env, mdef_jh, modeldef_jhandle_arr_lyrdef_obref_memva_pos);
}

JNIEXPORT jobject JNICALL Java_core_modelcfg_read_1form_1file
  (JNIEnv *env, jclass _namespace, jstring binpath){
    netLyrConf *retob;
    int64_t resu = loadmodel(jniops(env)GetStringUTFChars(env, binpath, 0), &retob);
    if(resu < 0){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IOException"),"cannot read file");
        return 0;
    }

    jobject ret = jniops(env)AllocObject(env, _namespace);
    jclass lyrdef_javahandle_def = jniops(env)FindClass(env, "core/lyrdef");

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, _namespace, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, _namespace, "modeldef_src", "[Lcore/lyrdef;");

    jfieldID lyrdef_jhandle_actp_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "actp_cva", "Z");
    jfieldID lyrdef_jhandle_indim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "indim", "I");
    jfieldID lyrdef_jhandle_outdim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "outdim", "I");
    jfieldID lyrdef_jhandle_dexa_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "dexa", "D");

    jobjectArray new_netdef_java = jniops(env)NewObjectArray(env, resu, jniops(env)FindClass(env, "core/lyrdef"),0);
    for(size_t i = 0; i < resu; i++){
        netLyrConf *curlyr = &retob[i];
        jobject lyrdef_jhnew_cur = jniops(env)AllocObject(env, lyrdef_javahandle_def);
        jniops(env)SetByteField(env, lyrdef_jhnew_cur, lyrdef_jhandle_actp_memva_pos, curlyr->acTp);
        jniops(env)SetIntField(env, lyrdef_jhnew_cur, lyrdef_jhandle_indim_memva_pos, curlyr->in_dim);
        jniops(env)SetIntField(env, lyrdef_jhnew_cur, lyrdef_jhandle_outdim_memva_pos, curlyr->out_dim);
        jniops(env)SetDoubleField(env, lyrdef_jhnew_cur, lyrdef_jhandle_dexa_memva_pos, qfix_to_float(curlyr->dExtra));

        jniops(env)SetObjectArrayElement(env, new_netdef_java, i, lyrdef_jhnew_cur);
    }

    jniops(env)SetObjectField(env, ret, modeldef_jhandle_arr_lyrdef_obref_memva_pos, new_netdef_java);
    jniops(env)SetLongField(env, ret, modeldef_jhandle_handle_memva_pos, (jlong)retob);

    return ret;
}

JNIEXPORT void JNICALL Java_core_modelcfg_dump_1to_1file
  (JNIEnv *env, jclass _namespace, jobject mdef_jh, jstring filepathO, jstring typeO, jstring macroO){
    const char *filepath = jniops(env)GetStringUTFChars(env, filepathO, 0);
    const char *type = jniops(env)GetStringUTFChars(env, typeO, 0);
    const char *macro = jniops(env)GetStringUTFChars(env, macroO, 0);

    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, mdef_jh, modeldef_jhandle_handle_memva_pos);

    int resu = 0;

    if(strcmp(type, "csrc") == 0){
        resu = dump_asCHeader(filepath, macro, handle_this->lyrs, handle_this->netlyrdef);
    }else{
        resu = savemodel(filepath, handle_this->lyrs, handle_this->netlyrdef);
    }
}