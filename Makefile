NAME = app

CC = gcc
CXX = g++
WINDRES = windres

UNAME_S := $(shell uname -s)

CFLAGS = -Wall -Wextra -Werror -MMD -MP -Iinclude -Ithird_party -Ithird_party/sqlite3
CXXFLAGS = -Wall -Wextra -Werror -MMD -MP -std=c++14 -Iinclude -Ithird_party -Ithird_party/sqlite3
SQLITE_CFLAGS = -MMD -MP -Iinclude -Ithird_party -Ithird_party/sqlite3 \
	-Wno-unused-parameter -Wno-unused-but-set-variable

LDLIBS =
LDFLAGS =

TARGET = $(NAME)
CONF_FILE = conf.ini
RELEASE_DIR = release

SRC =	src/main.cpp \
		src/app/config.cpp \
		src/app/paths.cpp \
		src/app/shutdown_controller.cpp \
		src/db/database.cpp \
		src/db/schema.cpp \
		src/db/dashboard_repository.cpp \
		src/http/server.cpp \
		src/http/routes.cpp \
		src/http/static_files.cpp \
		src/http/api_health.cpp \
		src/http/responses.cpp \
		src/service/dashboard_service.cpp \
		src/service/health_service.cpp \
		src/feature/feature.cpp \
		src/util/path_utils.cpp \
		src/util/logger.cpp

SQLITE_SRC = third_party/sqlite3/sqlite3.c
SQLITE_OBJ = build/third_party/sqlite3/sqlite3.o
SQLITE_DEP = build/third_party/sqlite3/sqlite3.d

OBJ = $(SRC:src/%.cpp=build/%.o)

RES =
RES_OBJ =
DLLS =

ifneq (,$(filter MINGW% MSYS% CYGWIN%,$(UNAME_S)))
	CFLAGS += -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00
	CXXFLAGS += -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00
	SQLITE_CFLAGS += -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00
	LDFLAGS += -static -static-libgcc -static-libstdc++
	LDLIBS += -lws2_32
	TARGET = $(NAME).exe
	RES = resources/app.rc
	RES_OBJ = build/appres.o
endif

all: $(TARGET) $(CONF_FILE)

$(TARGET): $(OBJ) $(SQLITE_OBJ) $(RES_OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) $(SQLITE_OBJ) $(RES_OBJ) -o $(TARGET) $(LDFLAGS) $(LDLIBS)

$(CONF_FILE):
	@if [ ! -f "$(CONF_FILE)" ]; then \
		echo "host=127.0.0.1" > $(CONF_FILE); \
		echo "port=8080" >> $(CONF_FILE); \
		echo "db_path=./app.db" >> $(CONF_FILE); \
		echo "web_dir=./resources/web" >> $(CONF_FILE); \
		echo "log_level=info" >> $(CONF_FILE); \
		echo "# log_file=./app.log" >> $(CONF_FILE); \
		echo "Created default $(CONF_FILE)"; \
	fi

build/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/third_party/sqlite3/sqlite3.o: third_party/sqlite3/sqlite3.c
	mkdir -p $(dir $@)
	$(CC) $(SQLITE_CFLAGS) -c $< -o $@

build/appres.o: $(RES)
	mkdir -p build
	$(WINDRES) $(RES) -O coff -o $@

define MAKE_RELEASE_CONF
	echo "host=127.0.0.1" > $(RELEASE_DIR)/conf.ini
	echo "port=8080" >> $(RELEASE_DIR)/conf.ini
	echo "db_path=./app.db" >> $(RELEASE_DIR)/conf.ini
	echo "web_dir=./resources/web" >> $(RELEASE_DIR)/conf.ini
	echo "log_level=info" >> $(RELEASE_DIR)/conf.ini
	echo "# log_file=./app.log" >> $(RELEASE_DIR)/conf.ini
endef

ifneq (,$(filter MINGW% MSYS% CYGWIN%,$(UNAME_S)))

release-linux:
	@echo "ERROR: release-linux is not supported on this platform ($(UNAME_S)). Use 'make release-windows' instead." >&2; exit 1

release-windows: $(NAME).exe
	rm -rf $(RELEASE_DIR)
	mkdir -p $(RELEASE_DIR)/resources/web
	cp $(NAME).exe $(RELEASE_DIR)/
	cp -r resources/web/. $(RELEASE_DIR)/resources/web/
	$(MAKE_RELEASE_CONF)

release: release-windows

else

release-windows:
	@echo "ERROR: release-windows is not supported on this platform ($(UNAME_S)). Use 'make release-linux' instead." >&2; exit 1

release-linux: $(NAME)
	rm -rf $(RELEASE_DIR)
	mkdir -p $(RELEASE_DIR)/resources/web
	cp $(NAME) $(RELEASE_DIR)/
	cp -r resources/web/. $(RELEASE_DIR)/resources/web/
	$(MAKE_RELEASE_CONF)

release: release-linux

endif

clean:
	rm -rf build

fclean: clean
	rm -f $(TARGET)
	rm -rf $(RELEASE_DIR)
	rm -f app.db

re: fclean all

print:
	@echo UNAME_S=$(UNAME_S)
	@echo TARGET=$(TARGET)
	@echo CONF_FILE=$(CONF_FILE)
	@echo CFLAGS=$(CFLAGS)
	@echo CXXFLAGS=$(CXXFLAGS)
	@echo SQLITE_CFLAGS=$(SQLITE_CFLAGS)
	@echo LDFLAGS=$(LDFLAGS)
	@echo LDLIBS=$(LDLIBS)
	@echo RES=$(RES)
	@echo RES_OBJ=$(RES_OBJ)
	@echo SQLITE_OBJ=$(SQLITE_OBJ)

-include $(OBJ:.o=.d) $(SQLITE_DEP)

.PHONY: all clean fclean re print release release-linux release-windows