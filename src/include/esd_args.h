#ifndef __evsend_args_H__
#define __evsend_args_H__

#include <stdbool.h>

struct evsend_args {
	bool help;
	const char *input;
	const char *outut;
};

int esd_args_parser(unsigned int argc, char **argv, struct evsend_args *arg);

#endif
