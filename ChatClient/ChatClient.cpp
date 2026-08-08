#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <functional>
#include <mutex>
#include <chrono>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;
mutex udpInfoMutex;

string queriedUsername;
int queriedUdpPort = -1;
void receiveMessages(SOCKET clientSocket, atomic<bool>& running)
{
    while (running)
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
            string receivedMessage = buffer;

            // Server 返回 UDP 信息
            if (receivedMessage.rfind("UDPPORT|", 0) == 0)
            {
                size_t firstSeparator = receivedMessage.find('|');
                size_t secondSeparator =
                    receivedMessage.find('|', firstSeparator + 1);

                if (secondSeparator != string::npos)
                {
                    string username =
                        receivedMessage.substr(
                            firstSeparator + 1,
                            secondSeparator - firstSeparator - 1
                        );

                    int port = stoi(
                        receivedMessage.substr(
                            secondSeparator + 1
                        )
                    );

                    {
                        lock_guard<mutex> lock(udpInfoMutex);

                        queriedUsername = username;
                        queriedUdpPort = port;
                    }

                    cout << "\n[System] UDP info received: "
                        << username
                        << " -> "
                        << port
                        << endl;

                    cout << "Enter message: ";

                    continue;
                }
            }
            cout << "\nMessage from another client: "
                << buffer
                << endl;

            cout << "Enter message: ";
        }
        else if (bytesReceived == 0)
        {
            cout << "\nServer disconnected." << endl;
            running = false;
            break;
        }
        else
        {
            if (running)
            {
                cout << "\nReceive failed!" << endl;
            }

            break;
        }
    }
}

void receiveUDP(SOCKET udpSocket, atomic<bool>& running)
{
    while (running)
    {
        char buffer[1024] = { 0 };

        sockaddr_in senderAddress{};
        int senderAddressLength = sizeof(senderAddress);

        int bytesReceived = recvfrom(
            udpSocket,
            buffer,
            sizeof(buffer) - 1,
            0,
            reinterpret_cast<sockaddr*>(&senderAddress),
            &senderAddressLength
        );

        if (bytesReceived > 0)
        {
            buffer[bytesReceived] = '\0';

            char senderIP[INET_ADDRSTRLEN];

            inet_ntop(
                AF_INET,
                &senderAddress.sin_addr,
                senderIP,
                sizeof(senderIP)
            );

            int senderPort =
                ntohs(senderAddress.sin_port);

            cout << "\n[UDP] Message from "
                << senderIP
                << ":"
                << senderPort
                << " -> "
                << buffer
                << endl;

            cout << "Enter message: ";
        }
        else
        {
            if (running)
            {
                cout << "\nUDP receive failed." << endl;
            }

            break;
        }
    }
}

