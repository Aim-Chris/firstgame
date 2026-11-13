CC = x86_64-w64-mingw32-gcc
RAYLIB = raylib-5.5_win64_mingw-w64
CFLAGS = -I $(RAYLIB)/include
LDFLAGS = -L $(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm -static

game.exe: main.c
	$(CC) main.c -o game.exe $(CFLAGS) $(LDFLAGS)

run: game.exe
	./game.exe

clean:
	rm -f game.exe