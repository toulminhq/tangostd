CC      ?= cc
AR      ?= ar
PREFIX  ?= /usr/local

# 개발 중에는 로컬 tangine/c 포트를 참조한다(배포용 의존 방식은 미정).
TANGINE     ?= ../../tangine/c
TANGINE_LIB := $(TANGINE)/libtangine.a

CFLAGS  ?= -std=c11 -Wall -Wextra -Werror
CFLAGS  += -Iinclude -I$(TANGINE)/include
# OpenSSL(libcrypto: HMAC·SHA·AES·난수), libxcrypt(bcrypt)
LDLIBS  := -lcrypto -lcrypt -lm

SRC  := $(wildcard src/*/*.c)
OBJ  := $(patsubst src/%.c,build/obj/%.o,$(SRC))
HDR  := $(wildcard include/tangstd/*.h) $(wildcard src/*/*.h)

# tests/<패키지>/ 하나가 시험 실행 파일 하나(build/test_<패키지>)
TDIRS := $(patsubst tests/%/,%,$(wildcard tests/*/))
TBINS := $(addprefix build/test_,$(TDIRS))

.PHONY: build test install clean

build: libtangstd.a

$(TANGINE_LIB):
	$(MAKE) -C $(TANGINE) build

build/obj/%.o: src/%.c $(HDR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

libtangstd.a: $(OBJ)
	$(AR) rcs $@.tmp $^
	mv $@.tmp $@

.SECONDEXPANSION:
build/test_%: $$(wildcard tests/%/*.c) tests/runner.c tests/test.h libtangstd.a $(TANGINE_LIB)
	@mkdir -p build
	$(CC) $(CFLAGS) -Itests $(filter %.c,$^) libtangstd.a $(TANGINE_LIB) $(LDLIBS) -o $@

# 시험은 c/ 폴더에서 돈다(Registry.Check가 src/<패키지>를 훑는다).
test: $(TBINS)
	@fail=0; for t in $(TBINS); do printf '%-28s ' "$$t"; ./$$t || fail=1; done; exit $$fail

install: libtangstd.a
	install -d $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/include/tangstd
	install -m 644 libtangstd.a $(DESTDIR)$(PREFIX)/lib/
	install -m 644 include/tangstd/*.h $(DESTDIR)$(PREFIX)/include/tangstd/
	install -d $(DESTDIR)$(PREFIX)/lib/pkgconfig
	sed "s|@PREFIX@|$(PREFIX)|" tangstd.pc.in > $(DESTDIR)$(PREFIX)/lib/pkgconfig/tangstd.pc

clean:
	rm -rf libtangstd.a build
