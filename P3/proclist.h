#ifndef PROCLIST_H
#define PROCLIST_H

#include <sys/types.h>

int ProcListAdd(pid_t pid, char *const argv[]);
void ProcListPrint(void);
void ProcListDel(int del_term, int del_sig);
void ProcListClear(void);

int ValorSenal(const char *sen);
const char *NombreSenal(int sen);

#endif