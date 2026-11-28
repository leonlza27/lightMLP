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

//边界检查辅助: read_form_file中途失败时释放loadmodel返回的模型内存, 防止泄漏
static void free_loaded_model(netLyrConf *net, int64_t lyrcnt){
    if(!net) return;
    for(int64_t i = 0; i < lyrcnt; i++){
        if(net[i].weights) free(net[i].weights);
        if(net[i].bias) free(net[i].bias);
    }
    free(net);
}

JNIEXPORT void JNICALL Java_core_modelcfg_setupmodel
  (JNIEnv *env, jobject jOb_this, jobjectArray defsrc){
    if(!defsrc){ //传进来null直接返回
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "modeldef array is needed for initlize model handle");
        return; //边界检查: 抛出异常后必须立刻返回, 否则随后对null数组取长度会崩溃
    }
    size_t len = jniops(env)GetArrayLength(env, defsrc);
    if(!len){   //空数组直接报错
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "modeldef array is needed for initlize model handle");
        return; //边界检查: 空数组同样在分配任何资源前返回
    }

    //边界检查: 首元素为null时GetObjectClass会收到null对象, 先行拦截
    jobject defsrc_first = jniops(env)GetObjectArrayElement(env,defsrc,0);
    if(!defsrc_first){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "modeldef array contains null layer definition");
        return;
    }

    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, jOb_this);
    jclass lyrdef_javahandle_def = jniops(env)GetObjectClass(env, defsrc_first);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    //边界检查修正: actp_cva在Java侧是byte字段, 字段签名须为"B"(原"Z"为boolean, 必然NoSuchFieldError)
    jfieldID lyrdef_jhandle_actp_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "actp_cva", "B");
    jfieldID lyrdef_jhandle_indim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "indim", "I");
    jfieldID lyrdef_jhandle_outdim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "outdim", "I");
    jfieldID lyrdef_jhandle_dexa_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "dexa", "D");

    //边界检查: GetFieldID失败(字段缺失/签名不符)返回null并挂起NoSuchFieldError, 直接使用空ID会崩溃
    if(!modeldef_jhandle_handle_memva_pos || !modeldef_jhandle_arr_lyrdef_obref_memva_pos ||
       !lyrdef_jhandle_actp_memva_pos || !lyrdef_jhandle_indim_memva_pos ||
       !lyrdef_jhandle_outdim_memva_pos || !lyrdef_jhandle_dexa_memva_pos){
        return;
    }

    lyrconf_jhanfle_native *this_handle = (lyrconf_jhanfle_native*)malloc(sizeof(lyrconf_jhanfle_native));
    //边界检查: 先将netlyrdef置空, 保证错误路径统一释放时不会free野指针
    if(this_handle) this_handle->netlyrdef = 0;
    if(!this_handle){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model handle on native cannot be alloced");
        return; //边界检查: 分配失败不能继续向下执行
    }

    size_t total_size = len * sizeof(netLyrConf);

    int32_t last = 0;
    for(size_t i = 0; i < len; i++){
        jobject cur_lyrdef_jh = jniops(env)GetObjectArrayElement(env,defsrc, i);
        //边界检查: 中间元素为null时直接取字段会崩溃
        if(!cur_lyrdef_jh){
            jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "modeldef array contains null layer definition");
            goto err_alloc_lyrconf;
        }
        int32_t indi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_indim_memva_pos);
        int32_t outdi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_outdim_memva_pos);
        if(!check_uint16(indi) || !check_uint16(outdi)){
            jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "some of dim inputs below 0 or larger than 65535");
            goto err_alloc_lyrconf;
        }
        if(i && indi != last){
            jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "layer config error: a layer's indim is not equal to the last's outdim");
            goto err_alloc_lyrconf;
        }
        //边界检查: outdi*(indi+1)按int32计算, 极限维度下乘积会溢出int(UB), 先行拦截; 同时保护total_size累加不回绕
        if(outdi > (0x7FFFFFFF / (indi + 1)) || (size_t)outdi * (size_t)(indi + 1) > (size_t)-1 - total_size){
            jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "model layer dims overflow the native weight buffer size");
            goto err_alloc_lyrconf;
        }
        //边界检查修正: 原式按"qfix个数"累加却直接当作字节数, 缺少sizeof(qfix)缩放,
        //导致arena比实际所需小4倍, 写权重/偏置时溢出malloc块践踏相邻堆内存
        total_size += outdi * (indi + 1) * sizeof(qfix);
    }
    
    this_handle->netlyrdef = (netLyrConf*)malloc(total_size);
    if(!this_handle->netlyrdef){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model layers on native cannot be alloced");
        goto err_alloc_lyrconf;
    }
    char *wb_start = (char*)this_handle->netlyrdef + len * sizeof(netLyrConf);

    for(size_t i = 0; i < len; i++){
        jobject cur_lyrdef_jh = jniops(env)GetObjectArrayElement(env,defsrc, i);
        //边界检查: 第二轮同样可能遇到null元素, 防御性拦截避免空对象取字段崩溃
        if(!cur_lyrdef_jh){
            jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "modeldef array contains null layer definition");
            goto err_alloc_lyrconf;
        }
        uint16_t indi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_indim_memva_pos);
        uint16_t outdi = jniops(env)GetIntField(env, cur_lyrdef_jh, lyrdef_jhandle_outdim_memva_pos);
        this_handle->netlyrdef[i].acTp = jniops(env)GetByteField(env, cur_lyrdef_jh, lyrdef_jhandle_actp_memva_pos);
        this_handle->netlyrdef[i].in_dim = indi;
        this_handle->netlyrdef[i].out_dim = outdi;
        this_handle->netlyrdef[i].dExtra = float_to_qfix(jniops(env)GetDoubleField(env,cur_lyrdef_jh, lyrdef_jhandle_dexa_memva_pos));
        this_handle->netlyrdef[i].weights = (qfix*)wb_start;
        //边界检查修正: 同total_size, 步进须按qfix字宽缩放, 否则各层权重/偏置区域重叠且越界
        wb_start += outdi * indi * sizeof(qfix);
        this_handle->netlyrdef[i].bias = (qfix*)wb_start;
        wb_start += outdi * sizeof(qfix);
    }

    this_handle->lyrs = len;

    jniops(env)SetLongField(env, jOb_this, modeldef_jhandle_handle_memva_pos, (jlong)this_handle);
    jniops(env)SetObjectField(env, jOb_this, modeldef_jhandle_arr_lyrdef_obref_memva_pos, defsrc);
    return;

    err_alloc_lyrconf:
    //边界检查: netlyrdef在分配前已置空, 此处统一释放两个块, 保证中途失败不泄漏(成功路径不会到达此处)
    free(this_handle->netlyrdef);
    free(this_handle);
    
}

