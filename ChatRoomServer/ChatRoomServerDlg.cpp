#include "stdafx.h"
#include "ChatRoomServer.h"
#include "ChatRoomServerDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CServerSocket 实现
CServerSocket::CServerSocket() : m_pParent(nullptr)
{
}

CServerSocket::~CServerSocket()
{
}

void CServerSocket::OnAccept(int nErrorCode)
{
	if (nErrorCode == 0 && m_pParent)
	{
		m_pParent->PostMessage(WM_SOCKET_ACCEPT, 0, 0);
	}
	CAsyncSocket::OnAccept(nErrorCode);
}

// CClientSocketEx 实现
CClientSocketEx::CClientSocketEx() : m_pParent(nullptr), m_userID(-1)
{
}

CClientSocketEx::~CClientSocketEx()
{
}

void CClientSocketEx::OnReceive(int nErrorCode)
{
	if (nErrorCode == 0 && m_pParent)
	{
		m_pParent->PostMessage(WM_SOCKET_RECEIVE, m_userID, 0);
	}
	CAsyncSocket::OnReceive(nErrorCode);
}

void CClientSocketEx::OnClose(int nErrorCode)
{
	if (m_pParent)
	{
		m_pParent->PostMessage(WM_SOCKET_CLOSE, m_userID, 0);
	}
	CAsyncSocket::OnClose(nErrorCode);
}

// CChatRoomServerDlg 实现
BEGIN_MESSAGE_MAP(CChatRoomServerDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_START_SERVER, &CChatRoomServerDlg::OnBnClickedStartServer)
	ON_BN_CLICKED(IDC_STOP_SERVER, &CChatRoomServerDlg::OnBnClickedStopServer)
	ON_BN_CLICKED(IDC_CLEAR_LOG, &CChatRoomServerDlg::OnBnClickedClearLog)
	ON_MESSAGE(WM_SOCKET_ACCEPT, &CChatRoomServerDlg::OnSocketAccept)
	ON_MESSAGE(WM_SOCKET_RECEIVE, &CChatRoomServerDlg::OnSocketReceive)
	ON_MESSAGE(WM_SOCKET_CLOSE, &CChatRoomServerDlg::OnSocketClose)
END_MESSAGE_MAP()

CChatRoomServerDlg::CChatRoomServerDlg(CWnd* pParent)
	: CDialogEx(IDD_CHATROOMSERVER_DIALOG, pParent)
	, m_nextUserID(1)
	, m_bServerRunning(false)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

CChatRoomServerDlg::~CChatRoomServerDlg()
{
	for (auto& pair : m_clientSockets)
	{
		if (pair.second)
		{
			pair.second->Close();
			delete pair.second;
		}
	}
	m_clientSockets.clear();

	if (m_bServerRunning)
	{
		m_serverSocket.Close();
	}
}

void CChatRoomServerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_IP, m_editIP);
	DDX_Control(pDX, IDC_EDIT_PORT, m_editPort);
	DDX_Control(pDX, IDC_EDIT_LOG, m_editLog);
	DDX_Control(pDX, IDC_LIST_USERS, m_listUsers);
	DDX_Control(pDX, IDC_START_SERVER, m_btnStart);
	DDX_Control(pDX, IDC_STOP_SERVER, m_btnStop);
	DDX_Control(pDX, IDC_CLEAR_LOG, m_btnClear);
}

BOOL CChatRoomServerDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	SetIcon(m_hIcon, TRUE);
	SetIcon(m_hIcon, FALSE);

	// 初始化控件
	m_editIP.SetWindowText(_T("127.0.0.1"));
	m_editPort.SetWindowText(_T("8888"));

	// 初始化用户列表
	m_listUsers.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	m_listUsers.InsertColumn(0, _T("昵称"), LVCFMT_LEFT, 120);
	m_listUsers.InsertColumn(1, _T("IP地址"), LVCFMT_LEFT, 120);
	m_listUsers.InsertColumn(2, _T("端口"), LVCFMT_LEFT, 80);
	m_listUsers.InsertColumn(3, _T("连接时间"), LVCFMT_LEFT, 140);

	// 初始化按钮状态
	m_btnStop.EnableWindow(FALSE);

	SetWindowText(_T("聊天室服务器"));

	return TRUE;
}

void CChatRoomServerDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	CDialogEx::OnSysCommand(nID, lParam);
}

void CChatRoomServerDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this);
		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