int main()
{
    // 1. 初始化 WinSock
    WSADATA wsaData;

    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    cout << "WinSock initialized successfully." << endl;

    // 2. 创建客户端 TCP Socket
    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    cout << "Socket created successfully." << endl;

    // 3. 设置服务器地址
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8888);

    inet_pton(
        AF_INET,
        "127.0.0.1",
        &serverAddress.sin_addr
    );

    // 4. 连接服务器
    cout << "Connecting to server..." << endl;

    result = connect(
        clientSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR)
    {
        cout << "Connection failed!" << endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "Connected to server successfully!" << endl;

    string username;

    cout << "Enter your username: ";
    getline(cin, username);

    // 输入本客户端的 UDP 监听端口
    int udpPort;

    cout << "Enter your UDP port: ";
    cin >> udpPort;

    cin.ignore();
    string loginInfo =
        username + "|" + to_string(udpPort);

    int loginSent = send(
        clientSocket,
        loginInfo.c_str(),
        static_cast<int>(loginInfo.length()),
        0
    );

    if (loginSent == SOCKET_ERROR)
    {
        cout << "Failed to send login info!" << endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "Login info sent successfully." << endl;
    SOCKET udpSocket = socket(
        AF_INET,
        SOCK_DGRAM,
        IPPROTO_UDP
    );

    if (udpSocket == INVALID_SOCKET)
    {
        cout << "UDP socket creation failed!" << endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }
    sockaddr_in udpAddress{};

    udpAddress.sin_family = AF_INET;
    udpAddress.sin_port = htons(udpPort);
    udpAddress.sin_addr.s_addr = INADDR_ANY;

    int udpBindResult = ::bind(
        udpSocket,
        reinterpret_cast<sockaddr*>(&udpAddress),
        sizeof(udpAddress)
    );

    if (udpBindResult == SOCKET_ERROR)
    {
        cout << "UDP bind failed!" << endl;

        closesocket(udpSocket);
        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "UDP listening on port "
        << udpPort
        << endl;

    atomic<bool> running = true;

    thread receiveThread(
        receiveMessages,
        clientSocket,
        ref(running)
    );
    thread udpReceiveThread(
        receiveUDP,
        udpSocket,
        ref(running)
    );
    while (running)
    {
        string message;

        cout << "Enter message: ";
        getline(cin, message);

        if (message == "exit")
        {
            cout << "Disconnecting..." << endl;
            running = false;
            break;
        }
        if (message.rfind("/udp ", 0) == 0)
        {
            string commandContent =
                message.substr(5);

            size_t spacePosition =
                commandContent.find(' ');

            if (spacePosition == string::npos)
            {
                cout << "Usage: /udp username message" << endl;
                continue;
            }

            string targetUsername =
                commandContent.substr(
                    0,
                    spacePosition
                );

            string udpMessage =
                commandContent.substr(
                    spacePosition + 1
                );


            // 清空上一次查询结果
            {
                lock_guard<mutex> lock(udpInfoMutex);

                queriedUsername.clear();
                queriedUdpPort = -1;
            }


            // 先向 Server 查询目标用户的 UDP 端口
            string queryCommand =
                "/udpinfo " + targetUsername;

            int querySent = send(
                clientSocket,
                queryCommand.c_str(),
                static_cast<int>(queryCommand.length()),
                0
            );

            if (querySent == SOCKET_ERROR)
            {
                cout << "Failed to query UDP info!" << endl;
                continue;
            }


            // 简单等待 Server 返回结果
            int targetPort = -1;

            for (int i = 0; i < 20; i++)
            {
                this_thread::sleep_for(
                    chrono::milliseconds(50)
                );

                lock_guard<mutex> lock(udpInfoMutex);

                if (
                    queriedUsername == targetUsername &&
                    queriedUdpPort > 0
                    )
                {
                    targetPort = queriedUdpPort;
                    break;
                }
            }


            if (targetPort == -1)
            {
                cout << "Could not get UDP port for "
                    << targetUsername
                    << endl;

                continue;
            }


            // 准备目标地址
            sockaddr_in targetAddress{};

            targetAddress.sin_family = AF_INET;

            targetAddress.sin_port =
                htons(targetPort);

            inet_pton(
                AF_INET,
                "127.0.0.1",
                &targetAddress.sin_addr
            );


            // UDP 直接发送
            int udpBytesSent = sendto(
                udpSocket,
                udpMessage.c_str(),
                static_cast<int>(udpMessage.length()),
                0,
                reinterpret_cast<sockaddr*>(
                    &targetAddress
                    ),
                sizeof(targetAddress)
            );


            if (udpBytesSent == SOCKET_ERROR)
            {
                cout << "UDP send failed!" << endl;
            }
            else
            {
                cout << "[UDP] Message sent to "
                    << targetUsername
                    << " on port "
                    << targetPort
                    << endl;
            }

            continue;
        }
        int bytesSent = send(
            clientSocket,
            message.c_str(),
            static_cast<int>(message.length()),
            0
        );

        if (bytesSent == SOCKET_ERROR)
        {
            cout << "Send failed!" << endl;
            running = false;
            break;
        }

        cout << "Message sent: "
            << message
            << endl;
    }
 
    running = false;
    shutdown(clientSocket, SD_BOTH);
    closesocket(udpSocket);
    if (receiveThread.joinable())
    {
        receiveThread.join();
    }
    if (udpReceiveThread.joinable())
    {
        udpReceiveThread.join();
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}