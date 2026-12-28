EE_BIN = HOSPITAL.ELF
FRAME_DIAG_ENABLED ?= 1
EE_OBJS = src/main.o src/frame_diag.o src/game.o src/balance_telemetry.o src/map.o src/construction.o src/environment.o src/disease.o src/patient.o src/patient_queue.o src/staff.o src/events.o src/economy.o src/save.o src/audio.o src/gfx.o src/render3d.o src/room_assets.o src/fx.o src/ui.o
EE_CFLAGS += -Wall -Wextra -DFRAME_DIAG_ENABLED=$(FRAME_DIAG_ENABLED)
EE_INCS += -I$(GSKIT)/include
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS += -lgskit -ldmakit -lpad -lmc -laudsrv -lpatches -lm
all: $(EE_BIN)

.PHONY: test release
release:
	$(MAKE) clean
	$(MAKE) FRAME_DIAG_ENABLED=0

test:
	gcc -std=c99 -Wall -Wextra -Isrc tests/test_map.c src/map.c -o /tmp/hospital-map-tests
	/tmp/hospital-map-tests
	gcc -std=c99 -Wall -Wextra -Isrc tests/test_construction.c src/construction.c src/map.c -o /tmp/hospital-room-tests
	/tmp/hospital-room-tests
	gcc -std=c99 -Wall -Wextra -Isrc tests/test_fifo.c src/patient_queue.c -o /tmp/hospital-fifo-tests
	/tmp/hospital-fifo-tests
	gcc -std=c99 -Wall -Wextra -Itests/ps2_stubs -Isrc tests/test_save_fixtures.c -o /tmp/hospital-save-fixtures
	/tmp/hospital-save-fixtures
	python3 tests/test_contracts.py
	gcc -std=c99 -Wall -Wextra -Isrc tests/test_balance_telemetry.c src/balance_telemetry.c -o /tmp/hospital-balance-telemetry-tests
	/tmp/hospital-balance-telemetry-tests

src/thai_font.h: assets/fonts/NotoSansThai-Regular.ttf.b64 tools/gen_thai_font.py
	python3 tools/gen_thai_font.py

src/gfx.o: src/thai_font.h
$(EE_OBJS): $(wildcard src/*.h) Makefile
src/audio.o: src/audsrv_irx.h
src/audsrv_irx.h: $(PS2SDK)/iop/irx/audsrv.irx
	( echo 'static unsigned char audsrv_irx[] __attribute__((aligned(16))) = {'; od -An -v -tu1 $< | awk '{for(i=1;i<=NF;i++) printf "%s,",$$i}'; echo '};' ) > $@

clean:
	rm -f $(EE_BIN) $(EE_OBJS) src/audsrv_irx.h src/thai_font.h assets/fonts/NotoSansThai-Regular.ttf
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
