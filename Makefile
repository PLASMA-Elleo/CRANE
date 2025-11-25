CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -I./src/include -O2 -MMD -MP

SRCDIR := src/lib
INCDIR := src/include
BINDIR := bin
OBJDIR := build

LIB_SOURCES := $(shell find $(SRCDIR) -name '*.cpp')
LIB_OBJECTS := $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(LIB_SOURCES))

MAIN_SRC := CFGCompilation.cpp
MAIN_OBJ := $(OBJDIR)/CFGCompilation.o

TARGET := $(BINDIR)/CFGCompilation

all: $(TARGET)

$(TARGET): $(LIB_OBJECTS) $(MAIN_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(MAIN_OBJ): $(MAIN_SRC)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJDIR) $(BINDIR)

-include $(LIB_OBJECTS:.o=.d)
-include $(MAIN_OBJ:.o=.d)

.PHONY: all clean