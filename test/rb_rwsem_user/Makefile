obj-m := rb_rwsem_user.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

EXTRA_CFLAGS += -I$(PWD)/../../rb_mutex -I$(PWD)/../../rb_rwsem

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean 