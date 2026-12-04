#include "proclist.h"

#include <errno.h>
#include <pwd.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef enum {
    PROC_ACTIVE,
    PROC_FINISHED,
    PROC_STOPPED,
    PROC_SIGNALED
} ProcStatus;

typedef struct ProcNode {
    pid_t pid;
    uid_t uid;
    time_t launch_time;
    ProcStatus status;
    int status_val;
    char *cmdline;
    struct ProcNode *next;
} ProcNode;

struct SEN {
    const char *nombre;
    int senal;
};

static struct SEN sigstrnum[] = {
    {"HUP", SIGHUP},
    {"INT", SIGINT},
    {"QUIT", SIGQUIT},
    {"ILL", SIGILL},
    {"TRAP", SIGTRAP},
    {"ABRT", SIGABRT},
#ifdef SIGIOT
    {"IOT", SIGIOT},
#endif
    {"BUS", SIGBUS},
    {"FPE", SIGFPE},
    {"KILL", SIGKILL},
    {"USR1", SIGUSR1},
    {"SEGV", SIGSEGV},
    {"USR2", SIGUSR2},
    {"PIPE", SIGPIPE},
    {"ALRM", SIGALRM},
    {"TERM", SIGTERM},
    {"CHLD", SIGCHLD},
    {"CONT", SIGCONT},
    {"STOP", SIGSTOP},
    {"TSTP", SIGTSTP},
    {"TTIN", SIGTTIN},
    {"TTOU", SIGTTOU},
    {"URG", SIGURG},
    {"XCPU", SIGXCPU},
    {"XFSZ", SIGXFSZ},
    {"VTALRM", SIGVTALRM},
    {"PROF", SIGPROF},
    {"WINCH", SIGWINCH},
    {"IO", SIGIO},
    {"SYS", SIGSYS},
#ifdef SIGPOLL
    {"POLL", SIGPOLL},
#endif
#ifdef SIGPWR
    {"PWR", SIGPWR},
#endif
#ifdef SIGEMT
    {"EMT", SIGEMT},
#endif
#ifdef SIGINFO
    {"INFO", SIGINFO},
#endif
#ifdef SIGSTKFLT
    {"STKFLT", SIGSTKFLT},
#endif
#ifdef SIGCLD
    {"CLD", SIGCLD},
#endif
#ifdef SIGLOST
    {"LOST", SIGLOST},
#endif
#ifdef SIGCANCEL
    {"CANCEL", SIGCANCEL},
#endif
#ifdef SIGTHAW
    {"THAW", SIGTHAW},
#endif
#ifdef SIGFREEZE
    {"FREEZE", SIGFREEZE},
#endif
#ifdef SIGLWP
    {"LWP", SIGLWP},
#endif
#ifdef SIGWAITING
    {"WAITING", SIGWAITING},
#endif
    {NULL, -1}
};

static ProcNode *proc_head = NULL;
static ProcNode *proc_tail = NULL;

int ValorSenal(const char *sen)
{
    if (sen == NULL)
        return -1;
    for (int i = 0; sigstrnum[i].nombre != NULL; i++) {
        if (!strcmp(sen, sigstrnum[i].nombre))
            return sigstrnum[i].senal;
    }
    return -1;
}

const char *NombreSenal(int sen)
{
    for (int i = 0; sigstrnum[i].nombre != NULL; i++) {
        if (sen == sigstrnum[i].senal)
            return sigstrnum[i].nombre;
    }
    return "SIGUNKNOWN";
}

static char *ConstruirLineaComando(char *const argv[])
{
    size_t total = 1;
    char *linea, *dst;

    if (argv == NULL || argv[0] == NULL) {
        linea = malloc(1);
        if (linea != NULL)
            linea[0] = '\0';
        return linea;
    }

    for (size_t i = 0; argv[i] != NULL; i++)
        total += strlen(argv[i]) + (i > 0 ? 1 : 0);

    linea = malloc(total);
    if (linea == NULL)
        return NULL;

    dst = linea;
    for (size_t i = 0; argv[i] != NULL; i++) {
        size_t len = strlen(argv[i]);
        if (i > 0)
            *dst++ = ' ';
        memcpy(dst, argv[i], len);
        dst += len;
    }
    *dst = '\0';
    return linea;
}

