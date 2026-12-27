#ifndef TEST_LIBMC_H
#define TEST_LIBMC_H
#define MC_TYPE_MC 0
#define MC_TYPE_PS2 2
#define MC_FORMATTED 1
#define MC_WAIT 1
#define sceMcResSucceed 0
#define sceMcResNoEntry -1
#define sceMcFileAttrWriteable 1
#define sceMcFileCreateFile 2
#define sceMcFileAttrReadable 4
int mcInit(int type);
int mcSync(int mode,int *cmd,int *result);
int mcGetInfo(int port,int slot,int *type,int *free,int *format);
int mcMkDir(int port,int slot,const char *name);
int mcOpen(int port,int slot,const char *name,int mode);
int mcClose(int fd);
int mcRead(int fd,void *buffer,int size);
int mcWrite(int fd,const void *buffer,int size);
#endif
