TARGET = psp-health-check
OBJS = src/main.o src/gfx.o src/battery.o src/stress.o src/card.o src/controls.o src/model.o src/report.o src/umd.o src/wifi.o src/imports.o src/mic.o src/fill.o src/load.o src/info.o
CFLAGS = -O2 -G0 -Wall -ffp-contract=off $(EXTRA)
# libc first: the libraries it shares with the program must be pulled in once, or their import tables are torn apart
LIBS = -lpsppower -lpspaudio -lpspumd -lpspwlan -lpsphprm -lc -lcglue -lc -lpsputility -lpspnet_inet -lpspgum -lpspgu -lpspge -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSP Health Check
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG
BUILD_PRX = 1
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
