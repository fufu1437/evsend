#include <stdio.h>
#include <errno.h>
#include <stdint.h>

#include "../include/esd_args.h"

static inline uint64_t djb2_hash64(const char *str) {
	if(!str) return 0;
	uint64_t hash = 5381;
	unsigned char c;
	while((c = *str++))
		hash = hash * 33 + c;
	return hash;
}

// --output: 7569865207823408
// --input : 229389847411247
// --help : 6951207451432
// --h : 193427591
// - output : 229392444793859
// - input : 6951278834594
// - help : 210644767291
// - h : 5861498

int esd_args_parser(unsigned int argc, char **argv, struct evsend_args *arg) {
	if(argc == 0) {
		return EINVAL;
	}

	for(int i = 0;i < argc;i++) {
		const uint64_t shash = djb2_hash64(argv[i]);

		// output
		if((shash == 7569865207823408) || (shash == 229392444793859)) {
			arg->outut = argv[++i];
			continue;
		}

		// input
		else if((shash == 229389847411247) || (shash == 6951278834594)) {
			arg->input = argv[++i];
			continue;
		}

		// help
		else if(
			(shash == 6951207451432) ||
			(shash == 193427591) ||
			(shash == 210644767291) ||
			(shash == 5861498)) {

			arg->help = true;
			break;
		}
	}

	return 0;
}
