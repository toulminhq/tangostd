CC      ?= cc
AR      ?= ar
PREFIX  ?= /usr/local

# 개발 중에는 로컬 toulmin/c 포트를 참조한다(배포용 의존 방식은 미정).
TOULMIN     ?= ../../toulmin/c
TOULMIN_LIB := $(TOULMIN)/libtoulmin.a

CFLAGS  ?= -std=c11 -Wall -Wextra -Werror
CFLAGS  += -Iinclude -I$(TOULMIN)/include
# OpenSSL(libcrypto: HMAC·SHA·AES·난수), libxcrypt(bcrypt)
LDLIBS  := -lcrypto -lcrypt -lm

SRC  := $(wildcard src/*/*.c)
OBJ  := $(patsubst src/%.c,build/obj/%.o,$(SRC))
HDR  := $(wildcard include/tangostd/*.h) $(wildcard src/*/*.h)

# tests/<패키지>/ 하나가 시험 실행 파일 하나(build/test_<패키지>)
TDIRS := $(patsubst tests/%/,%,$(wildcard tests/*/))
TBINS := $(addprefix build/test_,$(TDIRS))

.PHONY: build test install clean

build: libtangostd.a

$(TOULMIN_LIB):
	$(MAKE) -C $(TOULMIN) build

build/obj/%.o: src/%.c $(HDR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

libtangostd.a: $(OBJ)
	$(AR) rcs $@.tmp $^
	mv $@.tmp $@

.SECONDEXPANSION:
build/test_%: $$(wildcard tests/%/*.c) tests/runner.c tests/test.h libtangostd.a $(TOULMIN_LIB)
	@mkdir -p build
	$(CC) $(CFLAGS) -Itests $(filter %.c,$^) libtangostd.a $(TOULMIN_LIB) $(LDLIBS) -o $@

# 시험은 c/ 폴더에서 돈다(Registry.Check가 src/<패키지>를 훑는다).
test: $(TBINS)
	@fail=0; for t in $(TBINS); do printf '%-28s ' "$$t"; ./$$t || fail=1; done; exit $$fail

install: libtangostd.a
	install -d $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/include/tangostd
	install -m 644 libtangostd.a $(DESTDIR)$(PREFIX)/lib/
	install -m 644 include/tangostd/*.h $(DESTDIR)$(PREFIX)/include/tangostd/
	install -d $(DESTDIR)$(PREFIX)/lib/pkgconfig
	sed "s|@PREFIX@|$(PREFIX)|" tangostd.pc.in > $(DESTDIR)$(PREFIX)/lib/pkgconfig/tangostd.pc

clean:
	rm -rf libtangostd.a build
