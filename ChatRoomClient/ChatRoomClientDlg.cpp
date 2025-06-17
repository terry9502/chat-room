#include "stdafx.h"
#include "ChatRoomClient.h"
#include "ChatRoomClientDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CClientSocket 实现
CClientSocket::CClientSocket() : m_pParent(nullptr)
{
}

CClientSocket::~CClientSocket()
{
}

void CClientSocket::OnConnect(int nErrorCode)
{
	if (m_pParent)
	{
		m_pParent->PostMessage(WM_SOCKET_CONNECT, nErrorCode, 0);
	}
	CAsyncSocket::OnConnect(nErrorCode);
}

void CClientSocket::OnReceive(int nErrorCode)
{
	if (nErrorCode == 0 && m_pParent)
	{
		m_pParent->PostMessage(WM_SOCKET_RECEIVE, 0, 0);
	}
	CAsyncSocket::OnReceive(nErrorCode);
}

void CClientSocket::OnClose(int nErrorCode)
{
	if (m_pParent)
	{
		m_pParent->PostMessage(WM_SOCKET_CLOSE, nErrorCode, 0);
	}
	CAsyncSocket::OnClose(nErrorCode);
}

// CChatRoomClientDlg 实现
BEGIN_MESSAGE_MAP(CChatRoomClientDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_CONNECT, &CChatRoomClientDlg::OnBnClickedConnect)
	ON_BN_CLICKED(IDC_DISCONNECT, &CChatRoomClientDlg::OnBnClickedDisconnect)
	ON_BN_CLICKED(IDC_SEND_PUBLIC, &CChatRoomClientDlg::OnBnClickedSendPublic)
	ON_BN_CLICKED(IDC_SEND_PRIVATE, &CChatRoomClientDlg::OnBnClickedSendPrivate)
	ON_BN_CLICKED(IDC_CLEAR_CHAT, &CChatRoomClientDlg::OnBnClickedClearChat)
	ON_BN_CLICKED(IDC_SAVE_CHAT, &CChatRoomClientDlg::OnBnClickedSaveChat)
	ON_MESSAGE(WM_SOCKET_CONNECT, &CChatRoomClientDlg::OnSocketConnect)
	ON_MESSAGE(WM_SOCKET_RECEIVE, &CChatRoomClientDlg::OnSocketReceive)
	ON_MESSAGE(WM_SOCKET_CLOSE, &CChatRoomClientDlg::OnSocketClose)
	ON_EN_CHANGE(IDC_EDIT_MESSAGE, &CChatRoomClientDlg::OnEnChangeEditMessage)
END_MESSAGE_MAP()

CChatRoomClientDlg::CChatRoomClientDlg(CWnd* pParent)
	: CDialogEx(IDD_CHATROOMCLIENT_DIALOG, pParent)
	, m_bConnected(false)
	, m_currentPage(0)
	, m_recordsPerPage(20)
	, m_totalPages(0)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

CChatRoomClientDlg::~CChatRoomClientDlg()
{
	if (m_bConnected)
	{
		m_clientSocket.Close();
	}
}

void CChatRoomClientDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_SERVER_IP, m_editServerIP);
	DDX_Control(pDX, IDC_EDIT_SERVER_PORT, m_editServerPort);
	DDX_Control(pDX, IDC_EDIT_NICKNAME, m_editNickname);
	DDX_Control(pDX, IDC_EDIT_CHAT_DISPLAY, m_editChatDisplay);
	DDX_Control(pDX, IDC_EDIT_MESSAGE, m_editMessage);
	DDX_Control(pDX, IDC_EDIT_PRIVATE_RECEIVER, m_editPrivateReceiver);
	DDX_Control(pDX, IDC_CONNECT, m_btnConnect);
	DDX_Control(pDX, IDC_DISCONNECT, m_btnDisconnect);
	DDX_Control(pDX, IDC_SEND_PUBLIC, m_btnSendPublic);
	DDX_Control(pDX, IDC_SEND_PRIVATE, m_btnSendPrivate);
	DDX_Control(pDX, IDC_CLEAR_CHAT, m_btnClearChat);
	DDX_Control(pDX, IDC_SAVE_CHAT, m_btnSaveChat);
	DDX_Control(pDX, IDC_STATIC_PAGE_INFO, m_staticPageInfo);
	DDX_Control(pDX, IDC_STATIC_STATUS, m_staticStatus);
}