JNIEXPORT void JNICALL Java_core_modelcfg_cleanup
  (JNIEnv *env, jobject jOb_this){
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, jOb_this);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    //边界检查: 字段ID获取失败时直接返回(异常已挂起), 避免空ID解引用
    if(!modeldef_jhandle_handle_memva_pos || !modeldef_jhandle_arr_lyrdef_obref_memva_pos) return;

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, jOb_this, modeldef_jhandle_handle_memva_pos);
    //边界检查: 句柄为0说明未构造或已cleanup, 跳过释放以保证重复调用cleanup安全
    if(handle_this){
        free(handle_this->netlyrdef);
        free(handle_this);
    }
    jniops(env)SetLongField(env, jOb_this, modeldef_jhandle_handle_memva_pos, 0);
    jniops(env)SetObjectField(env, jOb_this, modeldef_jhandle_arr_lyrdef_obref_memva_pos, 0);
}

JNIEXPORT void JNICALL Java_core_modelcfg_write_1model_1values
  (JNIEnv *env, jclass _namespace, jobject mdef_jh, jlong idx, jdoubleArray arr_w_in, jdoubleArray arr_b_in){
    if(!arr_w_in && !arr_b_in) return;  //java侧w_values与b_values为可选参数,都为null时直接退出
    //边界检查: 模型对象为null时GetObjectClass会收到null并崩溃
    if(!mdef_jh){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "modelcfg object is null");
        return;
    }
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    //边界检查: 字段ID获取失败时直接返回(异常已挂起), 避免空ID解引用
    if(!modeldef_jhandle_handle_memva_pos || !modeldef_jhandle_arr_lyrdef_obref_memva_pos) return;

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, mdef_jh, modeldef_jhandle_handle_memva_pos);
    //边界检查: 句柄为0说明未构造或已cleanup
    if(!handle_this){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model handle not initialized (or already cleaned)");
        return;
    }
    if(idx >= handle_this->lyrs || idx < 0){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index out of range");
        return;
    }
    //边界检查: out_dim*in_dim按int计算, 极限维度下乘积溢出int会使w_size变负并导致越界写, 先行拦截
    if(handle_this->netlyrdef[idx].in_dim > 0 && handle_this->netlyrdef[idx].out_dim > (0x7FFFFFFF / handle_this->netlyrdef[idx].in_dim)){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "model layer dims overflow the weight buffer size");
        return;
    }
    size_t b_size = handle_this->netlyrdef[idx].out_dim, w_size = b_size * handle_this->netlyrdef[idx].in_dim;
    if(arr_w_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_w_in);
        effective_size = effective_size > w_size ? w_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_w_in, 0);
        //边界检查: 取数组指针失败(JVM内存不足)返回null, 直接解引用会崩溃
        if(!arr_src) return;
        for(size_t i = 0; i < effective_size; i++) handle_this->netlyrdef[idx].weights[i] = float_to_qfix(arr_src[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_w_in, arr_src, 0);
    }
    if(arr_b_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_b_in);
        effective_size = effective_size > b_size ? b_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_b_in, 0);
        //边界检查: 取数组指针失败(JVM内存不足)返回null, 直接解引用会崩溃
        if(!arr_src) return;
        for(size_t i = 0; i < effective_size; i++) handle_this->netlyrdef[idx].bias[i] = float_to_qfix(arr_src[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_b_in, arr_src, 0);
    }
}

