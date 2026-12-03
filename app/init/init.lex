%{

#include "global.h"
#include "init.tab.h"
#include <string.h>
#include <stdlib.h>

%}

%option noyywrap

blancs    [ \t\n]+

chiffre   [0-9]
entier    {chiffre}+

chaine [a-zA-Z0-9]+
path [a-zA-Z/0-9]+


%%

{blancs}  { /* On ignore */ }

{entier}    {yylval=atoi(yytext);return(NOMBRE);}

"."	return (DOT);
"{"	return (OPEN);
"}"	return (CLOSE);
";"	return (EOL);

"="	return (EQUAL);

"#"  {  char c ; while ((c = input()) != '\n' && c != 0) ;}

"section"	return(SECTION);
"subsection"	return(SUBSECTION);

"begin"	return (BEGN);
"end"	return (END);

{chaine} { 
    char * ret = malloc(strlen(yytext)+1);
    strcopy(ret,yytext);
    yylval = (int)ret; 
    return (CHAINE);}

{path} { 
    char * ret = malloc(strlen(yytext)+1);
    strcopy(ret,yytext);
    yylval = (int)ret; 
    return (PATH);}


