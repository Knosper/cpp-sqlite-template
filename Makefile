NAME = app

CC = gcc
CXX = g++
WINDRES = windres

UNAME_S := $(shell uname -s)

CXXFLAGS = -O2 -Wall -Wextra -Werror -MMD -MP -std=c++14 -Iinclude -Ithird_party -Ithird_party/sqlite3
SQLITE_CFLAGS = -O2 -MMD -MP -Iinclude -Ithird_party -Ithird_party/sqlite3 \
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
		src/http/api_health.cpp \
		src/http/responses.cpp \
		src/service/dashboard_service.cpp \
		src/service/health_service.cpp \
		src/feature/feature.cpp \
		src/util/path_utils.cpp \
		src/util/logger.cpp

SQLITE_SRC = third_party/sqlite3/sqlite3.c
SQLITE_OBJ = build/third_party/sqlite3/sqlite3.o

OBJ = $(SRC:src/%.cpp=build/%.o)

RES =
RES_OBJ =
DLLS =

ifneq (,$(filter MINGW% MSYS% CYGWIN%,$(UNAME_S)))
	CXXFLAGS += -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DNOGDI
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

# Writes the default config file to $(1).
define WRITE_CONF
	printf '%s\n' "host=127.0.0.1" "port=8080" "db_path=./app.db" \
		"web_dir=./resources/web" "log_level=info" "# log_file=./app.log" > $(1)
endef

$(CONF_FILE):
	$(call WRITE_CONF,$(CONF_FILE))
	@echo "Created default $(CONF_FILE)"

build/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(SQLITE_OBJ): $(SQLITE_SRC)
	mkdir -p $(dir $@)
	$(CC) $(SQLITE_CFLAGS) -c $< -o $@

build/appres.o: $(RES)
	mkdir -p build
	$(WINDRES) $(RES) -O coff -o $@

release: $(TARGET)
	rm -rf $(RELEASE_DIR)
	mkdir -p $(RELEASE_DIR)/resources/web
	cp $(TARGET) $(RELEASE_DIR)/
	cp -r resources/web/. $(RELEASE_DIR)/resources/web/
	$(call WRITE_CONF,$(RELEASE_DIR)/conf.ini)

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
	@echo CXXFLAGS=$(CXXFLAGS)
	@echo SQLITE_CFLAGS=$(SQLITE_CFLAGS)
	@echo LDFLAGS=$(LDFLAGS)
	@echo LDLIBS=$(LDLIBS)
	@echo RES=$(RES)
	@echo RES_OBJ=$(RES_OBJ)
	@echo SQLITE_OBJ=$(SQLITE_OBJ)

-include $(OBJ:.o=.d) $(SQLITE_OBJ:.o=.d)

.PHONY: all clean fclean re print release