JNIEXPORT void JNICALL Java_core_modelcfg_dump_1model_1values
  (JNIEnv *env, jclass _namespace, jobject mdef_jh, jlong idx, jdoubleArray arr_w_in, jdoubleArray arr_b_in){
    if(!arr_w_in && !arr_b_in) return;  //java侧w_values与b_values为可选参数,都为null时直接退出
    //边界检查: 模型对象为null时GetObjectClass会收到null并崩溃
    if(!mdef_jh){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "modelcfg object is null");
        return;
    }
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");

    //边界检查: 字段ID获取失败时直接返回(异常已挂起), 避免空ID解引用
    if(!modeldef_jhandle_handle_memva_pos) return;

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, mdef_jh, modeldef_jhandle_handle_memva_pos);
    //边界检查: 句柄为0说明未构造或已cleanup
    if(!handle_this){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model handle not initialized (or already cleaned)");
        return;
    }
    if(idx >= handle_this->lyrs || idx < 0){
        jniops(env)ThrowNew(env,jniops(env)FindClass(env, "java/lang/IndexOutOfBoundsException"),"index out of range");
        return;
    }
    //边界检查: out_dim*in_dim按int计算, 极限维度下乘积溢出int会使w_size变负并导致越界读, 先行拦截
    if(handle_this->netlyrdef[idx].in_dim > 0 && handle_this->netlyrdef[idx].out_dim > (0x7FFFFFFF / handle_this->netlyrdef[idx].in_dim)){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "model layer dims overflow the weight buffer size");
        return;
    }
    size_t b_size = handle_this->netlyrdef[idx].out_dim, w_size = b_size * handle_this->netlyrdef[idx].in_dim;
    if(arr_w_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_w_in);
        effective_size = effective_size > w_size ? w_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_w_in, 0);
        //边界检查: 取数组指针失败(JVM内存不足)返回null, 直接解引用会崩溃
        if(!arr_src) return;
        for(size_t i = 0; i < effective_size; i++) arr_src[i] = qfix_to_float64(handle_this->netlyrdef[idx].weights[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_w_in, arr_src, 0);
    }
    if(arr_b_in){
        size_t effective_size = jniops(env)GetArrayLength(env, arr_b_in);
        effective_size = effective_size > b_size ? b_size : effective_size;
        double *arr_src = jniops(env)GetDoubleArrayElements(env, arr_b_in, 0);
        //边界检查: 取数组指针失败(JVM内存不足)返回null, 直接解引用会崩溃
        if(!arr_src) return;
        for(size_t i = 0; i < effective_size; i++) arr_src[i] = qfix_to_float64(handle_this->netlyrdef[idx].bias[i]);
        jniops(env)ReleaseDoubleArrayElements(env, arr_b_in, arr_src, 0);
    }
}

JNIEXPORT jobjectArray JNICALL Java_core_modelcfg_dump_1model_1def
  (JNIEnv *env, jclass _namespace, jobject mdef_jh){
    //边界检查: 模型对象为null时GetObjectClass会收到null并崩溃
    if(!mdef_jh){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "modelcfg object is null");
        return 0;
    }
    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_src", "[Lcore/lyrdef;");

    //边界检查: 字段ID获取失败时直接返回null(异常已挂起), 避免空ID解引用
    if(!modeldef_jhandle_arr_lyrdef_obref_memva_pos) return 0;

    return jniops(env)GetObjectField(env, mdef_jh, modeldef_jhandle_arr_lyrdef_obref_memva_pos);
}

