%{

#include "global.h"
#include <stdio.h>
#include <stdlib.h>

char * currsection = NULL;
char * currsubsection = NULL;


%}

%token  NOMBRE
%token  DOT OPEN CLOSE EOL
%token  EQUAL
%token  SECTION SUBSECTION
%token  BEGN END
%token  CHAINE PATH

%start Input
%%

Input:
    /* Vide */
  | BEGN file END {return 0;}
  ;

file:
    section
    | file section
    ;

section:
    SECTION CHAINE OPEN 
    {currsection = (char*) $2;init_section(currsection);} 
    corpsection 
    {end_section(currsection); currsection = NULL;} CLOSE
    ;

corpsection:
   /*vide*/
    | assign
    | subsection
    | corpsection assign
    | corpsection subsection
    ;

subsection:
    SUBSECTION CHAINE OPEN 
    {currsubsection = (char*) $2;init_subsection(currsection,currsubsection);} 
    corpsubsection 
    {end_subsection(currsection,currsubsection); currsubsection = NULL;} CLOSE
    ;

corpsubsection:
    /*vide*/
    | assign
    | corpsubsection assign
    ;

assign:
    CHAINE EQUAL NOMBRE DOT NOMBRE DOT NOMBRE DOT NOMBRE EOL
    {assign_ip(currsection,currsubsection,(char*)$1,$3,$5,$7,$9);}
    | CHAINE EQUAL NOMBRE EOL
    {assign_nombre(currsection,currsubsection,(char*)$1,$3);}
    | CHAINE EQUAL PATH EOL
    {assign_path(currsection,currsubsection,(char*)$1,(char*)$3);}
    | CHAINE EQUAL CHAINE EOL
    {assign_chaine(currsection,currsubsection,(char*)$1,(char*)$3);}
    ;
    


%%

int yyerror(char *s) {
  printf("%s\n",s);
}

