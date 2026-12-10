CC = x86_64-w64-mingw32-gcc
RAYLIB = raylib-5.5_win64_mingw-w64
CFLAGS = -I. -I $(RAYLIB)/include
LDFLAGS = -L $(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm -static -lws2_32

SRCS = main.c world/world.c world/fog.c world/snow.c world/building.c world/road.c world/car.c player/player.c music/music.c window/window.c world/school.c items/item.c items/pistol.c viewmodel/viewmodel.c world/gas_station.c world/corner_building.c main_menu/menu.c net/net.c net/remote.c crosshair/crosshair.c
HDRS = world/world.h player/player.h music/music.h window/window.h crosshair/crosshair.h

game.exe: $(SRCS) $(HDRS)
	$(CC) $(SRCS) -o game.exe $(CFLAGS) $(LDFLAGS)

run: game.exe
	./game.exe

clean:
	rm -f game.exe