JNIEXPORT jobject JNICALL Java_core_modelcfg_read_1form_1file
  (JNIEnv *env, jclass _namespace, jstring binpath){
    netLyrConf *retob;
    //边界检查: 路径为null时GetStringUTFChars会收到null并崩溃, 先行拦截
    if(!binpath){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "model binpath is needed");
        return 0;
    }
    const char *binpath_c = jniops(env)GetStringUTFChars(env, binpath, 0);
    //边界检查: 取UTF字符失败(JVM内存不足)返回null, 不能把null交给loadmodel
    if(!binpath_c) return 0;
    int64_t resu = loadmodel(binpath_c, &retob);
    jniops(env)ReleaseStringUTFChars(env, binpath, binpath_c);
    if(resu < 0){
        //边界检查修正: IOException在java.io包, 原"java/lang/IOException"类名错误,
        //FindClass必然失败返回null, ThrowNew收到null类对象会让JVM崩溃
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/io/IOException"),"cannot read file");
        return 0;
    }
    //边界检查: 层数超出jint范围时NewObjectArray长度会被截断成负数, 先行拦截
    if(resu > 0x7FFFFFFF){
        free_loaded_model(retob, resu);
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "model layer count is too large");
        return 0;
    }

    jobject ret = jniops(env)AllocObject(env, _namespace);
    //边界检查: 分配Java对象失败(内存不足)返回null, 直接Set字段会崩溃
    if(!ret){
        free_loaded_model(retob, resu);
        return 0;
    }
    jclass lyrdef_javahandle_def = jniops(env)FindClass(env, "core/lyrdef");
    //边界检查: 类查找失败(异常已挂起)时释放已载入模型并返回
    if(!lyrdef_javahandle_def){
        free_loaded_model(retob, resu);
        return 0;
    }

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, _namespace, "modeldef_handle", "J");
    jfieldID modeldef_jhandle_arr_lyrdef_obref_memva_pos = jniops(env)GetFieldID(env, _namespace, "modeldef_src", "[Lcore/lyrdef;");

    //边界检查修正: actp_cva在Java侧是byte字段, 字段签名须为"B"(原"Z"为boolean, 必然NoSuchFieldError)
    jfieldID lyrdef_jhandle_actp_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "actp_cva", "B");
    jfieldID lyrdef_jhandle_indim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "indim", "I");
    jfieldID lyrdef_jhandle_outdim_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "outdim", "I");
    jfieldID lyrdef_jhandle_dexa_memva_pos = jniops(env)GetFieldID(env, lyrdef_javahandle_def, "dexa", "D");

    //边界检查: 字段ID获取失败时释放已载入模型并返回(异常已挂起)
    if(!modeldef_jhandle_handle_memva_pos || !modeldef_jhandle_arr_lyrdef_obref_memva_pos ||
       !lyrdef_jhandle_actp_memva_pos || !lyrdef_jhandle_indim_memva_pos ||
       !lyrdef_jhandle_outdim_memva_pos || !lyrdef_jhandle_dexa_memva_pos){
        free_loaded_model(retob, resu);
        return 0;
    }

    jobjectArray new_netdef_java = jniops(env)NewObjectArray(env, resu, jniops(env)FindClass(env, "core/lyrdef"),0);
    //边界检查: 数组分配失败(内存不足/类查找失败)时释放已载入模型并返回
    if(!new_netdef_java){
        free_loaded_model(retob, resu);
        return 0;
    }
    for(size_t i = 0; i < resu; i++){
        netLyrConf *curlyr = &retob[i];
        jobject lyrdef_jhnew_cur = jniops(env)AllocObject(env, lyrdef_javahandle_def);
        //边界检查: 元素对象分配失败(内存不足)时释放已载入模型并返回
        if(!lyrdef_jhnew_cur){
            free_loaded_model(retob, resu);
            return 0;
        }
        jniops(env)SetByteField(env, lyrdef_jhnew_cur, lyrdef_jhandle_actp_memva_pos, curlyr->acTp);
        jniops(env)SetIntField(env, lyrdef_jhnew_cur, lyrdef_jhandle_indim_memva_pos, curlyr->in_dim);
        jniops(env)SetIntField(env, lyrdef_jhnew_cur, lyrdef_jhandle_outdim_memva_pos, curlyr->out_dim);
        jniops(env)SetDoubleField(env, lyrdef_jhnew_cur, lyrdef_jhandle_dexa_memva_pos, qfix_to_float(curlyr->dExtra));

        jniops(env)SetObjectArrayElement(env, new_netdef_java, i, lyrdef_jhnew_cur);
    }

    //边界检查修正: 句柄必须是与cleanup/write/dump一致的lyrconf_jhanfle_native包装结构,
    //原实现直接存裸netLyrConf数组, 读取方按包装结构解读会得到垃圾lyrs与野指针(甚至free野指针破坏堆)
    lyrconf_jhanfle_native *loaded_handle = (lyrconf_jhanfle_native*)malloc(sizeof(lyrconf_jhanfle_native));
    if(!loaded_handle){
        free_loaded_model(retob, resu);
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model handle on native cannot be alloced");
        return 0;
    }
    loaded_handle->lyrs = (uint32_t)resu;
    loaded_handle->netlyrdef = retob;

    jniops(env)SetObjectField(env, ret, modeldef_jhandle_arr_lyrdef_obref_memva_pos, new_netdef_java);
    jniops(env)SetLongField(env, ret, modeldef_jhandle_handle_memva_pos, (jlong)loaded_handle);

    return ret;
}