BOOL CChatRoomClientDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	SetIcon(m_hIcon, TRUE);
	SetIcon(m_hIcon, FALSE);

	// 初始化控件默认值
	m_editServerIP.SetWindowText(_T("127.0.0.1"));
	m_editServerPort.SetWindowText(_T("8888"));
	m_editNickname.SetWindowText(_T("用户"));

	// 设置聊天显示框为只读
	m_editChatDisplay.SetReadOnly(TRUE);

	// 初始化翻页相关变量
	m_currentPage = 0;
	m_recordsPerPage = 20;
	m_totalPages = 1;

	// 初始化连接状态
	UpdateConnectionStatus(false);

	// 初始化记录数显示
	UpdateRecordInfo();

	SetWindowText(_T("聊天室客户端"));

	return TRUE;
}

void CChatRoomClientDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	CDialogEx::OnSysCommand(nID, lParam);
}

void CChatRoomClientDlg::OnPaint()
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

HCURSOR CChatRoomClientDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CChatRoomClientDlg::OnBnClickedConnect()
{
	CString serverIP, serverPort, nickname;
	m_editServerIP.GetWindowText(serverIP);
	m_editServerPort.GetWindowText(serverPort);
	m_editNickname.GetWindowText(nickname);

	if (serverIP.IsEmpty() || serverPort.IsEmpty() || nickname.IsEmpty())
	{
		MessageBox(_T("请填写完整的服务器信息和昵称"), _T("错误"), MB_OK | MB_ICONERROR);
		return;
	}

	int nPort = _tstoi(serverPort);
	if (nPort <= 0 || nPort > 65535)
	{
		MessageBox(_T("端口号范围应在1-65535之间"), _T("错误"), MB_OK | MB_ICONERROR);
		return;
	}

	m_nickname = nickname;

	// 重置Socket状态
	if (m_clientSocket.m_hSocket != INVALID_SOCKET)
	{
		m_clientSocket.Close();
	}
	Sleep(100);

	// 创建Socket时指定所有需要的事件
	if (!m_clientSocket.Create(0, SOCK_STREAM, FD_CONNECT | FD_READ | FD_CLOSE))
	{
		MessageBox(_T("创建客户端Socket失败"), _T("错误"), MB_OK | MB_ICONERROR);
		return;
	}

	m_clientSocket.SetParent(this);

	// 连接服务器
	if (!m_clientSocket.Connect(serverIP, nPort))
	{
		DWORD dwError = GetLastError();
		if (dwError != WSAEWOULDBLOCK)
		{
			CString errorMsg;
			errorMsg.Format(_T("连接失败，错误: %d"), dwError);
			MessageBox(errorMsg, _T("连接错误"), MB_OK | MB_ICONERROR);
			m_clientSocket.Close();
			return;
		}
	}

	m_staticStatus.SetWindowText(_T("状态: 正在连接..."));
}

void CChatRoomClientDlg::OnBnClickedDisconnect()
{
	if (m_bConnected)
	{
		// 发送退出消息
		SendChatMessage(MSG_LOGOUT, _T(""));
		m_clientSocket.Close();
		UpdateConnectionStatus(false);
	}
}

void CChatRoomClientDlg::OnBnClickedSendPublic()
{
	CString message;
	m_editMessage.GetWindowText(message);

	if (message.IsEmpty())
	{
		MessageBox(_T("请输入要发送的消息"), _T("提示"), MB_OK | MB_ICONINFORMATION);
		return;
	}

	if (!m_bConnected)
	{
		MessageBox(_T("未连接到服务器"), _T("错误"), MB_OK | MB_ICONERROR);
		return;
	}

	SendChatMessage(MSG_PUBLIC, message);

	// 添加到本地聊天记录
	AddChatRecord(m_nickname, message, GetCurrentTime());

	// 清空输入框
	m_editMessage.SetWindowText(_T(""));
}

void CChatRoomClientDlg::OnBnClickedSendPrivate()
{
	CString message, receiver;
	m_editMessage.GetWindowText(message);
	m_editPrivateReceiver.GetWindowText(receiver);

	if (message.IsEmpty() || receiver.IsEmpty())
	{
		MessageBox(_T("请输入要发送的消息和接收者昵称"), _T("提示"), MB_OK | MB_ICONINFORMATION);
		return;
	}

	if (!m_bConnected)
	{
		MessageBox(_T("未连接到服务器"), _T("错误"), MB_OK | MB_ICONERROR);
		return;
	}

	SendChatMessage(MSG_PRIVATE, message, receiver);

	// 添加到本地聊天记录
	CString privateMsg;
	privateMsg.Format(_T("(私聊给 %s): %s"), receiver, message);
	AddChatRecord(m_nickname, privateMsg, GetCurrentTime(), true, receiver);

	// 清空输入框
	m_editMessage.SetWindowText(_T(""));
}

