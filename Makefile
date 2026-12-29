CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -g -Isrc
LDFLAGS  = -lws2_32

SRCS     = src/main.cpp \
           src/core/normalize.cpp \
           src/core/validator.cpp \
           src/ds/taal_cll.cpp \
           src/ds/bol_dll.cpp \
           src/ds/comp_tree.cpp \
           src/ds/timeline.cpp \
           src/ds/comp_hash.cpp \
           src/ds/bol_trie.cpp \
           src/ds/action_stack.cpp \
           src/ds/practice_heap.cpp \
           src/ds/seg_tree.cpp \
           src/io/storage.cpp \
           src/app/manager.cpp \
           src/ui/http_server.cpp

TARGET   = tabla_mgr.exe

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

check: $(TARGET)
	./$(TARGET) --check

clean:
	cmd /c if exist $(TARGET) del /Q $(TARGET)

.PHONY: all run check clean