JNIEXPORT void JNICALL Java_core_modelcfg_dump_1to_1file
  (JNIEnv *env, jclass _namespace, jobject mdef_jh, jstring filepathO, jstring typeO, jstring macroO){
    //边界检查: 字符串参数为null时GetStringUTFChars会收到null并崩溃(macro虽仅csrc导出使用, 但为保持取串顺序统一, 三者均不可为null)
    if(!filepathO || !typeO || !macroO){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/IllegalArgumentException"), "filepath, type and macro are all needed");
        return;
    }
    const char *filepath = jniops(env)GetStringUTFChars(env, filepathO, 0);
    const char *type = jniops(env)GetStringUTFChars(env, typeO, 0);
    const char *macro = jniops(env)GetStringUTFChars(env, macroO, 0);
    //边界检查: 取UTF字符失败(JVM内存不足)返回null, strcmp(NULL,...)会崩溃
    if(!filepath || !type || !macro){
        if(filepath) jniops(env)ReleaseStringUTFChars(env, filepathO, filepath);
        if(type) jniops(env)ReleaseStringUTFChars(env, typeO, type);
        if(macro) jniops(env)ReleaseStringUTFChars(env, macroO, macro);
        return;
    }

    //边界检查: 模型对象为null时GetObjectClass会收到null并崩溃
    if(!mdef_jh){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "modelcfg object is null");
        jniops(env)ReleaseStringUTFChars(env, filepathO, filepath);
        jniops(env)ReleaseStringUTFChars(env, typeO, type);
        jniops(env)ReleaseStringUTFChars(env, macroO, macro);
        return;
    }

    jclass modeldef_javahandle_tpdef = jniops(env)GetObjectClass(env, mdef_jh);

    jfieldID modeldef_jhandle_handle_memva_pos = jniops(env)GetFieldID(env, modeldef_javahandle_tpdef, "modeldef_handle", "J");

    //边界检查: 字段ID获取失败时直接返回(异常已挂起), 避免空ID解引用
    if(!modeldef_jhandle_handle_memva_pos){
        jniops(env)ReleaseStringUTFChars(env, filepathO, filepath);
        jniops(env)ReleaseStringUTFChars(env, typeO, type);
        jniops(env)ReleaseStringUTFChars(env, macroO, macro);
        return;
    }

    lyrconf_jhanfle_native *handle_this = (lyrconf_jhanfle_native*)jniops(env)GetLongField(env, mdef_jh, modeldef_jhandle_handle_memva_pos);

    //边界检查: 句柄为0说明未构造或已cleanup
    if(!handle_this){
        jniops(env)ThrowNew(env, jniops(env)FindClass(env, "java/lang/NullPointerException"), "model handle not initialized (or already cleaned)");
        jniops(env)ReleaseStringUTFChars(env, filepathO, filepath);
        jniops(env)ReleaseStringUTFChars(env, typeO, type);
        jniops(env)ReleaseStringUTFChars(env, macroO, macro);
        return;
    }

    int resu = 0;

    if(strcmp(type, "csrc") == 0){
        resu = dump_asCHeader(filepath, macro, handle_this->lyrs, handle_this->netlyrdef);
    }else{
        resu = savemodel(filepath, handle_this->lyrs, handle_this->netlyrdef);
    }

    //边界检查: 释放UTF字符避免泄漏
    jniops(env)ReleaseStringUTFChars(env, filepathO, filepath);
    jniops(env)ReleaseStringUTFChars(env, typeO, type);
    jniops(env)ReleaseStringUTFChars(env, macroO, macro);
}