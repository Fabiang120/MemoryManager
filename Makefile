CC := g++
CFLAGS := -Wall -std=c++17

SRCS := MemoryManager.cpp MemoryManagerU.cpp
OBJS := $(SRCS:.cpp=.o)

LIB := libMemoryManager.a

all: clean $(LIB)

$(LIB): $(OBJS)
	ar rcs $@ $^

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(LIB)

.PHONY: all clean