static void ActualizarProceso(ProcNode *p)
{
    int wstatus;
    pid_t res;

    while (p->status == PROC_ACTIVE || p->status == PROC_STOPPED) {
        res = waitpid(p->pid, &wstatus, WNOHANG | WUNTRACED | WCONTINUED);
        if (res == -1) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (res != p->pid)
            break;

        if (WIFEXITED(wstatus)) {
            p->status = PROC_FINISHED;
            p->status_val = WEXITSTATUS(wstatus);
        } else if (WIFSIGNALED(wstatus)) {
            p->status = PROC_SIGNALED;
            p->status_val = WTERMSIG(wstatus);
        } else if (WIFSTOPPED(wstatus)) {
            p->status = PROC_STOPPED;
            p->status_val = WSTOPSIG(wstatus);
        } else if (WIFCONTINUED(wstatus)) {
            p->status = PROC_ACTIVE;
            p->status_val = 0;
        }
    }
}

static void ImprimirProceso(const ProcNode *p)
{
    struct passwd *pw = getpwuid(p->uid);
    struct tm *tm_info = localtime(&p->launch_time);
    char user_buf[32];
    char fecha_buf[32];
    char detalle_buf[32];
    const char *estado_str;
    int prio = -1;

    if (pw != NULL)
        snprintf(user_buf, sizeof(user_buf), "%11s", pw->pw_name);
    else
        snprintf(user_buf, sizeof(user_buf), "uid %07ju", (uintmax_t)p->uid);

    if (tm_info == NULL ||
        strftime(fecha_buf, sizeof(fecha_buf), "%Y/%m/%d %H:%M:%S", tm_info) == 0)
        snprintf(fecha_buf, sizeof(fecha_buf), "????/??/?? ??:??:??");

    if (p->status == PROC_ACTIVE || p->status == PROC_STOPPED) {
        errno = 0;
        prio = getpriority(PRIO_PROCESS, (id_t)p->pid);
        if (prio == -1 && errno != 0)
            prio = -1;
    }

    switch (p->status) {
        case PROC_ACTIVE:
            estado_str = "ACTIVO";
            snprintf(detalle_buf, sizeof(detalle_buf), "%03d", 0);
            break;
        case PROC_FINISHED:
            estado_str = "TERMINADO";
            snprintf(detalle_buf, sizeof(detalle_buf), "%03d", p->status_val);
            break;
        case PROC_STOPPED:
            estado_str = "PARADO";
            snprintf(detalle_buf, sizeof(detalle_buf), "%s", NombreSenal(p->status_val));
            break;
        case PROC_SIGNALED:
            estado_str = "SENALADO";
            snprintf(detalle_buf, sizeof(detalle_buf), "%s", NombreSenal(p->status_val));
            break;
        default:
            estado_str = "???????";
            snprintf(detalle_buf, sizeof(detalle_buf), "%03d", p->status_val);
            break;
    }

    printf("%6jd %s p=%d %s %s (%s) %s\n",
           (intmax_t)p->pid,
           user_buf,
           prio,
           fecha_buf,
           estado_str,
           detalle_buf,
           p->cmdline != NULL ? p->cmdline : "");
}

int ProcListAdd(pid_t pid, char *const argv[])
{
    ProcNode *nodo = malloc(sizeof(*nodo));
    if (nodo == NULL)
        return -1;

    nodo->cmdline = ConstruirLineaComando(argv);
    if (nodo->cmdline == NULL) {
        free(nodo);
        return -1;
    }

    nodo->pid = pid;
    nodo->uid = geteuid();
    nodo->launch_time = time(NULL);
    nodo->status = PROC_ACTIVE;
    nodo->status_val = 0;
    nodo->next = NULL;

    if (proc_tail == NULL) {
        proc_head = nodo;
        proc_tail = nodo;
    } else {
        proc_tail->next = nodo;
        proc_tail = nodo;
    }
    return 0;
}

void ProcListPrint(void)
{
    for (ProcNode *curr = proc_head; curr != NULL; curr = curr->next) {
        ActualizarProceso(curr);
        ImprimirProceso(curr);
    }
}

void ProcListDel(int del_term, int del_sig)
{
    ProcNode *prev = NULL;
    ProcNode *curr = proc_head;

    while (curr != NULL) {
        ProcNode *next = curr->next;
        ActualizarProceso(curr);

        if ((del_term && curr->status == PROC_FINISHED) ||
            (del_sig && curr->status == PROC_SIGNALED)) {
            if (prev == NULL)
                proc_head = next;
            else
                prev->next = next;

            if (curr == proc_tail)
                proc_tail = prev;

            free(curr->cmdline);
            free(curr);
        } else {
            prev = curr;
        }
        curr = next;
    }
}

void ProcListClear(void)
{
    ProcNode *curr = proc_head;
    while (curr != NULL) {
        ProcNode *next = curr->next;
        free(curr->cmdline);
        free(curr);
        curr = next;
    }
    proc_head = NULL;
    proc_tail = NULL;
}