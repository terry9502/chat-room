#pragma once
#include "afxcmn.h"
#include "afxwin.h"
#include <afxsock.h>
#include <vector>

// 复用服务器端的消息结构体和常量
#define MSG_LOGIN       1
#define MSG_LOGOUT      2
#define MSG_PUBLIC      3
#define MSG_PRIVATE     4
#define MSG_USER_LIST   5

struct ChatMessage {
	int type;
	char sender[32];
	char receiver[32];
	char content[512];
	char timestamp[32];
};

// 聊天记录结构体
struct ChatRecord {
	CString sender;
	CString content;
	CString timestamp;
	bool isPrivate;
	CString receiver;

	ChatRecord() : isPrivate(false) {}
};

// 客户端Socket类
class CClientSocket : public CAsyncSocket
{
public:
	CClientSocket();
	virtual ~CClientSocket();

	void SetParent(CWnd* pParent) { m_pParent = pParent; }

protected:
	virtual void OnConnect(int nErrorCode);
	virtual void OnReceive(int nErrorCode);
	virtual void OnClose(int nErrorCode);

private:
	CWnd* m_pParent;
};

// CChatRoomClientDlg 对话框
class CChatRoomClientDlg : public CDialogEx
{
public:
	CChatRoomClientDlg(CWnd* pParent = NULL);
	virtual ~CChatRoomClientDlg();

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_CHATROOMCLIENT_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();

	// 客户端功能函数
	afx_msg void OnBnClickedConnect();
	afx_msg void OnBnClickedDisconnect();
	afx_msg void OnBnClickedSendPublic();
	afx_msg void OnBnClickedSendPrivate();
	afx_msg void OnBnClickedClearChat();
	afx_msg void OnBnClickedSaveChat();
	afx_msg LRESULT OnSocketConnect(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnSocketReceive(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnSocketClose(WPARAM wParam, LPARAM lParam);
	afx_msg void OnEnChangeEditMessage();

	DECLARE_MESSAGE_MAP()

protected:
	HICON m_hIcon;

private:
	// 控件变量
	CEdit m_editServerIP;
	CEdit m_editServerPort;
	CEdit m_editNickname;
	CEdit m_editChatDisplay;
	CEdit m_editMessage;
	CEdit m_editPrivateReceiver;
	CButton m_btnConnect;
	CButton m_btnDisconnect;
	CButton m_btnSendPublic;
	CButton m_btnSendPrivate;
	CButton m_btnClearChat;
	CButton m_btnSaveChat;
	CButton m_btnPrevPage;
	CButton m_btnNextPage;
	CStatic m_staticPageInfo;
	CStatic m_staticStatus;

	// 网络相关
	CClientSocket m_clientSocket;
	bool m_bConnected;
	CString m_nickname;

	// 聊天记录相关
	std::vector<ChatRecord> m_chatHistory;
	int m_currentPage;
	int m_recordsPerPage;
	int m_totalPages;

	// 辅助函数
	void UpdateConnectionStatus(bool connected);
	void AddChatRecord(const CString& sender, const CString& content,
		const CString& timestamp, bool isPrivate = false,
		const CString& receiver = _T(""));
	void DisplayChatHistory();
	void SendChatMessage(int type, const CString& content, const CString& receiver = _T(""));
	CString GetCurrentTime();
	void SaveChatToFile();
	void EnableControls(bool enabled);
	void SafeStringCopy(char* dest, size_t destSize, const CString& src);
	CString SafeStringRead(const char* src);
	void UpdateRecordInfo();

	CString BuildChatContent();
};

// 自定义消息
#define WM_SOCKET_CONNECT   (WM_USER + 10)
#define WM_SOCKET_RECEIVE   (WM_USER + 11)
#define WM_SOCKET_CLOSE     (WM_USER + 12)