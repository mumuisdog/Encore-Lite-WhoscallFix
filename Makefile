# make package                                  rootless (default)
# make package THEOS_PACKAGE_SCHEME=roothide    needs https://github.com/roothide/theos
# make package THEOS_PACKAGE_SCHEME=            rootful
# ./build.sh                                    all of them, plus the TrollFools dylib
TARGET := iphone:clang:16.5:15.0
ARCHS = arm64
THEOS_PACKAGE_SCHEME ?= rootless
INSTALL_TARGET_PROCESSES = Whoscall

include $(THEOS)/makefiles/common.mk

TWEAK_NAME = WhoscallFix
WhoscallFix_FILES = WhoscallFix.c LiveCallerID.S
WhoscallFix_CFLAGS = -DWHOSCALLFIX_VERSION='"$(shell sed -n "s/^Version: *//p" control)"'
WhoscallFix_FRAMEWORKS = CoreFoundation
WhoscallFix_LDFLAGS = -L$(SYSROOT)/usr/lib/swift -lswiftCore
# No Logos and no hooks: Substrate / ElleKit is not linked.

include $(THEOS_MAKE_PATH)/tweak.mk
