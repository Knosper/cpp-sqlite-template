NAME = app

CC = gcc
CXX = g++
WINDRES = windres

UNAME_S := $(shell uname -s)

# Build variants (each has its own object directory):
#   make                                  optimised build      -> build/release
#   make DEBUG=1                          -O0 -g build         -> build/debug
#   make test SANITIZE=address,undefined  ASan + UBSan tests   -> build/san-address-undefined
#   make test SANITIZE=thread             TSan tests           -> build/san-thread
# After switching variants run `make re` (or delete ./app) so the binary is relinked.
comma := ,
ifdef SANITIZE
# GCC's -Wmaybe-uninitialized gives false positives in libstdc++ (std::regex)
# under sanitizer instrumentation, so it is switched off in these builds.
OPT = -O1 -g -fno-omit-frame-pointer -fsanitize=$(SANITIZE) -Wno-maybe-uninitialized
BUILD = build/san-$(subst $(comma),-,$(SANITIZE))
LDFLAGS_SAN = -fsanitize=$(SANITIZE)
else ifdef DEBUG
OPT = -O0 -g
BUILD = build/debug
else
OPT = -O2
BUILD = build/release
endif

# Vendored headers are included with -isystem so that warnings in code we do
# not own can never break the build under -Werror.  -Wnull-dereference is left
# out on purpose: GCC 15 reports it inside inlined libstdc++/httplib code.
INCLUDES = -Iinclude -isystem third_party -isystem third_party/sqlite3
WARNINGS = -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Wold-style-cast \
	-Woverloaded-virtual -Werror
CXXFLAGS = $(OPT) $(WARNINGS) -MMD -MP -std=c++17 $(INCLUDES)
# sqlite3.c is vendored upstream code: its warnings are not ours to fix (e.g.
# newer glibc's const-correct strchr/strrchr), so they are silenced with -w.
SQLITE_CFLAGS = $(OPT) -w -MMD -MP -DSQLITE_DQS=0 -DSQLITE_THREADSAFE=1

LDLIBS =
LDFLAGS = $(LDFLAGS_SAN)

TARGET = $(NAME)
CONF_FILE = conf.ini
RELEASE_DIR = release

# Every .cpp under src/ is built; main.cpp is left out of the test binary.
SRC = $(sort $(wildcard src/*.cpp src/*/*.cpp))
LIB_SRC = $(filter-out src/main.cpp,$(SRC))
TEST_SRC = $(sort $(wildcard tests/*.cpp))

OBJ = $(SRC:src/%.cpp=$(BUILD)/%.o)
LIB_OBJ = $(LIB_SRC:src/%.cpp=$(BUILD)/%.o)
TEST_OBJ = $(TEST_SRC:tests/%.cpp=$(BUILD)/tests/%.o)
TEST_BIN = $(BUILD)/run_tests

SQLITE_SRC = third_party/sqlite3/sqlite3.c
SQLITE_OBJ = $(BUILD)/third_party/sqlite3/sqlite3.o

RES =
RES_OBJ =

ifneq (,$(filter MINGW% MSYS% CYGWIN%,$(UNAME_S)))
	CXXFLAGS += -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DNOGDI
	SQLITE_CFLAGS += -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00
	LDFLAGS += -static -static-libgcc -static-libstdc++
	LDLIBS += -lws2_32
	TARGET = $(NAME).exe
	TEST_BIN = $(BUILD)/run_tests.exe
	RES = resources/app.rc
	RES_OBJ = $(BUILD)/appres.o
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

$(BUILD)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/tests/%.o: tests/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(SQLITE_OBJ): $(SQLITE_SRC)
	@mkdir -p $(dir $@)
	$(CC) $(SQLITE_CFLAGS) -c $< -o $@

$(BUILD)/appres.o: $(RES)
	@mkdir -p $(BUILD)
	$(WINDRES) $(RES) -O coff -o $@

$(TEST_BIN): $(LIB_OBJ) $(TEST_OBJ) $(SQLITE_OBJ)
	$(CXX) $(CXXFLAGS) $(LIB_OBJ) $(TEST_OBJ) $(SQLITE_OBJ) -o $@ $(LDFLAGS) $(LDLIBS)

test: $(TEST_BIN)
	./$(TEST_BIN)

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
	rm -f app.db app.db-wal app.db-shm

re: fclean all

print:
	@echo UNAME_S=$(UNAME_S)
	@echo BUILD=$(BUILD)
	@echo TARGET=$(TARGET)
	@echo CXXFLAGS=$(CXXFLAGS)
	@echo SQLITE_CFLAGS=$(SQLITE_CFLAGS)
	@echo LDFLAGS=$(LDFLAGS)
	@echo LDLIBS=$(LDLIBS)
	@echo SRC=$(SRC)
	@echo TEST_SRC=$(TEST_SRC)

-include $(OBJ:.o=.d) $(TEST_OBJ:.o=.d) $(SQLITE_OBJ:.o=.d)

.PHONY: all test clean fclean re print release
