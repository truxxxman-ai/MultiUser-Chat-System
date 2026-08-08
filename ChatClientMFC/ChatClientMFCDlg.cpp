
// ChatClientMFCDlg.cpp: 实现文件
//
#include <winsock2.h>
#include <ws2tcpip.h>
#include "pch.h"
#include "framework.h"
#include "ChatClientMFC.h"
#include "ChatClientMFCDlg.h"
#include "afxdialogex.h"
#pragma comment(lib, "ws2_32.lib")
#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 用于应用程序“关于”菜单项的 CAboutDlg 对话框

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

// 实现
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CChatClientMFCDlg 对话框



CChatClientMFCDlg::CChatClientMFCDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_CHATCLIENTMFC_DIALOG, pParent)
	, m_username(_T(""))
	, m_serverIP(_T(""))
	, m_udpPort(_T(""))
	, m_message(_T(""))
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CChatClientMFCDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_USERNAME, m_username);
	DDX_Text(pDX, IDC_EDIT_SERVERIP, m_serverIP);
	DDX_Text(pDX, IDC_EDIT_UDPPORT, m_udpPort);
	DDX_Control(pDX, IDC_LIST_USERS, m_userList);
	DDX_Control(pDX, IDC_EDIT_CHAT, m_chatBox);
	DDX_Text(pDX, IDC_EDIT_MESSAGE, m_message);
}

BEGIN_MESSAGE_MAP(CChatClientMFCDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_MESSAGE(WM_CHAT_MESSAGE, &CChatClientMFCDlg::OnReceiveMessage)
	ON_MESSAGE(
		WM_UDP_MESSAGE,
		&CChatClientMFCDlg::OnUdpMessage
	)
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON_CONNECT, &CChatClientMFCDlg::OnBnClickedButtonConnect)
	ON_BN_CLICKED(IDC_BUTTON_SEND, &CChatClientMFCDlg::OnBnClickedButtonSend)
	ON_LBN_SELCHANGE(IDC_LIST_USERS, &CChatClientMFCDlg::OnLbnSelchangeListUsers)
	ON_WM_CLOSE()
END_MESSAGE_MAP()


// CChatClientMFCDlg 消息处理程序

