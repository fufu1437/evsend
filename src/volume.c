#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <limits.h>
#include <sys/ioctl.h>

#include <linux/input.h>
#include <linux/uinput.h>

#include "include/esd_args.h"

#define MAX_EVENTS 64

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

int ret = 0;

int main(int argc, char **argv) {
	struct evsend_args arg = { 0 };
	argc--; argv++;
	esd_args_parser(argc, argv, &arg);

	if(arg.help) {
		printf("Usage: volume --input <device>\n");
		printf("  Grab an input device and forward only KEY_VOLUMEUP / KEY_VOLUMEDOWN\n");
		printf("  to a virtual uinput device.\n");
		return 0;
	}

	if(arg.input == NULL) {
		fprintf(stderr, "Error: --input is required\n");
		return 1;
	}

	int src_event = -1;
	int evsend = -1;

	// 打开 uinput 设备
	evsend = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
	if(evsend < 0) { ret = errno; goto cleanup; }

	// 只注册 EV_KEY 和音量键
	ioctl(evsend, UI_SET_EVBIT, EV_KEY);
	ioctl(evsend, UI_SET_KEYBIT, KEY_VOLUMEUP);
	ioctl(evsend, UI_SET_KEYBIT, KEY_VOLUMEDOWN);

	// 打开源输入设备
	src_event = open(arg.input, O_RDWR);
	if(src_event < 0) {
		fprintf(stderr, "Unable to open \"%s\"\n    System error: %s  (os code %d)\n",
			arg.input, strerror(errno), errno);
		ret = errno; goto cleanup;
	}

	// 检查是否为键盘设备 (EV_KEY)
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

	// 获取源设备 ID
	struct input_id src_id;
	if(ioctl(src_event, EVIOCGID, &src_id) < 0) {
		fprintf(stderr, "Unable to obtain '%s' id\n", arg.input);
		ret = errno;
		goto cleanup;
	}

	// 创建虚拟设备
	struct uinput_setup evsend_device;
	memset(&evsend_device, 0, sizeof(evsend_device));
	evsend_device.id.bustype = BUS_USB;
	evsend_device.id.product = src_id.product;
	evsend_device.id.vendor = src_id.vendor;
	evsend_device.id.version = src_id.version;
	strcpy(evsend_device.name, "evsend volume");

	ioctl(evsend, UI_DEV_SETUP, &evsend_device);
	ioctl(evsend, UI_DEV_CREATE);

	// 独占抓取源设备
	ioctl(src_event, EVIOCGRAB, 1);

	// 事件循环：只转发 EV_SYN 和音量键
	struct input_event ievent[MAX_EVENTS];
	struct input_event *end;
	unsigned int n;

	while(1) {
		n = read(src_event, ievent, sizeof(ievent));
		if(n <= 0) {
			if(errno == EINTR) continue;
			break;
		}
		end = (struct input_event *)((char *)ievent + n);
		for(struct input_event *ev = ievent; ev < end; ev++) {
			if(ev->type == EV_SYN) {
				emit(evsend, ev->type, ev->code, ev->value);
			} else if(ev->type == EV_KEY &&
				  (ev->code == KEY_VOLUMEUP || ev->code == KEY_VOLUMEDOWN)) {
				emit(evsend, ev->type, ev->code, ev->value);
			}
			// 其他事件忽略
		}
	}

cleanup:
	if(src_event >= 0) {
		ioctl(src_event, EVIOCGRAB, 0);
		close(src_event);
	}
	if(evsend >= 0) close(evsend);

	return ret;
}
