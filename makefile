CC      := gcc
CFLAGS  := -Wall -Wextra -O2 -Ilibs -MMD -MP
LDFLAGS :=
LDLIBS  := -lasound -lncurses -lpthread -lm

TARGET  := Chromatic_Tuner
SRCS    := main.c \
           src/capture.c \
           src/ringbuffer.c \
           src/signalProcessing.c \
           src/window.c
OBJS    := $(SRCS:.c=.o)
DEPS    := $(OBJS:.o=.d)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $@ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)