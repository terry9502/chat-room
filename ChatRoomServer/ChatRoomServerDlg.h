#pragma once
#include "afxcmn.h"
#include "afxwin.h"
#include <afxsock.h>
#include <vector>
#include <map>

// 消息类型定义
#define MSG_LOGIN       1
#define MSG_LOGOUT      2
#define MSG_PUBLIC      3
#define MSG_PRIVATE     4
#define MSG_USER_LIST   5

// 消息结构体
struct ChatMessage {
	int type;
	char sender[32];
	char receiver[32];
	char content[512];
	char timestamp[32];
};

// 用户信息结构体
struct UserInfo {
	CString nickname;
	CString ip;
	int port;
	CAsyncSocket* socket;

	UserInfo() : port(0), socket(nullptr) {}
};

// 服务器Socket类
class CServerSocket : public CAsyncSocket
{
public:
	CServerSocket();
	virtual ~CServerSocket();

	void SetParent(CWnd* pParent) { m_pParent = pParent; }

protected:
	virtual void OnAccept(int nErrorCode);

private:
	CWnd* m_pParent;
};

// 客户端Socket类
class CClientSocketEx : public CAsyncSocket
{
public:
	CClientSocketEx();
	virtual ~CClientSocketEx();

	void SetParent(CWnd* pParent) { m_pParent = pParent; }
	void SetUserID(int id) { m_userID = id; }
	int GetUserID() const { return m_userID; }

protected:
	virtual void OnReceive(int nErrorCode);
	virtual void OnClose(int nErrorCode);

private:
	CWnd* m_pParent;
	int m_userID;
};

// CChatRoomServerDlg 对话框
class CChatRoomServerDlg : public CDialogEx
{
public:
	CChatRoomServerDlg(CWnd* pParent = NULL);
	virtual ~CChatRoomServerDlg();

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_CHATROOMSERVER_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();

	// 服务器功能函数
	afx_msg void OnBnClickedStartServer();
	afx_msg void OnBnClickedStopServer();
	afx_msg void OnBnClickedClearLog();
	afx_msg LRESULT OnSocketAccept(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnSocketReceive(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnSocketClose(WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()

protected:
	HICON m_hIcon;

private:
	// 控件变量
	CEdit m_editIP;
	CEdit m_editPort;
	CEdit m_editLog;
	CListCtrl m_listUsers;
	CButton m_btnStart;
	CButton m_btnStop;
	CButton m_btnClear;

	// 网络相关
	CServerSocket m_serverSocket;
	std::map<int, CClientSocketEx*> m_clientSockets;
	std::map<int, UserInfo> m_users;
	int m_nextUserID;
	bool m_bServerRunning;

	// 辅助函数
	void AddLogMessage(const CString& message);
	void UpdateUserList();
	void BroadcastMessage(const ChatMessage& msg, int excludeUserID = -1);
	void SendToUser(int userID, const ChatMessage& msg);
	void ProcessMessage(int userID, const ChatMessage& msg);
	CString GetCurrentTime();
	void RemoveUser(int userID);
	void SafeStringCopy(char* dest, size_t destSize, const CString& src);
	CString SafeStringRead(const char* src);
};

// 自定义消息
#define WM_SOCKET_ACCEPT    (WM_USER + 1)
#define WM_SOCKET_RECEIVE   (WM_USER + 2)
#define WM_SOCKET_CLOSE     (WM_USER + 3)