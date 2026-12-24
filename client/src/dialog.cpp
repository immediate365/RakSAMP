/*
	Windows for server dialogs (ShowPlayerDialog).

	One thread owns every dialog window. Each window keeps its own copy of the dialog it shows,
	so a response always carries the ID of the dialog the user actually answered.
*/

#include "main.h"
#include "dialog.h"

#include <algorithm>
#include <string>
#include <vector>

#define WM_SHOW_SERVER_DIALOG (WM_APP + 1)

#define MAX_RESPONSE_LEN 128
#define BUTTON_TOP 230
#define COLUMN_GAP 20
#define LIST_LEFT 10
#define MIN_LIST_WIDTH 365
#define MAX_LIST_WIDTH 760
#define MAX_DIALOG_COLUMNS 16

struct stDialogWindow
{
	stSAMPDialog dialog;
	std::vector<std::string> rows;		// as sent by the server
	std::vector<std::string> rowTexts;	// as displayed
	std::string header;
	std::string text;
	std::vector<int> tabStops;
	int iListWidth;
	bool bScrollText;
};

static HWND hwndHost = NULL, hwndDialog = NULL;
static HFONT hTextFont = NULL;

static bool IsList(const stSAMPDialog &dialog)
{
	return dialog.bDialogStyle == DIALOG_STYLE_LIST ||
		dialog.bDialogStyle == DIALOG_STYLE_TABLIST ||
		dialog.bDialogStyle == DIALOG_STYLE_TABLIST_HEADERS;
}

static bool HasInput(const stSAMPDialog &dialog)
{
	return dialog.bDialogStyle == DIALOG_STYLE_INPUT || dialog.bDialogStyle == DIALOG_STYLE_PASSWORD;
}

static std::vector<std::string> Split(const std::string &text, char separator)
{
	std::vector<std::string> parts;
	size_t start = 0, end;
	while((end = text.find(separator, start)) != std::string::npos)
	{
		parts.push_back(text.substr(start, end - start));
		start = end + 1;
	}
	parts.push_back(text.substr(start));
	return parts;
}

// Removes {RRGGBB} color codes.
static std::string StripColors(const std::string &text)
{
	std::string out;
	for(size_t i = 0; i < text.size(); i++)
	{
		if(text[i] == '{' && i + 7 < text.size() && text[i + 7] == '}' &&
			text.find_first_not_of("0123456789abcdefABCDEF", i + 1) == i + 7)
			i += 7;
		else
			out += text[i];
	}
	return out;
}

static int TextHeight(HDC hdc)
{
	TEXTMETRIC tm;
	GetTextMetrics(hdc, &tm);
	return tm.tmHeight;
}

static void DrawColumns(HDC hdc, int x, int y, const std::string &text, const std::vector<int> &tabStops)
{
	TabbedTextOut(hdc, x, y, text.c_str(), (int)text.size(), (int)tabStops.size(), tabStops.data(), x);
}

// Splits the rows and works out where each column starts.
static void PrepareList(stDialogWindow &window)
{
	std::vector<std::string> lines = Split(window.dialog.szInfo, '\n');
	for(size_t i = 0; i < lines.size(); i++)
	{
		if(!lines[i].empty())
			window.rows.push_back(lines[i]);
	}

	if(window.dialog.bDialogStyle == DIALOG_STYLE_TABLIST_HEADERS && !window.rows.empty())
	{
		window.header = StripColors(window.rows[0]);
		window.rows.erase(window.rows.begin());
	}

	for(size_t i = 0; i < window.rows.size(); i++)
		window.rowTexts.push_back(StripColors(window.rows[i]));

	std::vector<std::string> measured = window.rowTexts;
	measured.push_back(window.header);

	HDC hdc = GetDC(NULL);
	HGDIOBJ hOldFont = SelectObject(hdc, GetStockObject(SYSTEM_FONT));
	std::vector<int> widths;
	for(size_t i = 0; i < measured.size(); i++)
	{
		std::vector<std::string> columns = Split(measured[i], '\t');
		for(size_t c = 0; c < columns.size() && c < MAX_DIALOG_COLUMNS; c++)
		{
			SIZE size;
			GetTextExtentPoint32(hdc, columns[c].c_str(), (int)columns[c].size(), &size);
			if(c == widths.size())
				widths.push_back(0);
			widths[c] = (std::max)(widths[c], (int)size.cx);
		}
	}
	SelectObject(hdc, hOldFont);
	ReleaseDC(NULL, hdc);

	int x = 0;
	for(size_t c = 0; c < widths.size(); c++)
	{
		x += widths[c] + COLUMN_GAP;
		window.tabStops.push_back(x);
	}
	window.iListWidth = x;
}

static void PrepareText(stDialogWindow &window, int iWidth)
{
	window.text = StripColors(window.dialog.szInfo);

	RECT rect = { 0, 0, iWidth, 0 };
	HDC hdc = GetDC(NULL);
	HGDIOBJ hOldFont = SelectObject(hdc, hTextFont);
	DrawText(hdc, window.text.c_str(), (int)window.text.size(), &rect, DT_WORDBREAK | DT_EXPANDTABS | DT_CALCRECT);
	SelectObject(hdc, hOldFont);
	ReleaseDC(NULL, hdc);

	window.bScrollText = rect.bottom > (HasInput(window.dialog) ? 195 : 225);
}