void CChatRoomClientDlg::OnBnClickedClearChat()
{
	m_chatHistory.clear();
	m_currentPage = 0;
	m_totalPages = 1;

	DisplayChatHistory();
	UpdateRecordInfo(); // 清空后更新记录数显示
}

void CChatRoomClientDlg::OnBnClickedSaveChat()
{
	SaveChatToFile();
}


LRESULT CChatRoomClientDlg::OnSocketConnect(WPARAM wParam, LPARAM lParam)
{
	int nErrorCode = (int)wParam;

	if (nErrorCode == 0)
	{
		// 连接成功，发送登录消息
		UpdateConnectionStatus(true);
		SendChatMessage(MSG_LOGIN, _T(""));

		CString msg;
		msg.Format(_T("成功连接到服务器，欢迎 %s！"), m_nickname);
		AddChatRecord(_T("系统"), msg, GetCurrentTime());
	}
	else
	{
		MessageBox(_T("连接服务器失败"), _T("错误"), MB_OK | MB_ICONERROR);
		m_clientSocket.Close();
		UpdateConnectionStatus(false);
	}

	return 0;
}

LRESULT CChatRoomClientDlg::OnSocketReceive(WPARAM wParam, LPARAM lParam)
{
	ChatMessage msg;
	memset(&msg, 0, sizeof(msg));

	int nReceived = m_clientSocket.Receive(&msg, sizeof(ChatMessage));

	if (nReceived == sizeof(ChatMessage))
	{
		// 使用安全的字符串读取
		CString sender = SafeStringRead(msg.sender);
		CString content = SafeStringRead(msg.content);
		CString timestamp = SafeStringRead(msg.timestamp);

		switch (msg.type)
		{
		case MSG_PUBLIC:
			AddChatRecord(sender, content, timestamp);
			break;

		case MSG_PRIVATE:
		{
			CString privateMsg;
			privateMsg.Format(_T("(私聊): %s"), content);
			AddChatRecord(sender, privateMsg, timestamp, true);
		}
		break;
		}
	}
	else if (nReceived == SOCKET_ERROR)
	{
		DWORD error = GetLastError();
		if (error != WSAEWOULDBLOCK)
		{
			AddChatRecord(_T("系统"), _T("接收消息时发生错误"), GetCurrentTime());
		}
	}
	else if (nReceived == 0)
	{
		AddChatRecord(_T("系统"), _T("与服务器连接断开"), GetCurrentTime());
		UpdateConnectionStatus(false);
	}

	return 0;
}

LRESULT CChatRoomClientDlg::OnSocketClose(WPARAM wParam, LPARAM lParam)
{
	UpdateConnectionStatus(false);
	AddChatRecord(_T("系统"), _T("与服务器的连接已断开"), GetCurrentTime());
	return 0;
}

void CChatRoomClientDlg::OnEnChangeEditMessage()
{
	// 可以在这里添加输入提示或字数统计功能
}

void CChatRoomClientDlg::UpdateConnectionStatus(bool connected)
{
	m_bConnected = connected;

	if (connected)
	{
		m_btnConnect.EnableWindow(FALSE);
		m_btnDisconnect.EnableWindow(TRUE);
		m_staticStatus.SetWindowText(_T("状态: 已连接"));
		EnableControls(true);
	}
	else
	{
		m_btnConnect.EnableWindow(TRUE);
		m_btnDisconnect.EnableWindow(FALSE);
		m_staticStatus.SetWindowText(_T("状态: 未连接"));
		EnableControls(false);
	}
}


// 修复后的AddChatRecord函数 - 添加记录数更新
void CChatRoomClientDlg::AddChatRecord(const CString& sender, const CString& content,
	const CString& timestamp, bool isPrivate, const CString& receiver)
{
	ChatRecord record;
	record.sender = sender;
	record.content = content;
	record.timestamp = timestamp;
	record.isPrivate = isPrivate;
	record.receiver = receiver;

	m_chatHistory.push_back(record);

	// 重新计算总页数（即使不使用翻页，也需要正确计算）
	m_totalPages = (int)((m_chatHistory.size() + m_recordsPerPage - 1) / m_recordsPerPage);
	if (m_totalPages <= 0) m_totalPages = 1;

	// 自动跳转到最后一页显示新消息
	m_currentPage = m_totalPages - 1;
	if (m_currentPage < 0) m_currentPage = 0;

	DisplayChatHistory();
	UpdateRecordInfo(); // 更新记录数显示
}

