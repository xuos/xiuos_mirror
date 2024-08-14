include $(KERNEL_ROOT)/services/drivers/usb/components/usb.mk

objs = usb_host.o
objs += $(KERNEL_ROOT)/services/net/libnet/lwip_rndis_service.o

all: ${objs} 
	@echo "generate $^"

%.o: %.c
	@echo "cc $^"
	@${cc} ${cflags} ${c_useropts} ${INC_DIR} -o $@ -c $^
