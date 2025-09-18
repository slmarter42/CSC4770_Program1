#include <iostream>
#include <string>
#include <arpa/inet.h> // For socket encoding
#include <unistd.h> // For close()
#include <cstring> // For strerror
#include <cerrno> // For errno

using namespace std;

int main(int argc, char* argv[])
{
    // check command line arguments
    if(argc < 3){
        cout<< "Valid Arguments (Tuples): " <<argv[0] << " -out '(...)' , -rd '(...)' , -in '(...)'\n";
        return 1;
    }
    string command = argv[1];
    string tuple = argv[2];

    int sock = socket(AF_INET, SOCK_STREAM, 0);

    // define server address
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);


    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
    // establish server connection
    if(connect(sock, (sockaddr*)&server, sizeof(server)) < 0){
        cout<< "Connection failed: "<< strerror(errno);
        return 1;
    }

    // build message (command + tuple + newline delimiter for server)
    string out = command + " " + tuple + "\n";

    // send request to server and receive response
    send(sock, out.c_str(), out.size(), 0);
    char resp_buffer[2048];
    ssize_t resp_bytes = recv(sock, resp_buffer, sizeof(resp_buffer)-1, 0); // sizeof(resp_buffer)-1 to leave space for null terminator

    // print server response
    if(resp_bytes > 0){
        resp_buffer[resp_bytes] = '\0';
        cout<< resp_buffer;
    }

    close(sock);

    return 0;
}
