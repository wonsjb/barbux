
#include <ctype.h>

int iswordseparator (int c)
{
	return (isspace (c) || c == ',' || c == ';' || c == '|' || c == '&');
}

int isblank (int c)
{
	return (c == ' ' || c == '\t');
}

int isspace (int c)
{
	return (isblank (c) || c == '\n' || c == '\r');
}   

int ispunct (int c)
{
	return (!isalnum(c) && isprint(c));
}

int isprint (int c)
{   
	return (c >= ' ' && c <= '~');
} 

int islower (int c)
{
	return (c >= 'a' && c <= 'z');
}

int isupper (int c)
{
	return (c >= 'A' && c <= 'Z');
}

int isxdigit (int c)
{
	return (isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'));
}

int isalpha (int c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
} 

int isdigit (int c)
{
	return (c >= '0' && c <= '9');
}

int isalnum (int c)
{
	return (isalpha(c) || isdigit(c));
}

int isgraph (int c)
{
	return (c >= '!' && c <= '~' && c != ' ');
}

int isascii (int c)
{
	return (c < 128);
}

int iscntrl (int c)
{
	return (c < 32);
}

int tolower (int c)
{
	if (c >= 'A' && c <= 'Z')
		return c - 'A' + 'a';

	return c;
}

int toupper (int c)
{
	if (c >= 'a' && c <= 'z')
		return c - 'a' + 'A';

	return c;
}