BOOL CChatClientMFCDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO: 在此添加额外的初始化代码

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CChatClientMFCDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CChatClientMFCDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CChatClientMFCDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CChatClientMFCDlg::OnBnClickedButtonConnect()
{
	// 把界面里的值同步到成员变量
	UpdateData(TRUE);

	// 检查用户名
	if (m_username.IsEmpty())
	{
		AfxMessageBox(_T("Please enter username."));
		return;
	}

	// 检查服务器 IP
	if (m_serverIP.IsEmpty())
	{
		AfxMessageBox(_T("Please enter server IP."));
		return;
	}

	// 检查 UDP 端口
	int udpPort = _ttoi(m_udpPort);

	if (udpPort <= 0 || udpPort > 65535)
	{
		AfxMessageBox(_T("Please enter a valid UDP port."));
		return;
	}
	// 如果已经连接，就不要重复连接
	if (m_connected)
	{
		AfxMessageBox(_T("Already connected."));
		return;
	}

	// 初始化 WinSock
	WSADATA wsaData;

	int result = WSAStartup(
		MAKEWORD(2, 2),
		&wsaData
	);

	if (result != 0)
	{
		AfxMessageBox(_T("WSAStartup failed."));
		return;
	}
	// ==============================
// 创建 TCP Socket
// ==============================

	m_clientSocket = socket(
		AF_INET,
		SOCK_STREAM,
		IPPROTO_TCP
	);

	if (m_clientSocket == INVALID_SOCKET)
	{
		AfxMessageBox(_T("TCP socket creation failed."));

		WSACleanup();

		return;
	}


	// ==============================
	// 设置服务器地址
	// ==============================

	sockaddr_in serverAddress{};

	serverAddress.sin_family = AF_INET;
	serverAddress.sin_port = htons(8888);

	CString serverIPCopy = m_serverIP;

	int addressLength = sizeof(serverAddress);

	int ipResult = WSAStringToAddressW(
		serverIPCopy.GetBuffer(),
		AF_INET,
		nullptr,
		reinterpret_cast<sockaddr*>(&serverAddress),
		&addressLength
	);

	serverIPCopy.ReleaseBuffer();

	if (ipResult == SOCKET_ERROR)
	{
		AfxMessageBox(_T("Invalid server IP."));

		closesocket(m_clientSocket);
		m_clientSocket = INVALID_SOCKET;

		WSACleanup();

		return;
	}
	serverAddress.sin_port = htons(8888);
	// ==============================
// 连接 TCP Server
// ==============================

	result = connect(
		m_clientSocket,
		reinterpret_cast<sockaddr*>(&serverAddress),
		sizeof(serverAddress)
	);

	if (result == SOCKET_ERROR)
	{
		AfxMessageBox(_T("Failed to connect to server."));

		closesocket(m_clientSocket);
		m_clientSocket = INVALID_SOCKET;

		WSACleanup();

		return;
	}
	// ==============================
// 创建 UDP Socket
// ==============================

	m_udpSocket = socket(
		AF_INET,
		SOCK_DGRAM,
		IPPROTO_UDP
	);

	if (m_udpSocket == INVALID_SOCKET)
	{
		AfxMessageBox(_T("UDP socket creation failed."));

		closesocket(m_clientSocket);
		m_clientSocket = INVALID_SOCKET;

		WSACleanup();

		return;
	}
	// ==============================
// 绑定 UDP 端口
// ==============================

	sockaddr_in udpAddress{};

	udpAddress.sin_family = AF_INET;
	udpAddress.sin_port = htons(udpPort);
	udpAddress.sin_addr.s_addr = INADDR_ANY;

	result = ::bind(
		m_udpSocket,
		reinterpret_cast<sockaddr*>(&udpAddress),
		sizeof(udpAddress)
	);

	if (result == SOCKET_ERROR)
	{
		AfxMessageBox(_T("UDP bind failed."));

		closesocket(m_udpSocket);
		m_udpSocket = INVALID_SOCKET;

		closesocket(m_clientSocket);
		m_clientSocket = INVALID_SOCKET;

		WSACleanup();

		return;
	}
	// ==============================
// 发送登录信息 username|udpPort
// ==============================

	CString loginInfo;

	loginInfo.Format(
		_T("%s|%d"),
		m_username.GetString(),
		udpPort
	);

	CStringA loginInfoA(loginInfo);

	int loginSent = send(
		m_clientSocket,
		loginInfoA.GetString(),
		loginInfoA.GetLength(),
		0
	);

	if (loginSent == SOCKET_ERROR)
	{
		AfxMessageBox(_T("Failed to send login information."));

		closesocket(m_udpSocket);
		m_udpSocket = INVALID_SOCKET;

		closesocket(m_clientSocket);
		m_clientSocket = INVALID_SOCKET;

		WSACleanup();

		return;
	}
	// ==============================
// 标记连接成功
// ==============================

	m_connected = true;

	// 启动 TCP 接收线程
	m_receiveThread = AfxBeginThread(
		ReceiveThreadProc,
		this
	);
	m_udpReceiveThread = AfxBeginThread(
		UdpReceiveThreadProc,
		this
	);
	CStringA usersCommand("/users");

	send(
		m_clientSocket,
		usersCommand.GetString(),
		usersCommand.GetLength(),
		0
	);
	AfxMessageBox(_T("Connected successfully."));
}
void CChatClientMFCDlg::OnBnClickedButtonSend()
{
	// 把消息输入框内容同步到 m_message
	UpdateData(TRUE);

	// 必须先连接
	if (!m_connected || m_clientSocket == INVALID_SOCKET)
	{
		AfxMessageBox(_T("Please connect to server first."));
		return;
	}

	// 不能发送空消息
	if (m_message.IsEmpty())
	{
		return;
	}
	// 不能发送空消息
	if (m_message.IsEmpty())
	{
		return;
	}

	// ===== 从这里加入 =====

	// 如果选择了在线用户，就先向服务器查询对方 UDP 信息
	if (!m_selectedUser.IsEmpty())
	{
		m_pendingUdpMessage = m_message;
		CString command;

		command.Format(
			_T("/udpinfo %s"),
			m_selectedUser.GetString()
		);

		CStringA commandA(command);

		int result = send(
			m_clientSocket,
			commandA.GetString(),
			commandA.GetLength(),
			0
		);

		if (result == SOCKET_ERROR)
		{
			AfxMessageBox(_T("Failed to request UDP information."));
			return;
		}

		// 等服务器返回对方的 UDP 信息
		return;
	}

	// ===== 加到这里结束 =====


	// 原来代码继续保留
	// CString 转成发送需要的字符串
	CStringA messageA(m_message);

	int bytesSent = send(
		m_clientSocket,
		messageA.GetString(),
		messageA.GetLength(),
		0
	);

	if (bytesSent == SOCKET_ERROR)
	{
		AfxMessageBox(_T("Send failed."));
		return;
	}

	// 把自己发送的消息显示到聊天记录框
	// 把自己发送的消息显示到聊天框
	CString oldText;
	m_chatBox.GetWindowText(oldText);

	CString displayText;

	if (oldText.IsEmpty())
	{
		displayText.Format(
			_T("Me: %s"),
			m_message.GetString()
		);
	}
	else
	{
		displayText.Format(
			_T("%s\r\nMe: %s"),
			oldText.GetString(),
			m_message.GetString()
		);
	}

	m_chatBox.SetWindowText(displayText);

	// 滚动到最后
	m_chatBox.SetSel(
		displayText.GetLength(),
		displayText.GetLength()
	);

	// 清空发送框
	m_message.Empty();

	SetDlgItemText(
		IDC_EDIT_MESSAGE,
		_T("")
	);
}
UINT CChatClientMFCDlg::ReceiveThreadProc(LPVOID pParam)
{
	CChatClientMFCDlg* pDlg =
		reinterpret_cast<CChatClientMFCDlg*>(pParam);

	while (pDlg->m_connected)
	{
		char buffer[1024] = { 0 };

		int bytesReceived = recv(
			pDlg->m_clientSocket,
			buffer,
			sizeof(buffer) - 1,
			0
		);

		if (bytesReceived > 0)
		{
			buffer[bytesReceived] = '\0';

			CStringA messageA(buffer);
			CString message(messageA);

			CString* pMessage = new CString(message);

			pDlg->PostMessage(
				WM_CHAT_MESSAGE,
				0,
				reinterpret_cast<LPARAM>(pMessage)
			);
		}
		else
		{
			break;
		}
	}

	return 0;
}
LRESULT CChatClientMFCDlg::OnReceiveMessage(
	WPARAM wParam,
	LPARAM lParam
)
{
	CString* pMessage =
		reinterpret_cast<CString*>(lParam);

	if (pMessage != nullptr)
	{
		// Server 返回目标用户的 UDP 信息
		if (pMessage->Find(_T("UDPPORT|")) == 0)
		{
			int firstPos = pMessage->Find(_T("|"));
			int secondPos = pMessage->Find(_T("|"), firstPos + 1);

			if (firstPos != -1 && secondPos != -1)
			{
				CString targetUsername =
					pMessage->Mid(
						firstPos + 1,
						secondPos - firstPos - 1
					);

				CString portText =
					pMessage->Mid(secondPos + 1);

				int targetPort = _ttoi(portText);

				if (targetPort > 0 && targetPort <= 65535)
				{
					sockaddr_in targetAddress{};

					targetAddress.sin_family = AF_INET;
					targetAddress.sin_port = htons(targetPort);

					// 目前两个客户端都在同一台电脑
					targetAddress.sin_addr.s_addr =
						htonl(INADDR_LOOPBACK);

					CStringA udpMessageA(m_pendingUdpMessage);

					int udpBytesSent = sendto(
						m_udpSocket,
						udpMessageA.GetString(),
						udpMessageA.GetLength(),
						0,
						reinterpret_cast<sockaddr*>(&targetAddress),
						sizeof(targetAddress)
					);

					if (udpBytesSent == SOCKET_ERROR)
					{
						AfxMessageBox(_T("UDP send failed."));
					}
					else
					{
						CString oldText;
						m_chatBox.GetWindowText(oldText);

						CString displayText;

						CString privateLine;
						privateLine.Format(
							_T("[UDP to %s] %s"),
							targetUsername.GetString(),
							m_pendingUdpMessage.GetString()
						);

						if (oldText.IsEmpty())
						{
							displayText = privateLine;
						}
						else
						{
							displayText =
								oldText +
								_T("\r\n") +
								privateLine;
						}

						m_chatBox.SetWindowText(displayText);

						m_chatBox.SetSel(
							displayText.GetLength(),
							displayText.GetLength()
						);
					}
				}
			}

			m_pendingUdpMessage.Empty();

			delete pMessage;
			return 0;
		}
		if (pMessage->Find(_T("Online users:")) == 0)
		{
			m_userList.ResetContent();

			int start = 0;

			CString line =
				pMessage->Tokenize(_T("\n"), start);

			while (!line.IsEmpty())
			{
				line.Trim();

				if (line.Left(2) == _T("- "))
				{
					CString username =
						line.Mid(2);

					username.Trim();

					if (!username.IsEmpty())
					{
						m_userList.AddString(username);
					}
				}

				line =
					pMessage->Tokenize(_T("\n"), start);
			}

			delete pMessage;

			return 0;
		}
		// 有用户上线或下线，重新请求在线用户列表
		if (
			pMessage->Find(_T("joined the chat")) != -1 ||
			pMessage->Find(_T("left the chat")) != -1
			)
		{
			CStringA usersCommand("/users");

			send(
				m_clientSocket,
				usersCommand.GetString(),
				usersCommand.GetLength(),
				0
			);
		}
		CString oldText;

		m_chatBox.GetWindowText(oldText);

		CString newText;

		if (oldText.IsEmpty())
		{
			newText = *pMessage;
		}
		else
		{
			newText =
				oldText +
				_T("\r\n") +
				*pMessage;
		}

		m_chatBox.SetWindowText(newText);

		// 滚动到最后
		m_chatBox.SetSel(-1, -1);
		m_chatBox.LineScroll(
			m_chatBox.GetLineCount()
		);

		delete pMessage;
	}

	return 0;
}
UINT CChatClientMFCDlg::UdpReceiveThreadProc(LPVOID pParam)
{
	CChatClientMFCDlg* pDlg =
		reinterpret_cast<CChatClientMFCDlg*>(pParam);

	char buffer[1024];

	while (pDlg->m_connected)
	{
		sockaddr_in fromAddress{};
		int fromLength = sizeof(fromAddress);

		int bytesReceived = recvfrom(
			pDlg->m_udpSocket,
			buffer,
			sizeof(buffer) - 1,
			0,
			reinterpret_cast<sockaddr*>(&fromAddress),
			&fromLength
		);

		if (bytesReceived > 0)
		{
			buffer[bytesReceived] = '\0';

			CStringA messageA(buffer);
			CString message(messageA);

			CString* pMessage = new CString(message);

			pDlg->PostMessage(
				WM_UDP_MESSAGE,
				0,
				reinterpret_cast<LPARAM>(pMessage)
			);
		}
		else
		{
			break;
		}
	}

	return 0;
}

