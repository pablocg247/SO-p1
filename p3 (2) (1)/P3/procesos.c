#include "ejemplo.h"
#include <signal.h>

extern char **environ;

typedef enum { ACTIVO, PARADO, TERMINADO, SENALADO } EstadoProceso;

typedef struct ProcesoBG {
    pid_t pid;
    uid_t usuario;
    time_t inicio;
    EstadoProceso estado;
    int codigo;
    char *comando;
    struct ProcesoBG *siguiente;
} ProcesoBG;

static ProcesoBG *procesos = NULL;

void ProcesosClear(void)
{
    while (procesos != NULL) {
        ProcesoBG *p = procesos;
        procesos = p->siguiente;
        free(p->comando);
        free(p);
    }
}

static const char *NombreSenal(int senal)
{
    switch (senal) {
        case SIGHUP: return "HUP";
        case SIGINT: return "INT";
        case SIGQUIT: return "QUIT";
        case SIGILL: return "ILL";
        case SIGTRAP: return "TRAP";
        case SIGABRT: return "ABRT";
        case SIGBUS: return "BUS";
        case SIGFPE: return "FPE";
        case SIGKILL: return "KILL";
        case SIGUSR1: return "USR1";
        case SIGSEGV: return "SEGV";
        case SIGUSR2: return "USR2";
        case SIGPIPE: return "PIPE";
        case SIGALRM: return "ALRM";
        case SIGTERM: return "TERM";
        case SIGCHLD: return "CHLD";
        case SIGCONT: return "CONT";
        case SIGSTOP: return "STOP";
        case SIGTSTP: return "TSTP";
        case SIGTTIN: return "TTIN";
        case SIGTTOU: return "TTOU";
        case SIGURG: return "URG";
        case SIGXCPU: return "XCPU";
        case SIGXFSZ: return "XFSZ";
        case SIGVTALRM: return "VTALRM";
        case SIGPROF: return "PROF";
        case SIGWINCH: return "WINCH";
        case SIGIO: return "IO";
        case SIGSYS: return "SYS";
        default: return "UNKNOWN";
    }
}

static void ActualizarProceso(ProcesoBG *p)
{
    int estado;
    pid_t resultado;

    if (p->estado == TERMINADO || p->estado == SENALADO)
        return;
    do {
        resultado = waitpid(p->pid, &estado, WNOHANG | WUNTRACED | WCONTINUED);
        if (resultado == p->pid) {
            if (WIFEXITED(estado)) {
                p->estado = TERMINADO;
                p->codigo = WEXITSTATUS(estado);
            } else if (WIFSIGNALED(estado)) {
                p->estado = SENALADO;
                p->codigo = WTERMSIG(estado);
            } else if (WIFSTOPPED(estado)) {
                p->estado = PARADO;
                p->codigo = WSTOPSIG(estado);
            } else if (WIFCONTINUED(estado)) {
                p->estado = ACTIVO;
                p->codigo = 0;
            }
        }
    } while ((resultado == -1 && errno == EINTR) ||
             (resultado == p->pid && p->estado != TERMINADO && p->estado != SENALADO));
}

static void MostrarProcesos(void)
{
    for (ProcesoBG *p = procesos; p != NULL; p = p->siguiente) {
        char fecha[32];
        struct tm tiempo;
        struct passwd *usuario;
        int prioridad;

        ActualizarProceso(p);
        if (localtime_r(&p->inicio, &tiempo) == NULL)
            strcpy(fecha, "fecha desconocida");
        else
            strftime(fecha, sizeof(fecha), "%Y/%m/%d %H:%M:%S", &tiempo);
        errno = 0;
        prioridad = getpriority(PRIO_PROCESS, (id_t)p->pid);
        if (prioridad == -1 && errno != 0 && errno != ESRCH)
            printf("Imposible obtener prioridad de proceso %jd: %s\n",
                   (intmax_t)p->pid, strerror(errno));
        usuario = getpwuid(p->usuario);
        printf("%6jd %11s p=%d %s ", (intmax_t)p->pid,
               usuario != NULL ? usuario->pw_name : "desconocido", prioridad, fecha);
        if (p->estado == ACTIVO)
            printf("ACTIVO (%03d)", p->codigo);
        else if (p->estado == TERMINADO)
            printf("TERMINADO (%03d)", p->codigo);
        else if (p->estado == PARADO)
            printf("PARADO (%s)", NombreSenal(p->codigo));
        else
            printf("SENALADO (%s)", NombreSenal(p->codigo));
        printf(" %s\n", p->comando);
    }
}

void Cmd_jobs(char *arg[])
{
    (void)arg;
    MostrarProcesos();
}

void Cmd_deljobs(char *arg[])
{
    int terminados = 0, senalados = 0;
    ProcesoBG **enlace = &procesos;

    if (arg[0] == NULL) {
        MostrarProcesos();
        return;
    }
    for (size_t i = 0; arg[i] != NULL; i++) {
        if (!strcmp(arg[i], "-term"))
            terminados = 1;
        else if (!strcmp(arg[i], "-sig"))
            senalados = 1;
        else {
            printf("Uso: deljobs [-term][-sig]\n");
            return;
        }
    }
    while (*enlace != NULL) {
        ProcesoBG *p = *enlace;
        ActualizarProceso(p);
        if ((terminados && p->estado == TERMINADO) ||
            (senalados && p->estado == SENALADO)) {
            *enlace = p->siguiente;
            free(p->comando);
            free(p);
        } else {
            enlace = &p->siguiente;
        }
    }
    MostrarProcesos();
}

