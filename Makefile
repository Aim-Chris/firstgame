CC = x86_64-w64-mingw32-gcc
RAYLIB = raylib-5.5_win64_mingw-w64
CFLAGS = -I. -I $(RAYLIB)/include
LDFLAGS = -L $(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm -static -lws2_32

# every .c / .h in the project root, one folder deep, and two folders deep
SRCS = $(filter-out $(RAYLIB)/%, $(wildcard *.c */*.c */*/*.c))
HDRS = $(filter-out $(RAYLIB)/%, $(wildcard *.h */*.h */*/*.h))

game.exe: $(SRCS) $(HDRS)
	$(CC) $(SRCS) -o game.exe $(CFLAGS) $(LDFLAGS)

run: game.exe
	./game.exe

clean:
	rm -f game.exe