void CChatRoomClientDlg::UpdateRecordInfo()
{
	CString recordInfo;
	if (m_chatHistory.empty())
	{
		recordInfo = _T("无聊天记录");
	}
	else
	{
		recordInfo.Format(_T("共 %d 条聊天记录"), (int)m_chatHistory.size());
	}

	// 更新静态文本控件显示
	m_staticPageInfo.SetWindowText(recordInfo);
}

void CChatRoomClientDlg::DisplayChatHistory()
{
	CString displayText;

	if (m_chatHistory.empty())
	{
		m_editChatDisplay.SetWindowText(_T("暂无聊天记录"));
		return;
	}

	// 显示所有聊天记录（滚动模式）
	for (size_t i = 0; i < m_chatHistory.size(); i++)
	{
		const ChatRecord& record = m_chatHistory[i];
		CString line;

		if (record.isPrivate)
		{
			line.Format(_T("[%s] %s %s\r\n"),
				record.timestamp, record.sender, record.content);
		}
		else
		{
			line.Format(_T("[%s] %s: %s\r\n"),
				record.timestamp, record.sender, record.content);
		}

		displayText += line;
	}

	m_editChatDisplay.SetWindowText(displayText);

	// 自动滚动到底部显示最新消息
	int nLines = m_editChatDisplay.GetLineCount();
	if (nLines > 1)
	{
		m_editChatDisplay.LineScroll(nLines);
		// 将光标移动到最后
		int nLength = m_editChatDisplay.GetWindowTextLength();
		m_editChatDisplay.SetSel(nLength, nLength);
	}
}



void CChatRoomClientDlg::SendChatMessage(int type, const CString& content, const CString& receiver)
{
	if (!m_bConnected) return;
	if (m_clientSocket.m_hSocket == INVALID_SOCKET) return;

	ChatMessage msg;
	memset(&msg, 0, sizeof(msg));

	msg.type = type;
	SafeStringCopy(msg.sender, sizeof(msg.sender), m_nickname);
	SafeStringCopy(msg.receiver, sizeof(msg.receiver), receiver);
	SafeStringCopy(msg.content, sizeof(msg.content), content);
	SafeStringCopy(msg.timestamp, sizeof(msg.timestamp), GetCurrentTime());

	m_clientSocket.Send(&msg, sizeof(ChatMessage));
}

CString CChatRoomClientDlg::GetCurrentTime()
{
	CTime time = CTime::GetCurrentTime();
	return time.Format(_T("%Y-%m-%d %H:%M:%S"));
}

// 修复SaveChatToFile函数语法错误

