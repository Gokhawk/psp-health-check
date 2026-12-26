TARGET = psp-health-check
OBJS = src/main.o src/gfx.o src/battery.o src/stress.o src/card.o src/controls.o src/model.o src/report.o src/umd.o src/wifi.o src/net_imports.o src/mic.o src/fill.o
CFLAGS = -O2 -G0 -Wall -ffp-contract=off $(EXTRA)
# libc first: the libraries it shares with the program must be pulled in once, or their import tables are torn apart
LIBS = -lpsppower -lpspaudio -lpspkubridge -lpspumd -lpspwlan -lpsphprm -lc -lcglue -lc -lpsputility -lpspnet_inet -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSP Health Check
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG
BUILD_PRX = 1
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
