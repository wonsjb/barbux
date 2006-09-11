#ifndef __CTYPE_BARBUX_INCLUDE_FILE
#define __CTYPE_BARBUX_INCLUDE_FILE

// checks for an alphanumeric character; it is equivalent to (isalpha(c) || isdigit(c)).
int isalnum(int c);
/* checks  for an alphabetic character; in the standard "C" locale, it is equivalent to (isupper(c)
 * || islower(c)).  In some locales, there may be additional  characters  for  which  isalpha()  is
 * true--letters which are neither upper case nor lower case. */
int isalpha(int c);
/* checks  whether  c  is a 7-bit unsigned char value that fits into the ASCII character set.  This
 * function is a BSD extension and is also an SVID extension. */
int isascii(int c);
// checks for a blank character; that is, a space or a tab.
int isblank(int c);
// checks for a control character.
int iscntrl(int c);
// checks for a digit (0 through 9).
int isdigit(int c);
// checks for any printable character except space.
int isgraph(int c);
// checks for a lower-case character.
int islower(int c);
// checks for any printable character including space.
int isprint(int c);
// checks for any printable character which is not a space or an alphanumeric character.
int ispunct(int c);
// checks for white-space characters.  In the "C" and "POSIX" locales, these are: space,  form-feed
// ('\f'),  newline ('\n'), carriage return ('\r'), horizontal tab ('\t'), and vertical tab ('\v').
int isspace(int c);
// checks for an uppercase letter.
int isupper(int c);
// checks for a hexadecimal digits, i.e. one of 0 1 2 3 4 5 6 7 8 9 a b c d e f A B C D E F.
int isxdigit(int c);
// converts the letter c to upper case, if possible.
int toupper(int c);
// converts the letter c to lower case, if possible.
int tolower(int c);

#endif
