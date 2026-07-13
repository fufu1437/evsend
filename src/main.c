#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <limits.h>
#include <sys/ioctl.h>
#include <glob.h>

#include <linux/kd.h>
#include <linux/input.h>
#include <linux/uinput.h>

#include "include/esd_args.h"

#define var_str(__s) (#__s)
static inline int test_bit(unsigned int bit, const unsigned long *array) {
	return !!(array[bit / (sizeof(unsigned long) * CHAR_BIT)] & (1UL << (bit % (sizeof(unsigned long) * CHAR_BIT))));
}
static inline ssize_t emit(int ifd, int type, int code, int val) {
	struct input_event ie;
	ie.type = type;
	ie.code = code;
	ie.value = val;
	// 时间戳会被内核忽略，但结构体需要赋值
	ie.time.tv_sec = 0;
	ie.time.tv_usec = 0;

	return write(ifd, &ie, sizeof(ie));
}

static int keyboard_fd = -1;   // 全局缓存 fd

// 初始化时调用一次，缓存正确的键盘设备
int init_keyboard_led();
static inline int get_capslock_led_fast() {
	if(keyboard_fd < 0) {
		if(init_keyboard_led() != 0) return -1;
	}

	unsigned char led_state[LED_MAX / 8 + 1] = { 0 };
	if(ioctl(keyboard_fd, EVIOCGLED(sizeof(led_state)), led_state) < 0) {
		// 如果设备失效，重新初始化
		close(keyboard_fd);
		keyboard_fd = -1;
		return -1;
	}

	return (led_state[LED_CAPSL / 8] >> (LED_CAPSL % 8)) & 1;
}

#define Maxn 64

struct input_event ievent[Maxn] = { 0 };

int ret = 0;
int main(int argc, char **argv) {
	struct evsend_args arg = { 0 };
	argc--; argv++;
	esd_args_parser(argc, argv, &arg);
	int evsend = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
	if(evsend < 0) { ret = errno; goto cleanup; }

	if(arg.help) {

	}

	if(arg.input == NULL) {
		return 1;
	}

	int src_event = open(arg.input, O_RDWR);
	if(src_event < 0) {
		fprintf(stderr, "Unable to open \"%s\"\n    System error: %s  (os code %d)\n", arg.input, strerror(errno), errno);
		ret = errno; goto cleanup;
	}

	unsigned long evtype_bits[EV_MAX / (sizeof(unsigned long) * 8) + 1];
	memset(evtype_bits, 0, sizeof(evtype_bits));
	if(ioctl(src_event, EVIOCGBIT(0, sizeof(evtype_bits)), evtype_bits) < 0) {
		fprintf(stderr, "Unable to obtain the capability of \"%s\"\n", arg.input);
		ret = 1;
		goto cleanup;
	}
	if(!test_bit(EV_KEY, evtype_bits)) {
		fprintf(stderr, "\"%s\" is not a keyboard device\n", arg.input);
		ret = 1;
		goto cleanup;
	}

	for(int ev = 0;ev < EV_MAX;ev++) {
		if(!test_bit(ev, evtype_bits))continue;
		ioctl(evsend, UI_SET_EVBIT, ev);
	}



	unsigned long key_bits[KEY_MAX / (sizeof(unsigned long) * 8) + 1];
	if(ioctl(src_event, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits) < 0) {
		fprintf(stderr, "Unable to obtain the key \"%s\" supported by this device", arg.input);
		ret = errno;
		goto cleanup;
	}
	for(unsigned long k = 0;k < KEY_MAX;k++) {
		if(!test_bit(k, key_bits)) continue;
		ioctl(evsend, UI_SET_KEYBIT, k);
	}

	struct input_id src_id;
	if(ioctl(src_event, EVIOCGID, &src_id) < 0) {
		fprintf(stderr, "Unable to obtain \'%s\' id\n", arg.input);
		ret = errno;
		goto cleanup;
	}

	struct uinput_setup evsend_device;
	memset(&evsend_device, 0, sizeof(evsend_device));
	evsend_device.id.bustype = BUS_USB;
	evsend_device.id.product = src_id.product;
	evsend_device.id.vendor = src_id.vendor;
	evsend_device.id.version = src_id.version;
	strcpy(evsend_device.name, "evsend key");

	ioctl(evsend, UI_DEV_SETUP, &evsend_device);
	ioctl(evsend, UI_DEV_CREATE);
	ioctl(src_event, EVIOCGRAB, 1);

	unsigned int n = 0;
	struct input_event *end = { 0 };
	while(1) {
		if((n = read(src_event, &ievent, sizeof(ievent))) <= 0) {
			if(errno == EINTR) continue;
			break;
		}
		end = (struct input_event *)((char *)ievent + n);
		for(struct input_event *ev = ievent; ev < end; ev++) {
			emit(evsend, ev->type, ev->code, ev->value);

			if(ev->type == EV_KEY && ev->code == KEY_CAPSLOCK && ev->value == 1) {
				int led = get_capslock_led_fast();
				emit(src_event, EV_LED, LED_CAPSL, led ? 0 : 1);
			}
		}
	}

cleanup:
	if(src_event >= 0) ioctl(src_event, EVIOCGRAB, 0);
	if(evsend >= 0) close(evsend);
	if(src_event >= 0) close(src_event);

	return ret;
}

int init_keyboard_led() {
	if(keyboard_fd >= 0) return 0;

	glob_t gl;
	const char *patterns[] = {
		"/dev/input/by-path/*-kbd",
		"/dev/input/by-id/*-kbd",
		"/dev/input/event*"
	};

	for(int p = 0; p < 3; p++) {
		if(glob(patterns[p], 0, NULL, &gl) == 0) {
			for(size_t i = 0; i < gl.gl_pathc; i++) {
				int fd = open(gl.gl_pathv[i], O_RDONLY | O_NONBLOCK);
				if(fd < 0) continue;
				unsigned long evbit[EV_MAX / 8 / sizeof(long) + 1] = { 0 };
				if(ioctl(fd, EVIOCGBIT(0, sizeof(evbit)), evbit) > 0) {
					if(evbit[EV_LED / (8 * sizeof(long))] & (1 << (EV_LED % (8 * sizeof(long))))) {
						keyboard_fd = fd;
						globfree(&gl);
						return 0;
					}
				}
				close(fd);
			}
			globfree(&gl);
		}
	}
	return -1;
}
