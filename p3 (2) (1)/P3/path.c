#include "path.h"
#include <errno.h>


static LISTASIMPLE S;    /*y el path */

int Comparar (void *a, void *b)   /*la funcion de comparación para la busqueda*/
{
    return strcmp ((char *)a, (char *) b);
}

void ImprimirDir (void *dir)      /*la funcion que imprime un elemento*/ 
{
     printf ("%s\n",(char *) dir); 
}


/****************************El PATH **************************/
int PathAdd (char * dir)
{
   char *s;
   int i;
   if (BuscarElemento(S,dir,Comparar)!=-1) /*el elemento ya esta en el path*/
        return 0;
   if ((s=strdup(dir))==NULL)  /*no puede asignarse*/
        return -1;
   if ((i = AniadirElemento (S,(void *)s)) == -1)
	    free(s);
   return i;
}

void PathClear(void)
{
    BorrarLista(S);
}

int PathDel(char *dir)
{
    return BorrarElemento(S,(void *) dir,Comparar);
}

char * PathFirst (void)
{
   return GetPrimerElemento (S);
}

char * PathNext (void)
{
   return GetSiguienteElemento (S);
}

void PathPrint(void)
{
   ImprimirListaCompleta(S,0,ImprimirDir);
}

int PathAddPath(void)
{
    char *valor = getenv("PATH");
    char *copia, *actual, *separador;
    int cantidad = 0;
    if (valor == NULL) return 0;
    copia = strdup(valor);
    if (copia == NULL) return -1;
    actual = copia;
    do {
        separador = strchr(actual, ':');
        if (separador != NULL) *separador = '\0';
        if (PathAdd(*actual != '\0' ? actual : ".") == -1) {
            int error = errno;
            free(copia);
            errno = error;
            return -1;
        }
        cantidad++;
        if (separador != NULL) actual = separador + 1;
    } while (separador != NULL);
    free(copia);
    return cantidad;
}

char * Ejecutable (char * s)  /*devuelve la trayectoria completa a un ejecutable*/
{                               /*si esta en el PATH*/
#define   MAXNAME  1024                             
	static char path[MAXNAME];
	struct stat st;
    char *p;
    
	if (s==NULL || (p=(char *)PathFirst())==NULL)
		return s;
	if (strchr(s, '/') != NULL)
        return s;        /*is an absolute pathname*/
        
	snprintf (path,MAXNAME-1,"%s/%s",p,s);
	if (lstat(path,&st)!=-1)
		return path;
	while ((p=(char *) PathNext())!=NULL){
	    snprintf (path,MAXNAME-1,"%s/%s",p,s);
	    if (lstat(path,&st)!=-1)
		   return path;
	}
	return s;
}
