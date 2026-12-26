EE_BIN = HOSPITAL.ELF
EE_OBJS = src/main.o
EE_INCS += -I$(GSKIT)/include
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS += -lgskit -ldmakit -lpad -lmc -laudsrv -lm
all: $(EE_BIN)

src/main.o: src/audsrv_irx.h src/render3d.h
src/audsrv_irx.h: $(PS2SDK)/iop/irx/audsrv.irx
	( echo 'static unsigned char audsrv_irx[] __attribute__((aligned(16))) = {'; od -An -v -tu1 $< | awk '{for(i=1;i<=NF;i++) printf "%s,", $i}'; echo '};' ) > $@

clean:
	rm -f $(EE_BIN) $(EE_OBJS) src/audsrv_irx.h
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
