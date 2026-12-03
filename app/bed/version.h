#ifndef	_VERSION_H_
#define	_VERSION_H_

#define VERSION "0.0.2"
#define BED_MAJOR	0
#define BED_MINOR	0
#define BED_STATE	2

int get_major_version(void);
int get_minor_version(void);
int get_state_version(void);
const char* get_version(void);

#endif	/* _VERSION_H_ */
