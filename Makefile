# Makefile para libxenon (Xbox 360)
# Requer o toolchain instalado e a variavel DEVKITXENON (padrao: /usr/local/xenon)

DEVKITXENON ?= /usr/local/xenon
export PATH := $(DEVKITXENON)/bin:$(PATH)

TARGET  := snake360
CXX     := xenon-g++
OBJCOPY := xenon-objcopy

CXXFLAGS := -O2 -Wall -m32 -mcpu=cell -mtune=cell -mno-altivec \
            -fno-pic -fno-exceptions -fno-rtti \
            -I$(DEVKITXENON)/usr/include
LDFLAGS  := -n -T $(DEVKITXENON)/app.lds -L$(DEVKITXENON)/usr/lib \
            -L$(DEVKITXENON)/xenon/lib/32
LIBS     := -lxenon -lm

all: $(TARGET).elf32

$(TARGET).elf: main.o
	$(CXX) -o $@ $^ $(LDFLAGS) $(LIBS)

$(TARGET).elf32: $(TARGET).elf
	$(OBJCOPY) -O elf32-powerpc --adjust-vma 0x80000000 $< $@

main.o: main.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f *.o *.elf *.elf32

.PHONY: all clean