static void AddButton(HWND hwnd, const char *szText, int x, int id)
{
	CreateWindowEx(0, "BUTTON", szText, WS_TABSTOP | WS_VISIBLE | WS_CHILD | (id == IDB_BUTTON1 ? BS_DEFPUSHBUTTON : 0),
		x, BUTTON_TOP, 100, 24, hwnd, (HMENU)(INT_PTR)id, GetModuleHandle(NULL), NULL);
}

static void CreateControls(HWND hwnd, const stDialogWindow &window)
{
	HINSTANCE hInst = GetModuleHandle(NULL);
	const stSAMPDialog &dialog = window.dialog;
	RECT client;
	GetClientRect(hwnd, &client);

	if(IsList(dialog))
	{
		int iTop = window.header.empty() ? 10 : 30;
		HWND hwndList = CreateWindowEx(0, "LISTBOX", "",
			WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | WS_BORDER | LBS_NOTIFY | LBS_HASSTRINGS | LBS_OWNERDRAWFIXED,
			LIST_LEFT, iTop, client.right - LIST_LEFT * 2, BUTTON_TOP - 6 - iTop, hwnd, (HMENU)IDL_LISTBOX, hInst, NULL);

		for(size_t i = 0; i < window.rowTexts.size(); i++)
			SendMessage(hwndList, LB_ADDSTRING, 0, (LPARAM)window.rowTexts[i].c_str());
		SendMessage(hwndList, LB_SETHORIZONTALEXTENT, window.iListWidth, 0);
	}
	else if(window.bScrollText)
	{
		std::string text;
		for(size_t i = 0; i < window.text.size(); i++)
		{
			if(window.text[i] == '\n')
				text += '\r';
			text += window.text[i];
		}

		HWND hwndText = CreateWindowEx(0, "EDIT", text.c_str(), WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
			0, 0, client.right, HasInput(dialog) ? 195 : 225, hwnd, NULL, hInst, NULL);
		SendMessage(hwndText, WM_SETFONT, (WPARAM)hTextFont, TRUE);
	}

	if(HasInput(dialog))
	{
		HWND hwndEdit = CreateWindowEx(0, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
			50, 200, 300, 24, hwnd, (HMENU)IDE_INPUTEDIT, hInst, NULL);
		SendMessage(hwndEdit, EM_LIMITTEXT, MAX_RESPONSE_LEN, 0);
	}

	int iMiddle = client.right / 2;
	if(dialog.bButton1Len && dialog.bButton2Len)
	{
		AddButton(hwnd, dialog.szButton1, iMiddle - 105, IDB_BUTTON1);
		AddButton(hwnd, dialog.szButton2, iMiddle + 5, IDB_BUTTON2);
	}
	else if(dialog.bButton1Len)
		AddButton(hwnd, dialog.szButton1, iMiddle - 50, IDB_BUTTON1);
}

static void Respond(HWND hwnd, const stDialogWindow &window, BYTE bButton)
{
	char szResponse[MAX_RESPONSE_LEN + 1] = "";
	WORD wItem = (WORD)-1;

	if(IsList(window.dialog))
	{
		if(bButton)
		{
			LRESULT selected = SendMessage(GetDlgItem(hwnd, IDL_LISTBOX), LB_GETCURSEL, 0, 0);
			if(selected < 0 || selected >= (LRESULT)window.rows.size())
				return;

			wItem = (WORD)selected;
			std::string text = window.rows[selected];
			if(window.dialog.bDialogStyle != DIALOG_STYLE_LIST)
				text = text.substr(0, text.find('\t')); // tablists respond with the first column
			strncpy(szResponse, text.c_str(), MAX_RESPONSE_LEN);
		}
	}
	else if(HasInput(window.dialog))
		GetWindowText(GetDlgItem(hwnd, IDE_INPUTEDIT), szResponse, sizeof(szResponse));

	sendDialogResponse(window.dialog.wDialogID, bButton, wItem, szResponse);
	DestroyWindow(hwnd);
}