void CChatClientMFCDlg::OnLbnSelchangeListUsers()
{
	int index = m_userList.GetCurSel();

	if (index != LB_ERR)
	{
		m_userList.GetText(
			index,
			m_selectedUser
		);
	}
}
LRESULT CChatClientMFCDlg::OnUdpMessage(
	WPARAM wParam,
	LPARAM lParam
)
{
	CString* pMessage =
		reinterpret_cast<CString*>(lParam);

	if (pMessage != nullptr)
	{
		CString oldText;
		m_chatBox.GetWindowText(oldText);

		CString newText;

		if (oldText.IsEmpty())
		{
			newText = *pMessage;
		}
		else
		{
			newText =
				oldText +
				_T("\r\n") +
				*pMessage;
		}

		m_chatBox.SetWindowText(newText);

		// 自动滚动到最下面
		m_chatBox.SetSel(-1, -1);
		m_chatBox.LineScroll(
			m_chatBox.GetLineCount()
		);

		delete pMessage;
	}

	return 0;
}
void CChatClientMFCDlg::OnClose()
{
	// 告诉后台线程停止
	m_connected = false;

	// 先 shutdown TCP，唤醒正在阻塞的 recv()
	if (m_clientSocket != INVALID_SOCKET)
	{
		shutdown(m_clientSocket, SD_BOTH);
		closesocket(m_clientSocket);
		m_clientSocket = INVALID_SOCKET;
	}

	// 关闭 UDP socket，唤醒 recvfrom()
	if (m_udpSocket != INVALID_SOCKET)
	{
		closesocket(m_udpSocket);
		m_udpSocket = INVALID_SOCKET;
	}

	WSACleanup();

	CDialogEx::OnClose();
}