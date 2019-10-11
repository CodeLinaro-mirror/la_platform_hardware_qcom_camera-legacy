# Build camera HAL test application binary
bin_PROGRAMS = camera_hal_test

camera_hal_test_SOURCES = QCamera2HALTest.cpp

AM_CFLAGS = -Wall -Wextra -Werror -Wno-unused-parameter -O0

if TARGET_USES_LIBGBM
AM_CXXFLAGS = -D__LIBGBM__
endif

camera_hal_test_CPPFLAGS  = -I$(WORKSPACE)/display/display-hal/libgralloc
camera_hal_test_CPPFLAGS += -I$(WORKSPACE)/hardware/libhardware/include/hardware
camera_hal_test_CPPFLAGS += -I$(WORKSPACE)/frameworks/av/include

camera_hal_test_LDFLAGS   = -ldl
camera_hal_test_LDFLAGS  += -lutils
camera_hal_test_LDFLAGS  += -lcutils
camera_hal_test_LDFLAGS  += -llog
camera_hal_test_LDFLAGS  += -lhardware
camera_hal_test_LDFLAGS  += -lcamera_client
camera_hal_test_LDFLAGS  += -lbinder
camera_hal_test_LDFLAGS  += -lgbm
