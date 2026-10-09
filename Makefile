# Host-side checks for the brush-head reset project.
# The Flipper app itself is built with ufbt (see README).

.PHONY: test test-c test-py test-cross check-version icon clean

test: test-c test-py test-cross check-version ## run all host checks

test/test_pwd: soniclear_pwd.c soniclear_pwd.h test/test_pwd.c
	cc -Wall -Wextra -I. soniclear_pwd.c test/test_pwd.c -o test/test_pwd

test-c: test/test_pwd ## compile & run the C password unit test
	./test/test_pwd

test-cross: test/test_pwd ## C vs Python password implementations on 500 vectors
	python3 test/cross_check.py | ./test/test_pwd -

# The version lives in two places (the C header for the About screen, application.fam for
# the .fap metadata); fail if they drift apart.
check-version: ## soniclear_i.h and application.fam must agree
	@h=$$(sed -n 's/^#define SONICLEAR_VERSION "\(.*\)"/\1/p' soniclear_i.h); \
	 f=$$(sed -n 's/.*fap_version="\(.*\)".*/\1/p' application.fam); \
	 if [ -z "$$h" ] || [ "$$h" != "$$f" ]; then \
	   echo "version mismatch: soniclear_i.h=$$h application.fam=$$f"; exit 1; \
	 else echo "version $$h OK"; fi

test-py: ## run the Python host-tool self-test
	python3 soniclear.py --selftest

icon: ## regenerate the app icon (needs Pillow)
	python3 gen_icon.py

clean:
	rm -f test/test_pwd