static char *EntradaEntorno(const char *nombre)
{
    size_t n = strlen(nombre);
    for (size_t i = 0; environ != NULL && environ[i] != NULL; i++)
        if (!strncmp(environ[i], nombre, n) && environ[i][n] == '=')
            return environ[i];
    return NULL;
}

static int EjecutarImagen(char *arg[], const int *prioridad)
{
    size_t n = 0;
    char *entrada;
    char **entorno = environ;
    int error;

    while (arg[n] != NULL && EntradaEntorno(arg[n]) != NULL)
        n++;
    if (arg[n] == NULL) {
        errno = EFAULT;
        return -1;
    }
    if (n > 0) {
        entorno = malloc((n + 1) * sizeof(*entorno));
        if (entorno == NULL)
            return -1;
        for (size_t i = 0; i < n; i++) {
            entrada = EntradaEntorno(arg[i]);
            entorno[i] = entrada;
        }
        entorno[n] = NULL;
    }
    if (prioridad != NULL && setpriority(PRIO_PROCESS, 0, *prioridad) == -1) {
        error = errno;
        if (n > 0) free(entorno);
        errno = error;
        return -1;
    }
    execve(Ejecutable(arg[n]), arg + n, entorno);
    error = errno;
    if (n > 0) free(entorno);
    errno = error;
    return -1;
}

static int LeerPrioridadProceso(const char *texto, int *prioridad)
{
    char *fin;
    long numero;
    errno = 0;
    numero = strtol(texto, &fin, 10);
    if (texto == fin || *fin != '\0' || errno == ERANGE || numero < -20 || numero > 19) {
        printf("Prioridad no valida: %s (usa un valor entre -20 y 19)\n", texto);
        return 0;
    }
    *prioridad = (int)numero;
    return 1;
}

void Cmd_ejec(char *arg[])
{
    if (EjecutarImagen(arg, NULL) == -1)
        printf("Imposible ejecutar: %s\n", strerror(errno));
}

void Cmd_ejecpri(char *arg[])
{
    int prioridad;
    if (arg[0] == NULL || arg[1] == NULL) {
        printf("Uso: ejecpri prio progspec\n");
        return;
    }
    if (LeerPrioridadProceso(arg[0], &prioridad) &&
        EjecutarImagen(arg + 1, &prioridad) == -1)
        printf("Imposible ejecutar: %s\n", strerror(errno));
}

static ProcesoBG *CrearRegistro(char *arg[])
{
    size_t longitud = 1;
    ProcesoBG *p = malloc(sizeof(*p));
    if (p == NULL) return NULL;
    for (size_t i = 0; arg[i] != NULL; i++)
        longitud += strlen(arg[i]) + 1;
    p->comando = malloc(longitud);
    if (p->comando == NULL) {
        free(p);
        return NULL;
    }
    p->comando[0] = '\0';
    for (size_t i = 0; arg[i] != NULL; i++) {
        if (i > 0) strcat(p->comando, " ");
        strcat(p->comando, arg[i]);
    }
    p->inicio = time(NULL);
    p->usuario = getuid();
    p->estado = ACTIVO;
    p->codigo = 0;
    p->siguiente = NULL;
    return p;
}

void EjecutarProceso(char *arg[], int segundoPlano, const int *prioridad)
{
    pid_t pid, resultado;
    ProcesoBG *registro = NULL;
    if (arg[0] == NULL) {
        printf("No ejecutado: %s\n", strerror(EFAULT));
        return;
    }
    if (segundoPlano && (registro = CrearRegistro(arg)) == NULL) {
        printf("Imposible registrar proceso: %s\n", strerror(ENOMEM));
        return;
    }
    fflush(stdout);
    pid = fork();
    if (pid == -1) {
        int error = errno;
        if (registro != NULL) {
            free(registro->comando);
            free(registro);
        }
        printf("Imposible crear proceso: %s\n", strerror(error));
        return;
    }
    if (pid == 0) {
        EjecutarImagen(arg, prioridad);
        printf("No ejecutado: %s\n", strerror(errno));
        fflush(stdout);
        _exit(255);
    }
    if (segundoPlano) {
        ProcesoBG **fin = &procesos;
        registro->pid = pid;
        while (*fin != NULL) fin = &(*fin)->siguiente;
        *fin = registro;
    } else {
        do {
            resultado = waitpid(pid, NULL, 0);
        } while (resultado == -1 && errno == EINTR);
        if (resultado == -1)
            printf("Imposible esperar proceso: %s\n", strerror(errno));
    }
}

void Cmd_pplanopri(char *arg[])
{
    int prioridad;
    if (arg[0] == NULL || arg[1] == NULL) {
        printf("Uso: pplanopri prio progspec\n");
        return;
    }
    if (LeerPrioridadProceso(arg[0], &prioridad))
        EjecutarProceso(arg + 1, 0, &prioridad);
}

void Cmd_splanopri(char *arg[])
{
    int prioridad;
    if (arg[0] == NULL || arg[1] == NULL) {
        printf("Uso: splanopri prio progspec\n");
        return;
    }
    if (LeerPrioridadProceso(arg[0], &prioridad))
        EjecutarProceso(arg + 1, 1, &prioridad);
}
