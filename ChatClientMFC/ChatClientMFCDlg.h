
// ChatClientMFCDlg.h: 头文件
//

#pragma once
#define WM_CHAT_MESSAGE (WM_USER + 1)
#define WM_UDP_MESSAGE (WM_USER + 2)
// CChatClientMFCDlg 对话框
class CChatClientMFCDlg : public CDialogEx
{
// 构造
public:
	CChatClientMFCDlg(CWnd* pParent = nullptr);	// 标准构造函数

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_CHATCLIENTMFC_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持


// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnClose();
	afx_msg LRESULT OnUdpMessage(WPARAM wParam, LPARAM lParam);
	DECLARE_MESSAGE_MAP()
public:
	CString m_username;
	CString m_serverIP;
	CString m_selectedUser;
	CString m_pendingUdpMessage;
	CString m_udpPort;

	SOCKET m_clientSocket = INVALID_SOCKET;
	SOCKET m_udpSocket = INVALID_SOCKET;

	bool m_connected = false;

	CWinThread* m_receiveThread = nullptr;
	CWinThread* m_udpReceiveThread = nullptr;

	static UINT ReceiveThreadProc(LPVOID pParam);
	static UINT UdpReceiveThreadProc(LPVOID pParam);

	afx_msg LRESULT OnReceiveMessage(WPARAM wParam, LPARAM lParam);
	CListBox m_userList;
	CEdit m_chatBox;
	CString m_message;
	afx_msg void OnBnClickedButtonConnect();
	afx_msg void OnBnClickedButtonSend();
	afx_msg void OnLbnSelchangeListUsers();
};