static void DrawListItem(const DRAWITEMSTRUCT &item, const stDialogWindow &window)
{
	if(item.itemID >= window.rowTexts.size())
		return;

	bool bSelected = (item.itemState & ODS_SELECTED) != 0;
	FillRect(item.hDC, &item.rcItem, GetSysColorBrush(bSelected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
	SetTextColor(item.hDC, GetSysColor(bSelected ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
	SetBkMode(item.hDC, TRANSPARENT);
	DrawColumns(item.hDC, item.rcItem.left + 2, item.rcItem.top, window.rowTexts[item.itemID], window.tabStops);
	if(item.itemState & ODS_FOCUS)
		DrawFocusRect(item.hDC, &item.rcItem);
}

static LRESULT CALLBACK DialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	stDialogWindow *window = (stDialogWindow *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	if(msg == WM_NCCREATE)
	{
		SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCT *)lParam)->lpCreateParams);
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	if(!window)
		return DefWindowProc(hwnd, msg, wParam, lParam);

	switch(msg)
	{
	case WM_CREATE:
		CreateControls(hwnd, *window);
		return 0;

	case WM_COMMAND:
		if(LOWORD(wParam) == IDB_BUTTON1)
			Respond(hwnd, *window, 1);
		else if(LOWORD(wParam) == IDB_BUTTON2)
			Respond(hwnd, *window, 0);
		return 0;

	case WM_MEASUREITEM:
		{
			HDC hdc = GetDC(hwnd);
			HGDIOBJ hOldFont = SelectObject(hdc, GetStockObject(SYSTEM_FONT));
			((MEASUREITEMSTRUCT *)lParam)->itemHeight = TextHeight(hdc);
			SelectObject(hdc, hOldFont);
			ReleaseDC(hwnd, hdc);
		}
		return TRUE;

	case WM_DRAWITEM:
		DrawListItem(*(DRAWITEMSTRUCT *)lParam, *window);
		return TRUE;

	case WM_CTLCOLORSTATIC: // read-only text
		return (LRESULT)GetSysColorBrush(COLOR_WINDOW);

	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);
			if(!window->header.empty())
			{
				SelectObject(hdc, GetStockObject(SYSTEM_FONT));
				DrawColumns(hdc, LIST_LEFT + 3, 10, window->header, window->tabStops);
			}
			else if(!IsList(window->dialog) && !window->bScrollText)
			{
				RECT rect;
				GetClientRect(hwnd, &rect);
				HGDIOBJ hOldFont = SelectObject(hdc, hTextFont);
				DrawText(hdc, window->text.c_str(), (int)window->text.size(), &rect, DT_WORDBREAK | DT_EXPANDTABS);
				SelectObject(hdc, hOldFont);
			}
			EndPaint(hwnd, &ps);
		}
		return 0;

	case WM_NCDESTROY:
		SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
		delete window;
		if(hwndDialog == hwnd)
			hwndDialog = NULL;
		return 0;
	}

	return DefWindowProc(hwnd, msg, wParam, lParam);
}

static void OpenDialogWindow(stDialogWindow *window)
{
	int iWidth = 400;
	if(IsList(window->dialog))
	{
		PrepareList(*window);
		int iListWidth = window->iListWidth + GetSystemMetrics(SM_CXVSCROLL);
		iWidth += (std::max)(0, (std::min)(iListWidth, MAX_LIST_WIDTH) - MIN_LIST_WIDTH);
	}
	else
		PrepareText(*window, iWidth - 16);

	RECT rect;
	GetWindowRect(settings.iConsole ? GetConsoleWindow() : hwnd, &rect);

	std::string title = StripColors(window->dialog.szTitle);
	hwndDialog = CreateWindowEx(0, "dlgWndClass", title.c_str(), WS_OVERLAPPED,
		rect.right, rect.top, iWidth, 300, NULL, NULL, GetModuleHandle(NULL), window);
	if(hwndDialog == NULL)
		return;

	ShowWindow(hwndDialog, SW_SHOWNORMAL);
	UpdateWindow(hwndDialog);
	SetForegroundWindow(hwndDialog);
}

static LRESULT CALLBACK HostProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if(msg == WM_SHOW_SERVER_DIALOG)
	{
		if(hwndDialog)
			DestroyWindow(hwndDialog);
		if(lParam)
			OpenDialogWindow((stDialogWindow *)lParam);
		return 0;
	}
	return DefWindowProc(hwnd, msg, wParam, lParam);
}

static DWORD WINAPI DialogThread(PVOID hReady)
{
	WNDCLASSEX wc = { sizeof(WNDCLASSEX) };
	wc.hInstance = GetModuleHandle(NULL);
	wc.lpfnWndProc = HostProc;
	wc.lpszClassName = "dlgHostClass";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = DialogProc;
	wc.lpszClassName = "dlgWndClass";
	wc.hIcon = wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	RegisterClassEx(&wc);

	hTextFont = CreateFont(18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, "Tahoma");
	hwndHost = CreateWindowEx(0, "dlgHostClass", "", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, wc.hInstance, NULL);
	SetEvent((HANDLE)hReady);

	MSG msg;
	while(GetMessage(&msg, NULL, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return 0;
}

void ShowServerDialog(const stSAMPDialog &dialog)
{
	if(hwndHost == NULL)
	{
		HANDLE hReady = CreateEvent(NULL, TRUE, FALSE, NULL);
		HANDLE hThread = CreateThread(NULL, 0, DialogThread, hReady, 0, NULL);
		if(hThread)
		{
			WaitForSingleObject(hReady, INFINITE);
			CloseHandle(hThread);
		}
		CloseHandle(hReady);
	}

	stDialogWindow *window = new stDialogWindow();
	window->dialog = dialog;
	if(!PostMessage(hwndHost, WM_SHOW_SERVER_DIALOG, 0, (LPARAM)window))
		delete window;
}

void CloseServerDialog()
{
	if(hwndHost)
		PostMessage(hwndHost, WM_SHOW_SERVER_DIALOG, 0, 0);
}
