# make run T=測試檔：建置並執行一個測試
ifdef HIL
include shared/hil/hil.mk
else
MOD := $(wildcard shared/modules/*)
FLAGS := -std=gnu11 -O1 -g -Wall -Wextra
INC := -Ivendor -Iinclude -Isrc -Itests -Ishared $(addprefix -I,$(MOD))
run: build/libapp.a
	@gcc $(FLAGS) $(INC) $(T) build/libapp.a -o build/t && ./build/t
build/libapp.a: $(wildcard src/* include/* vendor/* shared/modules/*/*)
	@rm -rf build && mkdir -p build/app build/mod
	@cd build/app && gcc $(FLAGS) $(addprefix -I../../,vendor include src $(MOD)) -c $(addprefix ../../,$(wildcard src/*.c vendor/sim.c))
	@cd build/mod && [ -z "$(MOD)" ] || gcc $(FLAGS) $(addprefix -I../../,$(MOD)) -c $(addprefix ../../,$(wildcard shared/modules/*/*.c))
	@ar rcs $@ build/*/*.o
endif
