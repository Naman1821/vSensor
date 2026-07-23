obj-m += sensor_driver.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all: module user_app

module:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

user_app: user_app.c
	$(CC) -Wall -O2 -o user_app user_app.c

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f user_app

.PHONY: all module clean