HCURSOR CChatRoomServerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CChatRoomServerDlg::OnBnClickedStartServer()
{
	CString ip, port;
	m_editIP.GetWindowText(ip);
	m_editPort.GetWindowText(port);

	if (ip.IsEmpty() || port.IsEmpty())
	{
		MessageBox(_T("请输入IP地址和端口号"), _T("错误"), MB_OK | MB_ICONERROR);
		return;
	}

	int nPort = _tstoi(port);
	if (nPort <= 0 || nPort > 65535)
	{
		MessageBox(_T("端口号范围应在1-65535之间"), _T("错误"), MB_OK | MB_ICONERROR);
		return;
	}

	// 重置Socket状态
	if (m_serverSocket.m_hSocket != INVALID_SOCKET)
	{
		m_serverSocket.Close();
	}
	Sleep(100);

	// 创建Socket
	if (!m_serverSocket.Create(nPort, SOCK_STREAM, FD_ACCEPT, NULL))
	{
		DWORD dwError = GetLastError();
		CString errorMsg;
		errorMsg.Format(_T("创建Socket失败！错误代码: %d"), dwError);
		MessageBox(errorMsg, _T("Socket创建失败"), MB_OK | MB_ICONERROR);
		return;
	}

	if (!m_serverSocket.Listen(5))
	{
		DWORD dwError = GetLastError();
		CString errorMsg;
		errorMsg.Format(_T("开始监听失败！错误代码: %d"), dwError);
		MessageBox(errorMsg, _T("监听失败"), MB_OK | MB_ICONERROR);
		m_serverSocket.Close();
		return;
	}

	m_serverSocket.SetParent(this);
	m_bServerRunning = true;

	// 更新UI状态
	m_btnStart.EnableWindow(FALSE);
	m_btnStop.EnableWindow(TRUE);
	m_editIP.EnableWindow(FALSE);
	m_editPort.EnableWindow(FALSE);

	CString msg;
	msg.Format(_T("服务器启动成功，监听地址：%s:%s"), ip, port);
	AddLogMessage(msg);
}

void CChatRoomServerDlg::OnBnClickedStopServer()
{
	// 关闭所有客户端连接
	for (auto& pair : m_clientSockets)
	{
		if (pair.second)
		{
			pair.second->Close();
			delete pair.second;
		}
	}
	m_clientSockets.clear();
	m_users.clear();

	// 关闭服务器Socket
	if (m_serverSocket.m_hSocket != INVALID_SOCKET)
	{
		m_serverSocket.Close();
	}
	m_bServerRunning = false;

	// 更新UI状态
	m_btnStart.EnableWindow(TRUE);
	m_btnStop.EnableWindow(FALSE);
	m_editIP.EnableWindow(TRUE);
	m_editPort.EnableWindow(TRUE);

	// 清空用户列表
	m_listUsers.DeleteAllItems();

	AddLogMessage(_T("服务器已停止"));
}

void CChatRoomServerDlg::OnBnClickedClearLog()
{
	m_editLog.SetWindowText(_T(""));
}

LRESULT CChatRoomServerDlg::OnSocketAccept(WPARAM wParam, LPARAM lParam)
{
	CClientSocketEx* pClientSocket = new CClientSocketEx();

	if (m_serverSocket.Accept(*pClientSocket))
	{
		CString clientIP;
		UINT clientPort;
		pClientSocket->GetPeerName(clientIP, clientPort);

		int userID = m_nextUserID++;
		pClientSocket->SetUserID(userID);
		pClientSocket->SetParent(this);

		// 设置异步事件通知
		if (!pClientSocket->AsyncSelect(FD_READ | FD_CLOSE))
		{
			delete pClientSocket;
			return 0;
		}

		m_clientSockets[userID] = pClientSocket;

		CString msg;
		msg.Format(_T("新客户端连接：%s:%d (ID:%d)"), clientIP, clientPort, userID);
		AddLogMessage(msg);
	}
	else
	{
		delete pClientSocket;
		AddLogMessage(_T("接受客户端连接失败"));
	}

	return 0;
}

