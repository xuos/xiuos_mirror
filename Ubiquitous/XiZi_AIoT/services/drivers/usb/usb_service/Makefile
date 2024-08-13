include $(KERNEL_ROOT)/services/drivers/usb/components/usb.mk

objs = usb_host.o

all: ${objs} 
	@echo "generate $^"

%.o: %.c
	@echo "cc $^"
	@${cc} ${cflags} ${c_useropts} ${INC_DIR} -o $@ -c $^
