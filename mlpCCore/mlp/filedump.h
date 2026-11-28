#ifndef _lmlp_fdump
#define _lmlp_fdump

#define lmlpBINMARK "lightmlp_model"
//in mlp.h, for shared library object independence
struct netLyrConf;
typedef struct netLyrConf netLyrConf;
#include <stdint.h>
#if defined(_WIN32) && defined(_MSC_VER)
#define DLLEXPORT _declspec(dllexport)
#else
#define DLLEXPORT
#endif

#define lmlp_DUMPBINHEADER_ERR -0x10

//Data problems for sperated malloc

#define lmlp_DUMPINFOW_ERR -0x21       //Weights
#define lmlp_DUMPINFOB_ERR -0x22       //Bias
#define lmlp_DUMPINFOD_ERR -0x23       //Description(struct lmlp_model_binlyrheaderdef)
//EOF for file closed unexcepted
#define lmlp_FILEIOERR -0x01           //read interrupted
#define lmlp_FILENOTEXIST -0x02        // contains file not exist in read-only mode or file creation failed with write mode
#define lmlp_FILEVERIFY_FAIL -0x11

int DLLEXPORT savemodel(const char *fname ,uint32_t lyrcnt ,const netLyrConf *modelsrc);

int64_t DLLEXPORT loadmodel(const char *fname, netLyrConf* *dstnet);

int DLLEXPORT dump_asCHeader(const char *fname, const char *modelname ,uint32_t lyrcnt ,const netLyrConf *modelsrc);

#endif 
