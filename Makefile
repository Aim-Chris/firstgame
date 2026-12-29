CC = x86_64-w64-mingw32-gcc
RAYLIB = raylib-5.5_win64_mingw-w64
CFLAGS = -O2 -I. -I $(RAYLIB)/include
LDFLAGS = -L $(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm -static -lws2_32

TARGET = silent_road.exe

SRCS = $(filter-out $(RAYLIB)/%, $(wildcard *.c */*.c */*/*.c))
OBJS = $(SRCS:%.c=build/%.o)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(OBJS:.o=.d)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build $(TARGET)