void CChatRoomClientDlg::SaveChatToFile()
{
	if (m_chatHistory.empty())
	{
		MessageBox(_T("没有聊天记录可保存"), _T("提示"), MB_OK | MB_ICONINFORMATION);
		return;
	}

	CFileDialog dlg(FALSE, _T("txt"), _T("聊天记录.txt"),
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
		_T("文本文件 (*.txt)|*.txt|所有文件 (*.*)|*.*||"));

	if (dlg.DoModal() == IDOK)
	{
		CString filePath = dlg.GetPathName();

		// 检查文件路径是否为空
		if (filePath.IsEmpty())
		{
			MessageBox(_T("无效的文件路径"), _T("保存失败"), MB_OK | MB_ICONERROR);
			return;
		}

		// 直接使用Windows API进行文件写入，避免CStdioFile的Unicode问题
		HANDLE hFile = CreateFile(filePath, GENERIC_WRITE, 0, NULL,
			CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

		if (hFile == INVALID_HANDLE_VALUE)
		{
			DWORD dwError = GetLastError();
			CString errorMsg;
			errorMsg.Format(_T("无法创建文件，系统错误代码: %d\n路径: %s"),
				dwError, filePath);
			MessageBox(errorMsg, _T("保存失败"), MB_OK | MB_ICONERROR);
			return;
		}

		// 构建聊天内容
		CString allContent = BuildChatContent();

		// 写入BOM标记，确保记事本等程序能正确识别UTF-8编码
		BYTE bom[] = { 0xEF, 0xBB, 0xBF };
		DWORD bomWritten;
		WriteFile(hFile, bom, 3, &bomWritten, NULL);

		// 转换为UTF-8编码
		int utf8Len = WideCharToMultiByte(CP_UTF8, 0, allContent, -1, NULL, 0, NULL, NULL);
		if (utf8Len > 0)
		{
			char* utf8Buffer = new char[utf8Len];
			int actualLen = WideCharToMultiByte(CP_UTF8, 0, allContent, -1, utf8Buffer, utf8Len, NULL, NULL);

			if (actualLen > 0)
			{
				DWORD bytesWritten;
				// 写入实际内容（不包括结尾的null字符）
				BOOL writeResult = WriteFile(hFile, utf8Buffer, actualLen - 1, &bytesWritten, NULL);

				// 强制刷新文件缓冲区
				FlushFileBuffers(hFile);

				delete[] utf8Buffer;
				CloseHandle(hFile);

				if (writeResult && bytesWritten > 0)
				{
					// 验证文件是否确实写入成功
					WIN32_FIND_DATA findData;
					HANDLE hFind = FindFirstFile(filePath, &findData);
					if (hFind != INVALID_HANDLE_VALUE)
					{
						FindClose(hFind);

						CString successMsg;
						successMsg.Format(_T("聊天记录已成功保存到:\n%s\n\n文件大小: %d 字节\n共保存 %d 条记录"),
							filePath, findData.nFileSizeLow, (int)m_chatHistory.size());
						MessageBox(successMsg, _T("保存成功"), MB_OK | MB_ICONINFORMATION);
					}
					else
					{
						MessageBox(_T("保存完成但无法验证文件"), _T("警告"), MB_OK | MB_ICONWARNING);
					}
				}
				else
				{
					DWORD writeError = GetLastError();
					CString errorMsg;
					errorMsg.Format(_T("写入文件失败，错误代码: %d\n尝试写入 %d 字节，实际写入 %d 字节"),
						writeError, actualLen - 1, bytesWritten);
					MessageBox(errorMsg, _T("保存失败"), MB_OK | MB_ICONERROR);
				}
			}
			else
			{
				delete[] utf8Buffer;
				CloseHandle(hFile);
				MessageBox(_T("字符编码转换失败"), _T("保存失败"), MB_OK | MB_ICONERROR);
			}
		}
		else
		{
			CloseHandle(hFile);
			MessageBox(_T("获取UTF-8编码长度失败"), _T("保存失败"), MB_OK | MB_ICONERROR);
		}
	}
}

// 辅助函数：构建聊天内容
CString CChatRoomClientDlg::BuildChatContent()
{
	CString content;

	// 写入文件头
	content += _T("聊天记录导出文件\r\n");
	content += _T("导出时间: ") + GetCurrentTime() + _T("\r\n");
	content += _T("用户昵称: ") + m_nickname + _T("\r\n");

	// 分隔线
	CString separator;
	for (int i = 0; i < 50; i++)
	{
		separator += _T("=");
	}
	content += separator + _T("\r\n\r\n");

	// 写入聊天记录
	for (size_t i = 0; i < m_chatHistory.size(); i++)
	{
		const ChatRecord& record = m_chatHistory[i];
		CString line;

		if (record.isPrivate)
		{
			line.Format(_T("[%s] %s %s\r\n"),
				record.timestamp, record.sender, record.content);
		}
		else
		{
			line.Format(_T("[%s] %s: %s\r\n"),
				record.timestamp, record.sender, record.content);
		}
		content += line;
	}

	// 写入文件尾
	content += _T("\r\n") + separator + _T("\r\n");
	content += _T("聊天记录导出完成\r\n");

	CString recordCount;
	recordCount.Format(_T("总记录数: %d 条\r\n"), (int)m_chatHistory.size());
	content += recordCount;

	return content;
}


void CChatRoomClientDlg::EnableControls(bool enabled)
{
	m_btnSendPublic.EnableWindow(enabled);
	m_btnSendPrivate.EnableWindow(enabled);
	m_editMessage.EnableWindow(enabled);
	m_editPrivateReceiver.EnableWindow(enabled);

	// 连接相关控件
	m_editServerIP.EnableWindow(!enabled);
	m_editServerPort.EnableWindow(!enabled);
	m_editNickname.EnableWindow(!enabled);
}

void CChatRoomClientDlg::SafeStringCopy(char* dest, size_t destSize, const CString& src)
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

CString CChatRoomClientDlg::SafeStringRead(const char* src)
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