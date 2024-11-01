include $(KERNEL_ROOT)/services/drivers/usb/components/usb.mk

objs = usbh_rndis.o rndis_host.o

all: ${objs} 
	@echo "generate $^"
	@mv $^ $(KERNEL_ROOT)/services/drivers/usb/components

%.o: %.c
	@echo "cc $^"
	@${cc} ${cflags} ${c_useropts} ${INC_DIR} -o $@ -c $^
