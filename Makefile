# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

# Executable names
DAEMON = daemon
CLI = cli

# Source files
DAEMON_SRC = daemon.cpp
CLI_SRC = cli.cpp

# Object files
DAEMON_OBJ = $(DAEMON_SRC:.cpp=.o)
CLI_OBJ = $(CLI_SRC:.cpp=.o)

# Default target
all: $(DAEMON) $(CLI)

# Rule to build the daemon
$(DAEMON): $(DAEMON_OBJ)
	$(CXX) $(CXXFLAGS) -o $(DAEMON) $(DAEMON_OBJ)

# Rule to build the CLI
$(CLI): $(CLI_OBJ)
	$(CXX) $(CXXFLAGS) -o $(CLI) $(CLI_OBJ)

# Rule to compile source files into object files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean up build files
clean:
	rm -f $(DAEMON) $(CLI) $(DAEMON_OBJ) $(CLI_OBJ)

# Phony targets
.PHONY: all clean

