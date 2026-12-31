CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -O2
.PHONY: test clean
libmaps.so: map_data.c map_data.h
	$(CC) $(CFLAGS) -shared -fPIC map_data.c -o $@
libtiles.so: map_data.c map_tiles.c map_geometry.c map_data.h map_tiles.h map_geometry.h
	$(CC) $(CFLAGS) -shared -fPIC map_data.c map_tiles.c map_geometry.c -o $@
test: libmaps.so libtiles.so
	python3 test_map_data.py
	python3 test_map_tiles.py
	python3 test_map_geometry.py
clean:
	rm -f libmaps.so libtiles.so
