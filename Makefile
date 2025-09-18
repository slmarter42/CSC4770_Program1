# Makefile for building and running the tuple space server and client
# Author: Seth Marter
# NOTE: make test will automatically run the server in the background

COMPILER = g++ -std=c++17 -pthread -Wall -Wextra

# source files
SERVER_PATH = server.cpp tuplespace.cpp
CLIENT_PATH = client.cpp

# default target: build both server and client
all: server client

# build and run the server in background
all-run: all run-server

# build server
server: $(SERVER_PATH) tuplespace.h
	$(COMPILER) $(SERVER_PATH) -o server

# build client
client: $(CLIENT_PATH)
	$(COMPILER) $(CLIENT_PATH) -o client

# run server in background
run-server: server
	./server &

# run example test cases (requires server binary and client binary)
test: server client test_cases.sh
	@chmod +x test_cases.sh
	@echo "Running test_cases.sh ..."
	./test_cases.sh

# stop server (if running in background)
stop-server:
	@pkill -f ./server || true

# clean build artifacts
clean:
	rm -f server client

.PHONY: all run-server test stop-server clean
