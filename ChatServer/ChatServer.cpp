#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;
struct ClientInfo
{
    SOCKET socket;
    string username;
    int udpPort;
};

vector<ClientInfo> clients;
mutex clientsMutex;
void broadcastMessage(const string& message, SOCKET senderSocket)
{
    lock_guard<mutex> lock(clientsMutex);

    for (const ClientInfo& client : clients)
    {
        if (client.socket != senderSocket)
        {
            send(
                client.socket,
                message.c_str(),
                static_cast<int>(message.length()),
                0
            );
        }
    }
}

void sendOnlineUsers(SOCKET clientSocket)
{
    lock_guard<mutex> lock(clientsMutex);

    string userList = "Online users:\n";

    for (const ClientInfo& client : clients)
    {
        userList += "- " + client.username + "\n";
    }

    send(
        clientSocket,
        userList.c_str(),
        static_cast<int>(userList.length()),
        0
    );
}

bool sendPrivateMessage(
    const string& targetUsername,
    const string& message,
    const string& senderUsername
)
{
    lock_guard<mutex> lock(clientsMutex);

    for (const ClientInfo& client : clients)
    {
        if (client.username == targetUsername)
        {
            string privateText =
                "[Private] " + senderUsername + ": " + message;

            int result = send(
                client.socket,
                privateText.c_str(),
                static_cast<int>(privateText.length()),
                0
            );

            return result != SOCKET_ERROR;
        }
    }

    return false;
}
bool getUserUdpPort(
    const string& targetUsername,
    int& udpPort
)
{
    lock_guard<mutex> lock(clientsMutex);

    for (const ClientInfo& client : clients)
    {
        if (client.username == targetUsername)
        {
            udpPort = client.udpPort;
            return true;
        }
    }

    return false;
}
void handleClient(SOCKET clientSocket)
{
    cout << "Client thread started." << endl;

    // 1. 先接收用户名
    // 1. 接收登录信息：username|udpPort
    char loginBuffer[256] = { 0 };

    int loginBytes = recv(
        clientSocket,
        loginBuffer,
        sizeof(loginBuffer) - 1,
        0
    );

    if (loginBytes <= 0)
    {
        cout << "Failed to receive login info." << endl;
        closesocket(clientSocket);
        return;
    }

    loginBuffer[loginBytes] = '\0';

    string loginInfo = loginBuffer;


    // 找到分隔符 |
    size_t separatorPosition = loginInfo.find('|');

    if (separatorPosition == string::npos)
    {
        cout << "Invalid login info." << endl;
        closesocket(clientSocket);
        return;
    }


    // 提取用户名
    string username =
        loginInfo.substr(
            0,
            separatorPosition
        );


    // 提取 UDP 端口
    int udpPort;

    try
    {
        udpPort = stoi(
            loginInfo.substr(
                separatorPosition + 1
            )
        );
    }
    catch (...)
    {
        cout << "Invalid UDP port." << endl;
        closesocket(clientSocket);
        return;
    }


    // 检查 UDP 端口范围
    if (udpPort < 1 || udpPort > 65535)
    {
        cout << "Invalid UDP port range." << endl;
        closesocket(clientSocket);
        return;
    }

    cout << "Login received: "
        << username
        << " | UDP port: "
        << udpPort
        << endl;


    // 2. 把客户端加入在线用户列表
    {
        lock_guard<mutex> lock(clientsMutex);

        clients.push_back(
            { clientSocket, username, udpPort }
        );
    }


    // 3. 广播用户加入消息
    string joinMessage =
        "[System] " + username + " joined the chat.";

    cout << joinMessage << endl;

    broadcastMessage(
        joinMessage,
        clientSocket
    );


    // 4. 持续接收该客户端的消息
    while (true)
    {
        char buffer[1024] = { 0 };

        int bytesReceived = recv(
            clientSocket,
            buffer,
            sizeof(buffer) - 1,
            0
        );

        if (bytesReceived > 0)
        {
            buffer[bytesReceived] = '\0';

            string message = buffer;
            // 查询指定用户的 UDP 端口
            if (message.rfind("/udpinfo ", 0) == 0)
            {
                string targetUsername = message.substr(9);

                int targetUdpPort;

                if (getUserUdpPort(targetUsername, targetUdpPort))
                {
                    string response =
                        "UDPPORT|" +
                        targetUsername +
                        "|" +
                        to_string(targetUdpPort);

                    send(
                        clientSocket,
                        response.c_str(),
                        static_cast<int>(response.length()),
                        0
                    );

                    cout << "Sent UDP info for "
                        << targetUsername
                        << ": "
                        << targetUdpPort
                        << endl;
                }
                else
                {
                    string response =
                        "[System] User " +
                        targetUsername +
                        " is not online.";

                    send(
                        clientSocket,
                        response.c_str(),
                        static_cast<int>(response.length()),
                        0
                    );
                }

                continue;
            }
            // 查看在线用户
            if (message == "/users")
            {
                cout << username
                    << " requested online user list."
                    << endl;

                sendOnlineUsers(clientSocket);

                continue;
            }
            if (message.rfind("/msg ", 0) == 0)
            {
                string commandContent = message.substr(5);

                size_t spacePosition = commandContent.find(' ');

                if (spacePosition == string::npos)
                {
                    string errorMessage =
                        "[System] Usage: /msg username message";

                    send(
                        clientSocket,
                        errorMessage.c_str(),
                        static_cast<int>(errorMessage.length()),
                        0
                    );

                    continue;
                }

                string targetUsername =
                    commandContent.substr(0, spacePosition);

                string privateMessage =
                    commandContent.substr(spacePosition + 1);

                bool sent = sendPrivateMessage(
                    targetUsername,
                    privateMessage,
                    username
                );

                if (sent)
                {
                    string confirmation =
                        "[System] Private message sent to "
                        + targetUsername + ".";

                    send(
                        clientSocket,
                        confirmation.c_str(),
                        static_cast<int>(confirmation.length()),
                        0
                    );
                }
                else
                {
                    string errorMessage =
                        "[System] User "
                        + targetUsername
                        + " is not online.";

                    send(
                        clientSocket,
                        errorMessage.c_str(),
                        static_cast<int>(errorMessage.length()),
                        0
                    );
                }

                continue;
            }
            // 普通聊天消息
            cout << username
                << ": "
                << message
                << endl;

            string broadcastText =
                username + ": " + message;

            broadcastMessage(
                broadcastText,
                clientSocket
            );
        }
        else if (bytesReceived == 0)
        {
            cout << username
                << " disconnected."
                << endl;

            break;
        }
        else
        {
            cout << "Receive failed for "
                << username
                << endl;

            break;
        }
    }


    // 5. 从在线用户列表中删除该客户端
    {
        lock_guard<mutex> lock(clientsMutex);

        clients.erase(
            remove_if(
                clients.begin(),
                clients.end(),

                [clientSocket](const ClientInfo& client)
                {
                    return client.socket == clientSocket;
                }
            ),

            clients.end()
        );
    }


    // 6. 广播用户退出消息
    string leaveMessage =
        "[System] " + username + " left the chat.";

    cout << leaveMessage << endl;

    broadcastMessage(
        leaveMessage,
        clientSocket
    );


    // 7. 关闭客户端 Socket
    closesocket(clientSocket);
}

int main()
{
    WSADATA wsaData;

    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    cout << "WinSock initialized successfully." << endl;

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    cout << "Socket created successfully." << endl;

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8888);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    result = ::bind(
        serverSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR)
    {
        cout << "Bind failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Bind successful." << endl;

    result = listen(serverSocket, SOMAXCONN);

    if (result == SOCKET_ERROR)
    {
        cout << "Listen failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server is listening on port 8888..." << endl;

    while (true)
    {
        sockaddr_in clientAddress{};
        int clientAddressLength = sizeof(clientAddress);

        SOCKET clientSocket = accept(
            serverSocket,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientAddressLength
        );

        if (clientSocket == INVALID_SOCKET)
        {
            cout << "Accept failed!" << endl;
            continue;
        }

        cout << "New client connected!" << endl;

        thread clientThread(
            handleClient,
            clientSocket
        );

        clientThread.detach();
    }
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}