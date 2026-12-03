CC       ?= gcc
CFLAGS   ?= -W -Wall -Wextra -std=c99
CPPFLAGS += -I3rdParty/clipper2c/include

CLIPPER_DIR   := 3rdParty/clipper2c
CLIPPER_BUILD := $(CLIPPER_DIR)/build
CLIPPER_LIB   := $(CLIPPER_BUILD)/libclipper2c.a

LDFLAGS  += -L$(CLIPPER_BUILD)
LDLIBS   += -lclipper2c -lstdc++ -lm

TARGET   := main
SRC      := src/main.c
OBJS     := $(SRC:.c=.o)

.PHONY: all clean distclean Optimize Open

all: $(TARGET)

$(TARGET): $(OBJS) $(CLIPPER_LIB)
	$(CC) $(OBJS) $(LDFLAGS) $(LDLIBS) -o $(TARGET)

$(CLIPPER_LIB):
	cmake -S $(CLIPPER_DIR) -B $(CLIPPER_BUILD) \
		-DCMAKE_BUILD_TYPE=Release \
		-DBUILD_SHARED_LIBS=OFF
	cmake --build $(CLIPPER_BUILD) -j$(shell nproc)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)

distclean: clean
	rm -rf $(CLIPPER_BUILD)

Optimize:
	$(MAKE) clean
	$(MAKE) CFLAGS="-Wall -Wextra -std=c99 -Ofast -ffast-math -flto" LDFLAGS="$(LDFLAGS) -Ofast -flto"

Open:
	gimp differenceOutput.ppm
Windows:
	$(MAKE) clean
	$(MAKE) CC=x86_64-w64-mingw32-gcc CXX=x86_64-w64-mingw32-g++ LDFLAGS="-L3rdParty/clipper2c/build -static" TARGET=diffDetection.exe CFLAGS="-Wall -Wextra -std=c99 -Ofast -ffast-math -flto" LDFLAGS="$(LDFLAGS) -Ofast -flto"