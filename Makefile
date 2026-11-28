CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O3 -Iinclude
CXXFLAGS += $(shell pkg-config --cflags cpp-httplib)
LDLIBS = $(shell pkg-config --libs cpp-httplib)

TARGET = udsf
SRCS = src/api.cpp src/storage.cpp src/main.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
