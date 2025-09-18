# Listen Linda Tuple Space Server in C++

## Author

Seth Marter - slmarter42@tntech.edu
## Overview / Design Explanation

This project implements the Linda server model in C++. The server listens for incoming client connections and manually parses messages.
Clients can send messages in the form of any-size Tuples, which the server can store, retrieve, or delete based on the client's request.
Wildcards are supported in retrieval and deletion operations.

A shared tuple space is maintained on the server, allowing clients to interact with it concurrently. The TupleSpace class manages the storage and retrieval of tuples. It is used by the server to handle client requests. TupleSpace contains the functions for parsing tuples, accepting tuples as command line strings and parsing them into a vector of variants. Tuples are sent as their human-readable string representation, i.e. ("Tuple", 13, ?) for maximum clarity. Datatypes of string, int64, and double are supported, with type any for wildcards. The parsing functions have consideration for edge cases and unsupported types.

The server uses multi-threading to handle multiple clients concurrently and ensures thread safety with mutexes. The server and client communicate on port 8080. Each provide handling for unexpected inputs and errors in proper API usage. A possible secruity consideration and future enhancmenet is to implement rate limiting and to limit the number of client connections.

Run `make test` to see the unit tests for a quick start. It will build the project, run the server in the background, and execute the tests.


## Features

- **Multi-client support:** The server can handle multiple clients concurrently.
- **Wildcard handling:** Clients can use `?` as a wildcard in retrieval and deletion operations.
- **Tuple Space:** Custom implementation of a tuple space for storing and managing tuples.
- **Manual Parsing:** The tuple is sent as a string via the command line and manually parsed by the server.
- **Makefile for automation:** Easily build, run, and clean the project using `make` commands.

## Requirements

- C++11 or higher

## Running the Project

Quick Start- Build client, server, start server, and run tests:
   ```sh
   make test
   ```

## Additional make Commands

### Compile All

Run the following command to build all components:

```sh
make all
```
Or to both build components and run the server in the background:

```sh
make all-run
```

### Start the Serer

Build and start the server with:

```sh
make run-server
```

To build the client (to run use ./client -out|in|rd ("Tuple", 13, ?) ):

```sh
make run-client
```

### Stopping the Server

To stop the server run:

```sh
make stop-server
```


### Cleaning Up

To remove project artifacts, run:

```sh
make clean
```

## Possible Future Enhancements

- Implementing authentication for clients.
- Adding encrypted stored and access logs.
- Rate limiting and max client connections.

