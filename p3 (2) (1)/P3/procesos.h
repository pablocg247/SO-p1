#ifndef PROCESOS_H
#define PROCESOS_H

void ProcesosClear(void);
void Cmd_ejec(char *arg[]);
void Cmd_ejecpri(char *arg[]);
void Cmd_pplanopri(char *arg[]);
void Cmd_splanopri(char *arg[]);
void Cmd_jobs(char *arg[]);
void Cmd_deljobs(char *arg[]);
void EjecutarProceso(char *arg[], int segundoPlano, const int *prioridad);

#endif
