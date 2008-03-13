#ifndef __WCTYPE_BARBUX_LIBC_HEADER_
#define __WCTYPE_BARBUX_LIBC_HEADER_

/* Constant expression of type `wint_t' whose value does not correspond
   to any member of the extended character set.  */
# ifndef WEOF
#  define WEOF (0xffffffffu)
# endif

/* Scalar type that can hold values which represent locale-specific
   character classifications.  */
typedef unsigned long int wctype_t;
/* Integral type unchanged by default argument promotions that can
   hold any value corresponding to members of the extended character
   set, as well as at least one value that does not correspond to any
   member of the extended character set.  */
typedef unsigned int wint_t;

#   define _ISwbit(bit) \
    ((bit) < 8 ? (int) ((1UL << (bit)) << 24)                 \
     : ((bit) < 16 ? (int) ((1UL << (bit)) << 8)                  \
        : ((bit) < 24 ? (int) ((1UL << (bit)) >> 8)               \
           : (int) ((1UL << (bit)) >> 24))))


enum
{
  __ISwupper = 0,           /* UPPERCASE.  */
  __ISwlower = 1,           /* lowercase.  */
  __ISwalpha = 2,           /* Alphabetic.  */
  __ISwdigit = 3,           /* Numeric.  */
  __ISwxdigit = 4,          /* Hexadecimal numeric.  */
  __ISwspace = 5,           /* Whitespace.  */
  __ISwprint = 6,           /* Printing.  */
  __ISwgraph = 7,           /* Graphical.  */
  __ISwblank = 8,           /* Blank (usually SPC and TAB).  */
  __ISwcntrl = 9,           /* Control character.  */
  __ISwpunct = 10,          /* Punctuation.  */
  __ISwalnum = 11,          /* Alphanumeric.  */
  
  _ISwupper = _ISwbit (__ISwupper), /* UPPERCASE.  */
  _ISwlower = _ISwbit (__ISwlower), /* lowercase.  */
  _ISwalpha = _ISwbit (__ISwalpha), /* Alphabetic.  */
  _ISwdigit = _ISwbit (__ISwdigit), /* Numeric.  */
  _ISwxdigit = _ISwbit (__ISwxdigit),   /* Hexadecimal numeric.  */
  _ISwspace = _ISwbit (__ISwspace), /* Whitespace.  */
  _ISwprint = _ISwbit (__ISwprint), /* Printing.  */
  _ISwgraph = _ISwbit (__ISwgraph), /* Graphical.  */
  _ISwblank = _ISwbit (__ISwblank), /* Blank (usually SPC and TAB).  */
  _ISwcntrl = _ISwbit (__ISwcntrl), /* Control character.  */
  _ISwpunct = _ISwbit (__ISwpunct), /* Punctuation.  */
  _ISwalnum = _ISwbit (__ISwalnum)  /* Alphanumeric.  */
};


/*
 * Wide-character classification functions: 7.15.2.1.
 */

/* Test for any wide character for which `iswalpha' or `iswdigit' is
   true.  */
extern int iswalnum (wint_t __wc) ;

/* Test for any wide character for which `iswupper' or 'iswlower' is
   true, or any wide character that is one of a locale-specific set of
   wide-characters for which none of `iswcntrl', `iswdigit',
   `iswpunct', or `iswspace' is true.  */
extern int iswalpha (wint_t __wc) ;

/* Test for any control wide character.  */
extern int iswcntrl (wint_t __wc) ;

/* Test for any wide character that corresponds to a decimal-digit
   character.  */
extern int iswdigit (wint_t __wc) ;

/* Test for any wide character for which `iswprint' is true and
   `iswspace' is false.  */ 
extern int iswgraph (wint_t __wc) ;

/* Test for any wide character that corresponds to a lowercase letter
   or is one of a locale-specific set of wide characters for which
   none of `iswcntrl', `iswdigit', `iswpunct', or `iswspace' is true.  */
extern int iswlower (wint_t __wc) ;

/* Test for any printing wide character.  */
extern int iswprint (wint_t __wc) ;

/* Test for any printing wide character that is one of a
   locale-specific et of wide characters for which neither `iswspace'
   nor `iswalnum' is true.  */
extern int iswpunct (wint_t __wc) ;

/* Test for any wide character that corresponds to a locale-specific
   set of wide characters for which none of `iswalnum', `iswgraph', or
   `iswpunct' is true.  */
extern int iswspace (wint_t __wc) ;

/* Test for any wide character that corresponds to an uppercase letter
   or is one of a locale-specific set of wide character for which none
   of `iswcntrl', `iswdigit', `iswpunct', or `iswspace' is true.  */
extern int iswupper (wint_t __wc) ;

/* Test for any wide character that corresponds to a hexadecimal-digit
   character equivalent to that performed be the functions described
   in the previous subclause.  */
extern int iswxdigit (wint_t __wc) ;

/* Test for any wide character that corresponds to a standard blank
   wide character or a locale-specific set of wide characters for
   which `iswalnum' is false.  */
extern int iswblank (wint_t __wc) ;


#endif
