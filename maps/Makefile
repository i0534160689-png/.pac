CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -O2
.PHONY: test clean
libmaps.so: map_data.c map_data.h
	$(CC) $(CFLAGS) -shared -fPIC map_data.c -o $@
libtiles.so: map_data.c map_tiles.c map_geometry.c map_graph.c map_route.c nav_view.c map_data.h map_tiles.h map_geometry.h map_graph.h map_route.h nav_view.h
	$(CC) $(CFLAGS) -shared -fPIC map_data.c map_tiles.c map_geometry.c map_graph.c map_route.c nav_view.c -o $@
test: libmaps.so libtiles.so
	python3 test_map_data.py
	python3 test_map_tiles.py
	python3 test_map_geometry.py
	python3 test_map_graph.py
	python3 test_map_route.py
clean:
	rm -f libmaps.so libtiles.so