LRESULT CChatRoomServerDlg::OnSocketReceive(WPARAM wParam, LPARAM lParam)
{
	int userID = (int)wParam;

	auto it = m_clientSockets.find(userID);
	if (it == m_clientSockets.end())
		return 0;

	CClientSocketEx* pSocket = it->second;
	ChatMessage msg;
	memset(&msg, 0, sizeof(msg));

	int nReceived = pSocket->Receive(&msg, sizeof(ChatMessage));

	if (nReceived == sizeof(ChatMessage))
	{
		ProcessMessage(userID, msg);
	}
	else if (nReceived == 0)
	{
		RemoveUser(userID);
	}
	else if (nReceived == SOCKET_ERROR)
	{
		DWORD error = GetLastError();
		if (error != WSAEWOULDBLOCK)
		{
			RemoveUser(userID);
		}
	}

	return 0;
}

LRESULT CChatRoomServerDlg::OnSocketClose(WPARAM wParam, LPARAM lParam)
{
	int userID = (int)wParam;
	RemoveUser(userID);
	return 0;
}

void CChatRoomServerDlg::ProcessMessage(int userID, const ChatMessage& msg)
{
	switch (msg.type)
	{
	case MSG_LOGIN:
	{
		// 用户登录
		UserInfo& user = m_users[userID];
		user.nickname = SafeStringRead(msg.sender);
		user.socket = m_clientSockets[userID];

		CString clientIP;
		UINT clientPort;
		if (user.socket->GetPeerName(clientIP, clientPort))
		{
			user.ip = clientIP;
			user.port = clientPort;
		}
		else
		{
			user.ip = _T("未知");
			user.port = 0;
		}

		UpdateUserList();

		CString logMsg;
		logMsg.Format(_T("用户 '%s' (ID:%d) 加入聊天室"), user.nickname, userID);
		AddLogMessage(logMsg);

		// 发送欢迎消息给所有用户
		ChatMessage welcomeMsg;
		memset(&welcomeMsg, 0, sizeof(welcomeMsg));
		welcomeMsg.type = MSG_PUBLIC;
		SafeStringCopy(welcomeMsg.sender, sizeof(welcomeMsg.sender), _T("系统"));

		CString welcome;
		welcome.Format(_T("欢迎 %s 加入聊天室！"), user.nickname);
		SafeStringCopy(welcomeMsg.content, sizeof(welcomeMsg.content), welcome);
		SafeStringCopy(welcomeMsg.timestamp, sizeof(welcomeMsg.timestamp), GetCurrentTime());

		BroadcastMessage(welcomeMsg, -1);
	}
	break;

	case MSG_PUBLIC:
	{
		// 公聊消息 - 转发给所有其他用户
		BroadcastMessage(msg, userID);

		CString logMsg;
		logMsg.Format(_T("转发公聊: [%s] %s"), SafeStringRead(msg.sender), SafeStringRead(msg.content));
		AddLogMessage(logMsg);
	}
	break;

	case MSG_PRIVATE:
	{
		// 私聊消息处理 - 修复版本
		CString sender = SafeStringRead(msg.sender);
		CString receiver = SafeStringRead(msg.receiver);
		CString content = SafeStringRead(msg.content);

		CString logMsg;
		logMsg.Format(_T("处理私聊消息: [%s] -> [%s]: %s"), sender, receiver, content);
		AddLogMessage(logMsg);

		// 查找接收者
		bool found = false;
		int receiverID = -1;

		for (auto& pair : m_users)
		{
			if (pair.second.nickname == receiver)
			{
				receiverID = pair.first;
				found = true;
				break;
			}
		}

		if (found)
		{
			// 发送给接收者
			SendToUser(receiverID, msg);

			CString successMsg;
			successMsg.Format(_T("私聊消息已发送: [%s] -> [%s]"), sender, receiver);
			AddLogMessage(successMsg);
		}
		else
		{
			// 用户不存在，发送错误消息给发送者
			ChatMessage errorMsg;
			memset(&errorMsg, 0, sizeof(errorMsg));
			errorMsg.type = MSG_PUBLIC;
			SafeStringCopy(errorMsg.sender, sizeof(errorMsg.sender), _T("系统"));

			CString error;
			error.Format(_T("用户 '%s' 不存在或已离线"), receiver);
			SafeStringCopy(errorMsg.content, sizeof(errorMsg.content), error);
			SafeStringCopy(errorMsg.timestamp, sizeof(errorMsg.timestamp), GetCurrentTime());

			SendToUser(userID, errorMsg);

			CString failMsg;
			failMsg.Format(_T("私聊失败，用户 '%s' 不存在"), receiver);
			AddLogMessage(failMsg);
		}
	}
	break;

	case MSG_LOGOUT:
	{
		RemoveUser(userID);
	}
	break;

	default:
	{
		CString unknownMsg;
		unknownMsg.Format(_T("未知消息类型: %d"), msg.type);
		AddLogMessage(unknownMsg);
	}
	break;
	}
}

