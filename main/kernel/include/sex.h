/* $Id: sex.h,v 1.2 2004/07/15 16:06:02 rmp91 Exp $ */


/* System Executable barbuX
 * Fichier de description des fichiers executables
 */


// Structure d'entête

struct entete
{
    int o_code;
    int t_code;
    int t_codecomp;
    void * code;
    int o_constdata;
    int t_constdata;
    int t_constdatacomp;
    void * constdata;
    int compression;
    int state;
}

// Définition des constantes
#define NO_COMPRESSION 0
#define GZ_COMPRESSION 1
#define BZ2_COMPRESSION 2

#define COMPILED 0
#define RUNNING 1

// Si le state est a RUNNING, on suit par un process_context
