#ifndef arr_jhandle_def
#define arr_jhandle_def

#include "mlpCCore/CustomConf.h"

//用于给java用的qfix数组句柄
typedef struct arr_jhandle{
    qfix* data;
    uint32_t size;
}arr_jhandle;

#endif