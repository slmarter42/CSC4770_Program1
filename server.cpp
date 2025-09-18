#include "tuplespace.h"
#include <iostream>
#include <thread>
#include <sstream>
#include <arpa/inet.h>
#include <unistd.h>
#include <any>
#include <vector>

using namespace std;

// tuplespace.cpp declarations
class TupleSpace;
extern TupleSpace globalTupleSpace;
string describe_tuple(const vector<any>&);
vector<any> parse_tuple(const string&, bool);

/*
Function: void handle_client (int sock)
Author: Seth Marter

Parameters: int sock - client socket file descriptor
Description: Handles client requests by receiving commands, 
             parsing them, executing tuple space operations, and sending responses.
Returns: none
*/
void handle_client(int sock){
    // receive command
    char resp_buf[2048];
    ssize_t resp_bytes = recv(sock, resp_buf, sizeof(resp_buf)-1, 0); // leave space for null terminator
    if(resp_bytes <= 0){
        close(sock);
        return;
    }
    resp_buf[resp_bytes] = '\0';

    // parse command into type and tuple
    string line(resp_buf);
    istringstream iss(line);
    string command, arg;
    // read in command
    iss >>command;

    // read the rest of the line as argument (tuple)
    getline(iss, arg);
    if(!arg.empty() && arg[0]==' '){ 
        arg = arg.substr(1);
    }

    // determine if command may have a ? for wildcard search
    bool is_wildcard_field = (command == "-rd" || command == "-in");
    auto parsed_tuple = parse_tuple(arg, is_wildcard_field);

    // execute command in tuple space
    if(command == "-out"){
        globalTupleSpace.out(parsed_tuple);
        string resp = "Tuple with " + describe_tuple(parsed_tuple) + " stored in tuple space.\n";
        send(sock, resp.c_str(), resp.size(), 0);
    }
    else if(command == "-rd"){
        // use auto on tuple resp for type any
        auto tuple_resp = globalTupleSpace.rd(parsed_tuple);
        string resp = "Matched tuple: " + describe_tuple(tuple_resp)+"\n";
        send(sock, resp.c_str(), resp.size(), 0);
    }
    else if(command == "-in"){
        auto tuple_resp = globalTupleSpace.in(parsed_tuple);
        string resp = "Removed tuple: " + describe_tuple(tuple_resp)+"\n";
        send(sock, resp.c_str(), resp.size(), 0);
    }
    else{
        string resp="Unknown command\n";
        send(sock,resp.c_str(),resp.size(),0);
    }
    close(sock);
}

int main(){
    // setup server socket
    int server_socket = socket(AF_INET,SOCK_STREAM,0);
    int opt = 1; // set socket options to reuse address
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); // avoid "Address already in use" error with SO_REUSEADDR

    // configure server address
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    // bind and listen
    bind(server_socket, (sockaddr*)&addr, sizeof(addr));
    listen(server_socket, 5);
    cout<< "Server running, listening to port 8080\n";

    // accept connections and handle clients in separate threads
    while(true){
        // sockaddr_in and socklen_t for accept
        sockaddr_in caddr; 
        socklen_t clen = sizeof(caddr);
        int client = accept(server_socket, (sockaddr*)&caddr, &clen);
        thread(handle_client, client).detach();
    }
    close(server_socket);
    return 0;
}