void CChatRoomServerDlg::BroadcastMessage(const ChatMessage& msg, int excludeUserID)
{
	for (auto& pair : m_clientSockets)
	{
		if (excludeUserID == -1 || pair.first != excludeUserID)
		{
			pair.second->Send(&msg, sizeof(ChatMessage));
		}
	}
}

void CChatRoomServerDlg::SendToUser(int userID, const ChatMessage& msg)
{
	auto it = m_clientSockets.find(userID);
	if (it != m_clientSockets.end())
	{
		it->second->Send(&msg, sizeof(ChatMessage));
	}
}

void CChatRoomServerDlg::AddLogMessage(const CString& message)
{
	if (!::IsWindow(m_editLog.m_hWnd))
		return;

	CString currentLog;
	m_editLog.GetWindowText(currentLog);

	CString timestamp = GetCurrentTime();
	CString newMsg;
	newMsg.Format(_T("%s %s\r\n"), timestamp, message);

	currentLog += newMsg;
	m_editLog.SetWindowText(currentLog);

	// 滚动到底部
	m_editLog.LineScroll(m_editLog.GetLineCount());
}

void CChatRoomServerDlg::UpdateUserList()
{
	if (!::IsWindow(m_listUsers.m_hWnd))
		return;

	m_listUsers.DeleteAllItems();

	int index = 0;
	for (auto& pair : m_users)
	{
		const UserInfo& user = pair.second;

		m_listUsers.InsertItem(index, user.nickname);
		m_listUsers.SetItemText(index, 1, user.ip);

		CString port;
		port.Format(_T("%d"), user.port);
		m_listUsers.SetItemText(index, 2, port);

		m_listUsers.SetItemText(index, 3, GetCurrentTime());

		index++;
	}
}

CString CChatRoomServerDlg::GetCurrentTime()
{
	CTime time = CTime::GetCurrentTime();
	return time.Format(_T("%Y-%m-%d %H:%M:%S"));
}

void CChatRoomServerDlg::RemoveUser(int userID)
{
	auto it = m_users.find(userID);
	if (it != m_users.end())
	{
		CString logMsg;
		logMsg.Format(_T("用户 '%s' 离开聊天室"), it->second.nickname);
		AddLogMessage(logMsg);

		// 发送离开消息给所有用户
		ChatMessage leaveMsg;
		memset(&leaveMsg, 0, sizeof(leaveMsg));
		leaveMsg.type = MSG_PUBLIC;
		SafeStringCopy(leaveMsg.sender, sizeof(leaveMsg.sender), _T("系统"));

		CString leave;
		leave.Format(_T("用户 '%s' 离开了聊天室"), it->second.nickname);
		SafeStringCopy(leaveMsg.content, sizeof(leaveMsg.content), leave);
		SafeStringCopy(leaveMsg.timestamp, sizeof(leaveMsg.timestamp), GetCurrentTime());

		BroadcastMessage(leaveMsg, userID);

		m_users.erase(it);
		UpdateUserList();
	}

	// 清理Socket连接
	auto socketIt = m_clientSockets.find(userID);
	if (socketIt != m_clientSockets.end())
	{
		socketIt->second->Close();
		delete socketIt->second;
		m_clientSockets.erase(socketIt);
	}
}

void CChatRoomServerDlg::SafeStringCopy(char* dest, size_t destSize, const CString& src)
{
	if (dest == nullptr || destSize == 0) return;

	int len = WideCharToMultiByte(CP_UTF8, 0, src, -1, nullptr, 0, nullptr, nullptr);
	if (len > 0 && len <= (int)destSize)
	{
		WideCharToMultiByte(CP_UTF8, 0, src, -1, dest, len, nullptr, nullptr);
	}
	else
	{
		strncpy_s(dest, destSize, CT2A(src), _TRUNCATE);
	}
}

CString CChatRoomServerDlg::SafeStringRead(const char* src)
{
	if (src == nullptr) return _T("");

	int len = MultiByteToWideChar(CP_UTF8, 0, src, -1, nullptr, 0);
	if (len > 0)
	{
		wchar_t* buffer = new wchar_t[len];
		MultiByteToWideChar(CP_UTF8, 0, src, -1, buffer, len);
		CString result(buffer);
		delete[] buffer;
		return result;
	}

	return CString(src);
}