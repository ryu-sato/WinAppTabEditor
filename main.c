//======================================================================
//
//		main.c
//
//======================================================================

//----------------------------------------------------------------------
// Include
//----------------------------------------------------------------------

#include <windows.h>
#include <commctrl.h>
//#include <richedit.h>
#include "resource.h"
#include "Common.h"

//----------------------------------------------------------------------
// Define
//----------------------------------------------------------------------

#ifndef STRICT
	#define STRICT
#endif

//----------------------------------------------------------------------
// Local Function
//----------------------------------------------------------------------

/* Procedure */
static LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);
static LRESULT CALLBACK OptionProc(HWND, UINT, WPARAM, LPARAM);
static LRESULT CALLBACK TextInfoProc(HWND, UINT, WPARAM, LPARAM);
static LRESULT CALLBACK MovePlaceProc(HWND, UINT, WPARAM, LPARAM);

/* SubClass */
static LRESULT CALLBACK EditSubProc(HWND, UINT, WPARAM, LPARAM);

/* Edit */
static BOOL CreateEditBox(HWND);
static HWND GetFindText(HWND);
static BOOL SetFindNext(HWND);
static BOOL FindEditWord(HWND, LPARAM);
static BOOL GetFontInfo(HWND);
static BOOL DeleteEditBox(HWND, int);
static BOOL DeleteAllEditBox(HWND);

/* File */
static BOOL DragDrop_GetFile(HWND, WPARAM, LPARAM);
static void SetOptionIni(HWND);
static void GetOptionIni(HWND);

/* Common Control */
static BOOL CreateToolBar(HWND);
static BOOL CreateStatusBar(HWND);
static BOOL CreateTabCtrl(HWND);

/* Window */
static void SetWindowSize(HWND);
static void SetWindowCenter(HWND);

/* Menu */
static void CheckPopMenu(WPARAM, LPARAM);

/* Tab Ctrl */
static void SetTabCurSel(int);
static int LastTabCtrlNum(void);

/* Initialize */
static BOOL InitWindow(HWND);

//----------------------------------------------------------------------
// Global Variables
//----------------------------------------------------------------------

TC_ITEMINFO tcIINow;

//----------------------------------------------------------------------
// Global Variables
//----------------------------------------------------------------------

static HINSTANCE hInst;					//インスタンスハンドル
static HINSTANCE hRichLib;				//

HWND hTool;								//ツールバーのハンドル
HWND hToolTip;							//ツールチップのハンドル
HWND hTabCtrl;							//タブコントロールのハンドル
HWND hStatus;							//ステータスバーのハンドル

static char ini_path[BUF_SIZE];			//INIファイルへのパス
static int iFileCount = 1;				//無題の数

static char szFindWhat[BUF_SIZE];		//検索文字列
static char find[BUF_SIZE];
static int charsize = 0;				//大文字・小文字を判断(チェック)
static int bitsize = 0;					//全角・半角を判断(チェック)
static int findcheck = 1;				//置き換えの動作を確認(チェック)
static int onlyselect = 0;				//選択した部分のみ置き換え(チェック)
static int finddirection_up = 1;		//検索方向上(ラジオ)
static int finddirection_down = 0;		//検索方向下(ラジオ)
static int TabSize = 4;					//タブの文字数
static int FindDown;					//検索方向を区別するフラグ
static int MatchCase;					//大文字小文字を区別するフラグ

static HWND hFind;

static HFONT hFont;						//フォントのハンドル
static LOGFONT lf;						//ログフォント

static char FontFace[32];				//フォントの種類
static char FontStyle[10];				//フォントスタイル
static int FontItalic;					//斜体
static int FontSize;					//フォントサイズ
static int FontWeight;					//フォントの太さ

//======================================================================
// WinMain
// メイン
//======================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInst,
				   LPSTR lpCmdLine, int nCmdShow)
{
	WNDCLASS wc;
	HWND     hWnd;
	MSG      msg;
	HACCEL   hAccel;

	hInst = hInstance;

	wc.style		 = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc	 = WindowProc;
	wc.cbClsExtra	 = 0;
	wc.cbWndExtra	 = 0;
	wc.hInstance	 = hInstance;
	wc.hIcon		 = LoadIcon(hInstance, "IDI_MAINFRAME");
	wc.hCursor		 = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
	wc.lpszMenuName	 = "EDITORMENU";
	wc.lpszClassName = WND_CLASS_NAME;

	if(!RegisterClass(&wc))
		return 0;

	hWnd = CreateWindow(WND_CLASS_NAME, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
						CW_USEDEFAULT, CW_USEDEFAULT,
						CW_USEDEFAULT, CW_USEDEFAULT,
						NULL, NULL,	hInstance, NULL);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	hAccel = LoadAccelerators(hInstance, "IDR_ACCELERATOR");

	while(GetMessage(&msg, NULL, 0, 0))
	{
		if(!TranslateAccelerator(hWnd, hAccel, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return (msg.wParam);
}

//======================================================================
// WindowProc
// メインウインドウプロシージャ
//======================================================================

LRESULT CALLBACK WindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	static HBRUSH hBkBrush;
	static UINT   uFindMsg;
	int           TabStop[1];
	char          szText[256];

	switch(msg)
	{
	case WM_CREATE:
		uFindMsg = RegisterWindowMessage(FINDMSGSTRING);

		hRichLib = LoadLibrary("RICHED32.DLL");

		if(!InitWindow(hWnd))
		{
			MessageBox(hWnd, "ウィンドウの作成に失敗しました",
					   WINDOW_TITLE, MB_OK);
			SendMessage(hWnd, WM_CLOSE, wParam, lParam);
		}

		CheckMenuItem(GetMenu(hWnd), IDM_VIEW_STATUSBAR, MF_CHECKED);
		CheckMenuItem(GetMenu(hWnd), IDM_VIEW_TOOLBAR,   MF_CHECKED);
		return(0);

	case WM_DROPFILES:
		DragDrop_GetFile(hWnd, wParam, lParam);
		return(0);

	case WM_INITMENUPOPUP:
		CheckPopMenu(wParam, lParam);
		return(0);

	case WM_NOTIFY:
		switch(((LPNMHDR)lParam)->code)
		{
		case TBN_HOTITEMCHANGE:
			LoadString(hInst, (((LPNMTBHOTITEM)lParam)->idNew),
					   szText, sizeof(szText) - 1);

			SendMessage(hStatus, SB_SETTEXT, 0|0, (LPARAM)szText);
			return(0);

		case TCN_SELCHANGE:
			GetTabItemInfo(TabCtrl_GetCurSel(hTabCtrl),
						   TCIF_TEXT | TCIF_PARAM, &tcIINow);

			ShowEdit(hWnd, TabCtrl_GetCurSel(hTabCtrl));
			return(0);
		}
		return(0);

	case WM_SIZE:
		SetWindowSize(hWnd);
		SendMessage(hTool,   WM_SIZE, wParam, lParam);
		SendMessage(hStatus, WM_SIZE, wParam, lParam);
		return(0);

	case WM_SETFOCUS:
		SetFocus(tcIINow.hEdit);
		return(0);

	case WM_CTLCOLOREDIT:
		if(hBkBrush)
			DeleteObject(hBkBrush);
		hBkBrush = CreateSolidBrush(RGB(255, 255, 255));
		return((LONG)hBkBrush);

	case WM_CLOSE:
		if(DeleteAllEditBox(hWnd))
		{
			SetOptionIni(hWnd);
			DeleteObject(hFont);
			DestroyWindow(hWnd);
		}
		return(0);

	case WM_DESTROY:
		DeleteObject(hBkBrush);
		FreeLibrary(hRichLib);
		PostQuitMessage(0);
		return(0);

	case WM_COMMAND:
		switch(wParam)
		{
		// 新規作成
		case IDM_FILE_NEW:
			CreateEditBox(hWnd);
			SetWindowSize(hWnd);
			return(0);

		// 開く
		case IDM_FILE_OPEN:
			if(CheckEditChange(hWnd, TabCtrl_GetCurSel(hTabCtrl)))
				if(_GetOpenFileName(hWnd))
					OpenFileShowEdit(hWnd);
			return(0);

		// 名前をつけて保存
		case IDM_FILE_SAVEAS:
			if(!_GetSaveFileName(hWnd))
				return(0);

		// 上書き保存
		case IDM_FILE_SAVE:
			if(wParam == IDM_FILE_SAVE && tcIINow.szOpenPath[0] == '\0')
				if(!_GetSaveFileName(hWnd))
					return(0);

			SaveFile(hWnd);
			return(0);

		// 閉じる
		case IDM_FILE_CLOSE:
			if(CheckEditChange(hWnd, TabCtrl_GetCurSel(hTabCtrl)))
			{
				DeleteEditBox(hWnd, TabCtrl_GetCurSel(hTabCtrl));

				if(TabCtrl_GetItemCount(hTabCtrl) == 0)
					SendMessage(hWnd, WM_COMMAND, IDM_FILE_NEW, 0);
			}
			return(0);

		// すべて閉じる
		case IDM_FILE_ALLCLOSE:
			if(DeleteAllEditBox(hWnd))
			{
				iFileCount = 1;
				SendMessage(hWnd, WM_COMMAND, IDM_FILE_NEW, 0);
			}
			return(0);

		// 検索
		case IDM_FIND:
			if(!hFind)
				hFind = GetFindText(hWnd);
			return(0);

		// 次を検索
		case IDM_FIND_NEXT:
			if(!SetFindNext(hWnd))
				GetFindText(hWnd);
			return(0);

		// 指定位置に移動
		case IDM_MOVEPLACE:
			DialogBox(hInst, "IDD_MOVEPLACE", hWnd, (DLGPROC)MovePlaceProc);
			return(0);

		// 常に手前に表示
		case IDM_VIEW_TOPMOST:
			if(GetMenuState(GetMenu(hWnd), IDM_VIEW_TOPMOST, 0) == MF_CHECKED)
			{
				CheckMenuItem(GetMenu(hWnd), IDM_VIEW_TOPMOST, MF_UNCHECKED);
				SetWindowPos(hWnd, HWND_NOTOPMOST,
							 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
			}
			else
			{
				CheckMenuItem(GetMenu(hWnd), IDM_VIEW_TOPMOST, MF_CHECKED);
				SetWindowPos(hWnd, HWND_TOPMOST,
							 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
			}
			return(0);

			// テキスト情報
		case IDM_VIEW_TEXTINFO:
			DialogBox(hInst, "IDD_TEXTINFO", hWnd, (DLGPROC)TextInfoProc);
			return(0);

		// オプション
		case IDM_VIEW_OPTION:
			if(DialogBox(hInst, "IDD_OPTION", hWnd, (DLGPROC)OptionProc) == IDOK)
			{
				TabStop[0] = TabSize*4;
				SendMessage(tcIINow.hEdit, EM_SETTABSTOPS, (WPARAM)1, (int)TabStop);
				SendMessage(hWnd, WM_SIZE, 0, 0);
			}
			return(0);

		// フォント
		case IDM_VIEW_FONT:
			GetFontInfo(hWnd);
			return(0);

		// ツールバー表示・非表示
		case IDM_VIEW_TOOLBAR:
			ShowWindow(hTool, IsWindowVisible(hTool) ? SW_HIDE : SW_SHOW);

			CheckMenuItem(GetMenu(hWnd), IDM_VIEW_TOOLBAR,
				IsWindowVisible(hTool) ? MF_CHECKED : MF_UNCHECKED);

			SendMessage(hWnd, WM_SIZE, wParam, lParam);
			return(0);

		// ステータスバー表示・非表示
		case IDM_VIEW_STATUSBAR:
			ShowWindow(hStatus, IsWindowVisible(hStatus) ? SW_HIDE : SW_SHOW);

			CheckMenuItem(GetMenu(hWnd), IDM_VIEW_STATUSBAR,
				IsWindowVisible(hStatus) ? MF_CHECKED : MF_UNCHECKED);

			SendMessage(hWnd, WM_SIZE, wParam, lParam);
			return(0);

		// タブの変更
		case IDM_TABMOVE:
			ShowEdit(hWnd, (TabCtrl_GetCurSel(hTabCtrl) + 1) %
										TabCtrl_GetItemCount(hTabCtrl));
			return(0);

		// 元に戻す
		case IDM_EDIT_UNDO:
			SendMessage(tcIINow.hEdit, WM_UNDO, 0, 0);
			return(0);

		// 切り取る
		case IDM_EDIT_CUT:
			SendMessage(tcIINow.hEdit, WM_CUT, 0, 0);
			return(0);

		// コピー
		case IDM_EDIT_COPY:
			SendMessage(tcIINow.hEdit, WM_COPY, 0, 0);
			return(0);

		// 貼り付け
		case IDM_EDIT_PASTE:
			SendMessage(tcIINow.hEdit, WM_PASTE, 0, 0);
			return(0);

		// 削除
		case IDM_EDIT_DEL:
			SendMessage(tcIINow.hEdit, WM_CLEAR, 0, 0);
			return(0);

		// すべて選択
		case IDM_EDIT_ALLSELECT:
			SendMessage(tcIINow.hEdit, EM_SETSEL, 0, -1);
			return(0);

		// 終了
		case IDM_APP_END:
			SendMessage(hWnd, WM_CLOSE, 0, 0);
			return(0);

		// バージョン情報
		case IDM_APP_ABOUT:
			MessageBox(hWnd, "TabEdit Version 1.00\n\n"
							 "Copyright all right reserve:Sand",
					   "バージョン情報", MB_ICONINFORMATION);
			return(0);
		}
		break;

	default:
		if(msg == uFindMsg)
		{
			FindEditWord(hWnd, lParam);
			SendMessage(hFind, WM_CLOSE, 0, 0);
			break;
		}
		break;
	}

	return(DefWindowProc(hWnd, msg, wParam, lParam));
}

//======================================================================
// OptionProc
// 設定ダイアログプロシージャ
//======================================================================

LRESULT CALLBACK OptionProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch(msg)
	{
	case WM_INITDIALOG:
		SetWindowCenter(hDlg);

		SetDlgItemInt(hDlg, IDC_TABSIZE, TabSize, FALSE);

		SendDlgItemMessage(hDlg, IDC_VIEW_TOOLBAR,   BM_SETCHECK,
			IsWindowVisible(hTool)   ? BST_CHECKED : BST_UNCHECKED, 0);

		SendDlgItemMessage(hDlg, IDC_VIEW_STATUSBAR, BM_SETCHECK,
			IsWindowVisible(hStatus) ? BST_CHECKED : BST_UNCHECKED, 0);

		break;

	case WM_COMMAND:
		switch(wParam)
		{
		case IDOK:
			ShowWindow(hTool,
				(IsDlgButtonChecked(hDlg, IDC_VIEW_TOOLBAR) == BST_CHECKED) ?
					SW_SHOW : SW_HIDE);

			ShowWindow(hStatus,
				(IsDlgButtonChecked(hDlg, IDC_VIEW_STATUSBAR) == BST_CHECKED) ?
					SW_SHOW : SW_HIDE);

			TabSize = GetDlgItemInt(hDlg, IDC_TABSIZE, NULL, FALSE);
			EndDialog(hDlg, IDOK);
			break;
		
		case IDCANCEL:
			EndDialog(hDlg, IDCANCEL);
			break;
		}
		break;
	}

	return(FALSE);
}

//======================================================================
// TextInfoProc
// 設定ダイアログプロシージャ
//======================================================================

LRESULT CALLBACK TextInfoProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
	int  iTextLength;
	char szText[256], *szNoInfo = "情報無し";

	switch(msg)
	{
	case WM_INITDIALOG:
		if(tcIINow.szOpenPath[0] == '\0')
		{
			SetWindowText(GetDlgItem(hDlg, IDC_FILEPATH),       szNoInfo);
			SetWindowText(GetDlgItem(hDlg, IDC_FILECREATEDATE), szNoInfo);
			SetWindowText(GetDlgItem(hDlg, IDC_FILEUPDATE),     szNoInfo);
			SetWindowText(GetDlgItem(hDlg, IDC_FILEACCESSDATE), szNoInfo);
		}

		iTextLength = GetWindowTextLength(tcIINow.hEdit);

		SetWindowText(GetDlgItem(hDlg, IDC_FILENAME), tcIINow.szFileName);

		SetWindowText(GetDlgItem(hDlg, IDC_FILEPATH), tcIINow.szOpenPath);

		wsprintf(szText, "%d Byte / %d.%d KByte",
			iTextLength, iTextLength / 1024, iTextLength * 1000 / 1024);
		SetWindowText(GetDlgItem(hDlg, IDC_FILESIZE), szText);

		wsprintf(szText, "%d 文字", iTextLength);
		SetWindowText(GetDlgItem(hDlg, IDC_FILELENGTH), szText);

		wsprintf(szText, "%d 行", (iTextLength) ?
				 SendMessage(tcIINow.hEdit, EM_GETLINECOUNT, 0, 0) : 0);
		SetWindowText(GetDlgItem(hDlg, IDC_FILELINECOUNT), szText);

		wsprintf(szText, "%d年%d月%d日 %d:%d:%d",
			tcIINow.stCreation.wYear,   tcIINow.stCreation.wMonth,
			tcIINow.stCreation.wDay,    tcIINow.stCreation.wHour+9,
			tcIINow.stCreation.wMinute, tcIINow.stCreation.wSecond);
		SetWindowText(GetDlgItem(hDlg, IDC_FILECREATEDATE), szText);

		wsprintf(szText, "%d年%d月%d日 %d:%d:%d",
			tcIINow.stLastWrite.wYear,   tcIINow.stLastWrite.wMonth,
			tcIINow.stLastWrite.wDay,    tcIINow.stLastWrite.wHour+9,
			tcIINow.stLastWrite.wMinute, tcIINow.stLastWrite.wSecond);
		SetWindowText(GetDlgItem(hDlg, IDC_FILEUPDATE), szText);

		wsprintf(szText, "%d年%d月%d日",
			tcIINow.stLastAccess.wYear,  tcIINow.stLastAccess.wMonth,
			tcIINow.stLastAccess.wDay+1);
		SetWindowText(GetDlgItem(hDlg, IDC_FILEACCESSDATE), szText);
		break;

	case WM_COMMAND:
		switch(wParam)
		{
		case IDOK:
			EndDialog(hDlg, IDOK);
			break;
		
		case IDCANCEL:
			EndDialog(hDlg, IDCANCEL);
			break;
		}
		break;
	}

	return(FALSE);
}

//======================================================================
// MovePlaceProc
// 指定場所に移動ダイアログのプロシージャ
//======================================================================

LRESULT CALLBACK MovePlaceProc(HWND hDlg, UINT msg,
							   WPARAM wParam, LPARAM lParam)
{
	static int iSumLine;
	int        iMoveLine, iLine;
	char       szText[256];

	switch(msg)
	{
	case WM_INITDIALOG:
		iSumLine = SendMessage(tcIINow.hEdit, EM_GETLINECOUNT, 0, 0);

		wsprintf(szText, "%d 行", iSumLine);
		SetWindowText(GetDlgItem(hDlg, IDC_LINECOUNT), szText);

		wsprintf(szText, "%d 文字", 0);
		SetWindowText(GetDlgItem(hDlg, IDC_ROWCOUNT), szText);
		break;

	case WM_COMMAND:
		if(LOWORD(wParam) == IDC_MOVELINE && HIWORD(wParam) == EN_UPDATE)
		{
			iMoveLine = min((UINT)iSumLine,
							GetDlgItemInt(hDlg, IDC_MOVELINE, NULL, FALSE));

			iLine = SendMessage(tcIINow.hEdit, EM_LINEINDEX, iMoveLine - 1, 0);
			wsprintf(szText, "%d 文字",
					 SendMessage(tcIINow.hEdit, EM_LINELENGTH, iLine, 0));
			SetWindowText(GetDlgItem(hDlg, IDC_ROWCOUNT), szText);
		}

		switch(wParam)
		{
		case IDOK:
			SetCaretPos(GetDlgItemInt(hDlg, IDC_MOVELINE, NULL, FALSE),
						GetDlgItemInt(hDlg, IDC_ROWCOUNT, NULL, FALSE));
			EndDialog(hDlg, IDOK);
			break;

		case IDCANCEL:
			EndDialog(hDlg, IDCANCEL);
			break;
		}
		break;
	}

	return(FALSE);
}

//======================================================================
// EditSubProc
// エディットボックスのサブクラスプロシージャ
//======================================================================

LRESULT CALLBACK EditSubProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HMENU hMenu;
	POINT pt;

	switch(msg)
	{
	case WM_RBUTTONDOWN:
		pt.x = LOWORD(lParam);
		pt.y = HIWORD(lParam);
		ClientToScreen(hWnd, &pt);

		hMenu = GetSubMenu(LoadMenu(hInst, "IDR_POPUP"), 0);
		TrackPopupMenu(hMenu, TPM_LEFTALIGN, pt.x, pt.y, 0, hWnd, NULL);

		DestroyMenu(hMenu);
		return(0);

	case WM_COMMAND:
		SendMessage(GetParent(hWnd), WM_COMMAND, wParam, lParam);
		return(0);
	}

	return(CallWindowProc(tcIINow.EditFarProc, hWnd, msg, wParam, lParam));
}

//======================================================================
// InitWindow
// ウインドウの初期化
//======================================================================

BOOL InitWindow(HWND hWnd)
{
	DragAcceptFiles(hWnd, TRUE);
	InitCommonControls();

	GetOptionIni(hWnd);

	if(!CreateToolBar(hWnd))
	{
		MessageBox(hWnd, "ツールバーの作成に失敗しました。", "ツールバー", MB_OK);
	}

	if(!CreateStatusBar(hWnd))
	{
		MessageBox(hWnd, "ステータスバーの作成に失敗しました。", "ステータスバー", MB_OK);
	}

	if(!CreateTabCtrl(hWnd))
	{
		MessageBox(hWnd, "タブコントロールの作成に失敗しました。", "タブコントロール", MB_OK);
	}

	// ファイルを新規作成する
	SendMessage(hWnd, WM_COMMAND, (WPARAM)IDM_FILE_NEW, (LPARAM)0);

	return TRUE;
}

//======================================================================
// CreateToolBar
// ツールバーを作成
//======================================================================

BOOL CreateToolBar(HWND hWnd)
{
	TOOLINFO ti;
	int id;

/*
		{0, ID_FIND,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{1, 0,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{2, 1,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
*/
	TBBUTTON tbb[] = {
		{0,0,TBSTATE_ENABLED,TBSTYLE_SEP,0,0},
		{STD_FILENEW,IDM_FILE_NEW,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{STD_FILEOPEN,IDM_FILE_OPEN,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{STD_DELETE,IDM_FILE_CLOSE,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{0,0,TBSTATE_ENABLED,TBSTYLE_SEP,0,0},
		{VIEW_PARENTFOLDER,IDM_FILE_SAVEAS,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{0,0,TBSTATE_ENABLED,TBSTYLE_SEP,0,0},
		{STD_CUT, IDM_EDIT_CUT,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{STD_COPY, IDM_EDIT_COPY,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{STD_PASTE, IDM_EDIT_PASTE,TBSTATE_ENABLED,TBSTYLE_BUTTON,0,0},
		{0,0,TBSTATE_ENABLED,TBSTYLE_SEP,0,0},
	};

	// ツールバー作成
	hTool = CreateToolbarEx(hWnd, WS_CHILD | WS_VISIBLE,
							ID_TOOLBAR,	0, HINST_COMMCTRL, 0, tbb, 11,
							0, 0, 16, 16, sizeof(TBBUTTON));

	if(!hTool)
		return(FALSE);

	SetWindowLong(hTool, GWL_STYLE,
				  GetWindowLong(hTool, GWL_STYLE) | TBSTYLE_FLAT);

	// ツールチップ作成
	hToolTip = CreateWindowEx(0, TOOLTIPS_CLASS, NULL, TTS_ALWAYSTIP,
							  CW_USEDEFAULT, CW_USEDEFAULT,
							  CW_USEDEFAULT, CW_USEDEFAULT,
							  hWnd,	NULL, hInst, NULL);

	ti.cbSize	= sizeof(TOOLINFO);
	ti.hwnd		= hTool;
	ti.hinst	= hInst;
	ti.uFlags	= TTF_SUBCLASS;
	for(id = 0; id <= 9; id++)
	{
		SendMessage(hTool, TB_GETITEMRECT, id, (LPARAM)&ti.rect);
		ti.uId		= tbb[id].idCommand;
		ti.lpszText	= (LPTSTR)tbb[id].idCommand;
		SendMessage(hToolTip, TTM_ADDTOOL, 0, (LPARAM)&ti);
	}
	SendMessage(hTool, TB_SETTOOLTIPS, (WPARAM)hToolTip, 0);
	SendMessage(hToolTip, TTM_SETTIPTEXTCOLOR, (WPARAM)RGB(255, 255, 255), 0);
	SendMessage(hToolTip, TTM_SETTIPBKCOLOR, (WPARAM)RGB(0, 0, 0), 0);

	return(TRUE);
}

//======================================================================
// CreateStatusBar
// ステータスバーを作成
//======================================================================

BOOL CreateStatusBar(HWND hWnd)
{
	hStatus = CreateStatusWindow(WS_CHILD | WS_VISIBLE |
								 CCS_BOTTOM | SBARS_SIZEGRIP,
								 NULL, hWnd, ID_STATUSBAR);
	if(!hStatus)
		return(FALSE);

	return(TRUE);
}

//======================================================================
// CreateTabCtrl
// タブコントロールを作成
//======================================================================

BOOL CreateTabCtrl(HWND hWnd)
{
	HFONT hFont;

	hTabCtrl = CreateWindowEx(0, WC_TABCONTROL, NULL,
							  WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS |
							  TCS_HOTTRACK,
							  0, 0, 0, 0,
							  hWnd, (HMENU)ID_TAB_CTRL,	hInst, NULL);
	if(!hTabCtrl)
		return(FALSE);

	TabCtrl_SetItemExtra(hTabCtrl, sizeof(TC_ITEMINFO) - sizeof(TC_ITEMHEADER));

	hFont = CreateFont(12,0,0,0, FW_NORMAL, FALSE, FALSE, 0,
					   SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS,
					   CLIP_DEFAULT_PRECIS,
					   DEFAULT_QUALITY, DEFAULT_PITCH,
					   "ＭＳ Ｐゴシック");

	SendMessage(hTabCtrl, WM_SETFONT, (WPARAM)hFont, MAKELPARAM(TRUE, 0));

	return(TRUE);
}

//======================================================================
// CreateEditBox
// エディットボックスを作成
//======================================================================

BOOL CreateEditBox(HWND hWnd)
{
	ZeroMemory(&tcIINow, sizeof(TC_ITEMINFO));

	// エディットボックス作成
	tcIINow.hEdit =
		CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT",//"RICHEDIT",
					   NULL,
					   WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
					   ES_MULTILINE | ES_NOHIDESEL |
					   ES_AUTOHSCROLL | ES_AUTOVSCROLL | ES_WANTRETURN,//ECO_AUTOHSCROLL | ECO_AUTOVSCROLL | ECO_WANTRETURN,
					   0, 0, 0, 0, hWnd, (HMENU)iFileCount, hInst, NULL);

	if(!tcIINow.hEdit)
		return(FALSE);

	//SendMessage(tcIINow.hEdit, EM_EXLIMITTEXT, 0, 0);
	SendMessage(tcIINow.hEdit, EM_LIMITTEXT, 0, 0);

	// エディットボックスをサブクラス化
	tcIINow.EditFarProc =
		(FARPROC)SetWindowLong(tcIINow.hEdit, GWL_WNDPROC, (LONG)EditSubProc);

	// タブアイテムを追加
	tcIINow.tcIH.mask = TCIF_TEXT | TCIF_PARAM;
	wsprintf(tcIINow.szFileName, "無題%d", iFileCount++);
	tcIINow.tcIH.pszText = tcIINow.szFileName;
	TabCtrl_InsertItem(hTabCtrl, TabCtrl_GetItemCount(hTabCtrl), &tcIINow);

	// フォント作成
	hFont = CreateFont(FontSize, 0, 0, 0, FALSE, FontItalic, FALSE, FALSE,
					   SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS,
					   CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
					   DEFAULT_PITCH, FontFace);

	SendMessage(tcIINow.hEdit, WM_SETFONT, (WPARAM)hFont, MAKELPARAM(TRUE, 0));

	// 新規ファイルを可視状態に
	ShowEdit(hWnd, LastTabCtrlNum());

	return(TRUE);
}

//======================================================================
// DeleteEditBox
// エディットボックス削除
//======================================================================

BOOL DeleteEditBox(HWND hWnd, int iTabCur)
{
	SetWindowLong(tcIINow.hEdit, GWL_WNDPROC, (LONG)tcIINow.EditFarProc);

	if(!DestroyWindow(tcIINow.hEdit) | !TabCtrl_DeleteItem(hTabCtrl, iTabCur))
	{
		return(FALSE);
	}

	ShowEdit(hWnd, min(iTabCur, LastTabCtrlNum()));

	return(TRUE);
}

//======================================================================
// DeleteAllEditBox
// エディットボックスをすべて削除
//======================================================================

BOOL DeleteAllEditBox(HWND hWnd)
{
	int i, cTabCtrl = TabCtrl_GetItemCount(hTabCtrl);

	for(i = 0; i < cTabCtrl; i++)
	{
		if(!CheckEditChange(hWnd, 0))
		{
			return(FALSE);
		}
		DeleteEditBox(hWnd, 0);
	}

	return(TRUE);
}

//======================================================================
// SetOptionIni
// INIファイルに書きこみ
//======================================================================

void SetOptionIni(HWND hWnd)
{
	RECT rcWindow;
	char buf[BUF_SIZE];

	// ウィンドウの位置、サイズ取得
	GetWindowRect(hWnd, &rcWindow);
	// INIファイルに書きこみ
	// WINDOW
	wsprintf(buf, "%d", rcWindow.left);
	WritePrivateProfileString("WINDOW", "left", buf, ini_path);
	wsprintf(buf, "%d", rcWindow.top);
	WritePrivateProfileString("WINDOW", "top", buf, ini_path);
	wsprintf(buf, "%d", rcWindow.right - rcWindow.left);
	WritePrivateProfileString("WINDOW", "width", buf, ini_path);
	wsprintf(buf, "%d", rcWindow.bottom - rcWindow.top);
	WritePrivateProfileString("WINDOW", "height", buf, ini_path);
	// OPTION
	WritePrivateProfileString("OPTION", "FontFace", FontFace, ini_path);
	WritePrivateProfileString("OPTION", "FontStyle", FontStyle, ini_path);
	wsprintf(buf, "%d", FontItalic);
	WritePrivateProfileString("OPTION", "FontItalic", buf, ini_path);
	wsprintf(buf, "%d", FontSize);
	WritePrivateProfileString("OPTION", "FontSize", buf, ini_path);
	wsprintf(buf, "%d", FontWeight);
	WritePrivateProfileString("OPTION", "FontWeight", buf, ini_path);
	wsprintf(buf, "%d", TabSize);
	WritePrivateProfileString("OPTION", "TabSize", buf, ini_path);
}

//======================================================================
// GetOptionIni
// INIファイルから情報取得
//======================================================================

void GetOptionIni(HWND hWnd)
{
	RECT rcMainWnd;
	int TabStop[1];
	char buf[MAX_PATH];
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];
	char fname[_MAX_FNAME];
	char ext[_MAX_EXT];

	// INIファイル名作成
	GetModuleFileName(NULL, buf, MAX_PATH-1);
	_splitpath(buf, drive, dir, fname, ext);
	_makepath(ini_path, drive, dir, fname, ".ini");

	// INIファイルから読みこみ
	// WINDOW
	rcMainWnd.left = GetPrivateProfileInt("WINDOW", "left", 0, ini_path);
	rcMainWnd.top = GetPrivateProfileInt("WINDOW", "top", 0, ini_path);
	rcMainWnd.right = GetPrivateProfileInt("WINDOW", "width", 400, ini_path);
	rcMainWnd.bottom = GetPrivateProfileInt("WINDOW", "height", 300, ini_path);
	// OPTION
	GetPrivateProfileString("OPTION", "FontFace", "ＭＳ ゴシック", FontFace, 30, ini_path);
	GetPrivateProfileString("OPTION", "FontStyle", "標準", FontStyle, 10, ini_path);
	FontItalic = GetPrivateProfileInt("OPTION", "FontItalic", 0, ini_path);
	FontSize = GetPrivateProfileInt("OPTION", "FontSize", 12, ini_path);
	FontWeight = GetPrivateProfileInt("OPTION", "FontWeight", 0, ini_path);
	TabSize = GetPrivateProfileInt("OPTION", "TabSize", 4, ini_path);

	TabStop[0] = TabSize*4;
	SendMessage(tcIINow.hEdit, EM_SETTABSTOPS, (WPARAM)1, (int)TabStop);
	SetWindowPos(hWnd, HWND_TOP, rcMainWnd.left, rcMainWnd.top, rcMainWnd.right, rcMainWnd.bottom, SWP_HIDEWINDOW);
	strcpy(lf.lfFaceName, FontFace);
	lf.lfItalic = FontItalic;
	lf.lfHeight = FontSize;
	lf.lfCharSet = SHIFTJIS_CHARSET;
}

//======================================================================
// GetFontInfo
// フォントの選択
//======================================================================

BOOL GetFontInfo(HWND hWnd)
{
	CHOOSEFONT cf;
	int cTabCtrl;
	int i;

	ZeroMemory(&cf, sizeof(CHOOSEFONT));
	cf.lStructSize	= sizeof(CHOOSEFONT);
	cf.hwndOwner	= hWnd;
	cf.lpLogFont	= &lf;
	cf.Flags		= CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;
	cf.nFontType	= SCREEN_FONTTYPE;
	cf.lpszStyle	= FontStyle;
	cf.nFontType	= SCREEN_FONTTYPE;

	if(!ChooseFont(&cf))
		return(FALSE);

	hFont = CreateFontIndirect(cf.lpLogFont);

	cTabCtrl = TabCtrl_GetItemCount(hTabCtrl);
	for(i = 0; i < cTabCtrl; i++)
	{
		SendMessage(tcIINow.hEdit, WM_SETFONT, (WPARAM)hFont, MAKELPARAM(TRUE, 0));
	}

	strcpy(FontFace, lf.lfFaceName);
	FontItalic	= lf.lfItalic;
	FontSize	= cf.iPointSize / 10;
	FontWeight	= lf.lfWeight;

	return(TRUE);
}

//======================================================================
// GetFindText
// 検索文字列取得
//======================================================================

HWND GetFindText(HWND hWnd)
{
	static FINDREPLACE fr;

	ZeroMemory(&fr, sizeof(FINDREPLACE));
	fr.lStructSize		= sizeof(FINDREPLACE);
	fr.hwndOwner		= hWnd;
	fr.Flags			= FindDown | MatchCase;
	fr.lpstrFindWhat	= szFindWhat;
	fr.wFindWhatLen		= BUF_SIZE;

	// ダイアログを表示
	return(FindText(&fr));
}

//======================================================================
// SetFindNext
// 検索ダイアログを表示せずに検索する
//======================================================================
BOOL SetFindNext(HWND hWnd)
{
	FINDREPLACE fr;

	if(*szFindWhat == '\0')
	{
		return(FALSE);
	}

	ZeroMemory(&fr, sizeof(FINDREPLACE));
	fr.lStructSize		= sizeof(FINDREPLACE);
	fr.hwndOwner		= hWnd;
	fr.Flags			= FR_FINDNEXT | FindDown | MatchCase;
	fr.lpstrFindWhat	= szFindWhat;
	fr.wFindWhatLen		= BUF_SIZE;

	FindEditWord(hWnd, (LPARAM)&fr);
	return(TRUE);
}

//======================================================================
// FindEditWord
// 文字列を検索
//======================================================================

BOOL FindEditWord(HWND hWnd, LPARAM lParam)
{
	static DWORD dwPos = 0;
	DWORD dwCurPos;
	LPFINDREPLACE lpfr;
	LPSTR lpFindPoint;
	LPSTR lpLastPoint;
	char *buf;
	int uLen;
	int FindLen;
	int one;

	lpfr = (LPFINDREPLACE)lParam;

	if(lpfr->Flags & FR_DIALOGTERM)
	{
		hFind = NULL;
		return(FALSE);
	}

	// 次を検索を行うフラグが立っていなかったら実行しない
	if((lpfr->Flags & FR_FINDNEXT) == 0)
	{
		return(FALSE);
	}

	MatchCase = lpfr->Flags & FR_MATCHCASE;
	FindDown = lpfr->Flags & FR_DOWN;

	// 検索位置
	SendMessage(tcIINow.hEdit, EM_GETSEL, (WPARAM)&dwCurPos, 0);
	if(dwCurPos == dwPos && dwPos > 0)
	{
		if(FindDown)
		{
			dwPos++;
		}
		else
		{
			dwPos--;
		}
	}
	else
	{
		dwPos = dwCurPos;
	}

	// メモリの確保
	uLen = GetWindowTextLength(tcIINow.hEdit);
	buf = (char *)LocalAlloc(LPTR, uLen);
	if(buf == NULL)
	{
		MessageBox(hWnd, "メモリの確保に失敗しました", "検索", MB_ICONEXCLAMATION);
		return(FALSE);
	}

	// エディットから文字列を取得
	GetWindowText(tcIINow.hEdit, buf, uLen + 1);
	if(FindDown)
	{
		one = 1;
		lpLastPoint = buf + strlen(buf);
	}
	else
	{
		one = -1;
		lpLastPoint = buf;
	}

	FindLen = strlen(lpfr->lpstrFindWhat);
	for(lpFindPoint = buf + dwPos; lpFindPoint != lpLastPoint; lpFindPoint += one)
	{
		if(CompareString(LOCALE_USER_DEFAULT, (MatchCase) ? 0 : NORM_IGNORECASE, lpFindPoint, FindLen, lpfr->lpstrFindWhat, FindLen) == 2)
		{
			break;
		}
		if(IsDBCSLeadByte((BYTE)*lpFindPoint))
		{
			lpFindPoint += one;
		}
	}
	if(lpFindPoint == lpLastPoint)
	{
		MessageBox(hWnd, "指定した文字列が見つかりませんでした。", "検索", MB_ICONEXCLAMATION);
	}
	else
	{
		dwPos = lpFindPoint - buf;
		SendMessage(tcIINow.hEdit, EM_SETSEL, (WPARAM)dwPos, (LPARAM)dwPos+FindLen);
		SendMessage(tcIINow.hEdit, EM_SCROLLCARET, 0, 0);
	}

	LocalFree(buf);

	return(TRUE);
}

//======================================================================
// SetWindowSize
// ウィンドウサイズ設定
//======================================================================

void SetWindowSize(HWND hWnd)
{
	TC_ITEMINFO tcII;
	RECT rcMainWnd, rcToolBar, rcStatusBar, rcTabCtrl, rcEdit;
	int cyToolBar = 0, cyStatusBar = 0;
	int iTabNum;
	int cTabCtrl;
	int iStatusParts[3];

	GetClientRect(hWnd, &rcMainWnd);

	// ツールバーの高さ獲得
	if(IsWindowVisible(hTool))
	{
		GetWindowRect(hTool, &rcToolBar);
		cyToolBar = rcToolBar.bottom - rcToolBar.top;
	}

	// ステータスバーの高さ獲得
	if(IsWindowVisible(hStatus))
	{
		GetWindowRect(hStatus, &rcStatusBar);
		cyStatusBar = rcStatusBar.bottom - rcStatusBar.top;
	}

	// タブコントロールを高さ変更
	MoveWindow(hTabCtrl,
			   0, cyToolBar,
			   rcMainWnd.right, rcMainWnd.bottom - cyToolBar - cyStatusBar,
			   TRUE);
	TabCtrl_GetItemRect(hTabCtrl, 0, &rcTabCtrl);

	// ステータスバーのパーツごとの長さ設定
	iStatusParts[0] = rcMainWnd.right - 200;
	iStatusParts[1] = iStatusParts[0] + 100;
	iStatusParts[2] = iStatusParts[1] + 100;
	SendMessage(hStatus, SB_SETPARTS, 3, (LPARAM)iStatusParts);

	// すべてのエディットコントロールの高さ変更
	cTabCtrl = TabCtrl_GetItemCount(hTabCtrl);

	rcEdit.left   = EDIT_SPACE;
	rcEdit.top    = cyToolBar + rcTabCtrl.bottom + EDIT_SPACE;
	rcEdit.right  = rcMainWnd.right - EDIT_SPACE * 2;
	rcEdit.bottom = rcMainWnd.bottom - rcEdit.top - cyStatusBar - EDIT_SPACE;

	for(iTabNum = 0; iTabNum < cTabCtrl; iTabNum++)
	{
		GetTabItemInfo(iTabNum, TCIF_PARAM, &tcII);
		MoveWindow(tcII.hEdit,
				   rcEdit.left, rcEdit.top, rcEdit.right, rcEdit.bottom,
				   TRUE);
	}
}

//======================================================================
// SetWindowCenter
// ウィンドウ位置を中央に揃える
//======================================================================

void SetWindowCenter(HWND hWnd)
{
	RECT rcMainWnd, rcTarWnd;
	int cxTarWnd, cyTarWnd;

	GetWindowRect(GetParent(hWnd), &rcMainWnd);

	GetWindowRect(hWnd, &rcTarWnd);
	cxTarWnd = rcTarWnd.right - rcTarWnd.left;
	cyTarWnd = rcTarWnd.bottom - rcTarWnd.top;

	SetWindowPos(hWnd, HWND_TOP,
				 (rcMainWnd.left + rcMainWnd.right) / 2 - cxTarWnd / 2,
				 (rcMainWnd.top + rcMainWnd.bottom) / 2 - cyTarWnd / 2,
				 cxTarWnd, cyTarWnd, SWP_SHOWWINDOW);
}

//======================================================================
// ShowEdit
// 現在編集したいエディットボックス以外は見えなくする
//======================================================================

void ShowEdit(HWND hWnd, int iTabCur)
{
	TC_ITEMINFO tcII;
	int i, cTabCtrl;

	cTabCtrl = TabCtrl_GetItemCount(hTabCtrl);

	for(i = 0; i < cTabCtrl; i++)
	{
		GetTabItemInfo(i, TCIF_PARAM, &tcII);

		if(i == iTabCur)
		{
			SetFocus(tcII.hEdit);
			SetWindowPos(tcII.hEdit, HWND_TOP, 0, 0, 0, 0,
						 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
		}
		else
			ShowWindow(tcII.hEdit, SW_HIDE);
	}

	SetTabCurSel(iTabCur);
	SetWindowTitle(hWnd);
}

//======================================================================
// CheckPopMenu
// メニューの使用可能かどうかを判断
//======================================================================

void CheckPopMenu(WPARAM wParam, LPARAM lParam)
{
	HMENU hMenu;
	int iSelect, iEnable;

	hMenu = (HMENU)wParam;

	switch(LOWORD(lParam))
	{
	case 1:
		// 切り取り、コピー、削除可能かどうか
		iSelect = SendMessage(tcIINow.hEdit, EM_GETSEL, 0, 0);

		if(HIWORD(iSelect) == LOWORD(iSelect))
			iEnable = MF_GRAYED;
		else
			iEnable = MF_ENABLED;

		EnableMenuItem(hMenu, IDM_EDIT_CUT,  iEnable);
		EnableMenuItem(hMenu, IDM_EDIT_COPY, iEnable);
		EnableMenuItem(hMenu, IDM_EDIT_DEL,  iEnable);

		// 貼り付け可能かどうか
		EnableMenuItem(hMenu, IDM_EDIT_PASTE,
			IsClipboardFormatAvailable(CF_TEXT) ? MF_ENABLED : MF_GRAYED);

		// アンドゥ可能かどうか
		EnableMenuItem(hMenu, IDM_EDIT_UNDO,
			SendMessage(tcIINow.hEdit, EM_CANUNDO, 0, 0) ?
									MF_ENABLED : MF_GRAYED);

		break;
	}
}

//======================================================================
// DragDrop_GetFile
// ドラッグ＆ドロップされたファイルを表示
//======================================================================

BOOL DragDrop_GetFile(HWND hWnd, WPARAM wParam, LPARAM lParam)
{
	int i, cDragFile;

	cDragFile = (int)DragQueryFile((HDROP)wParam, 0xFFFFFFFF, NULL, 0);

	// ドラッグされたファイルが一つだったら現在開いているファイルに表示
	if(cDragFile == 1)
	{
		if(!CheckEditChange(hWnd, TabCtrl_GetCurSel(hTabCtrl)))
		{
			return(FALSE);
		}

		GetTabItemInfo(TabCtrl_GetCurSel(hTabCtrl),
					   TCIF_TEXT | TCIF_PARAM, &tcIINow);

		DragQueryFile((HDROP)wParam, 0, tcIINow.szOpenPath, MAX_PATH - 1);
		GetFileTitle(tcIINow.szOpenPath, tcIINow.szFileName, _MAX_FNAME - 1);
		tcIINow.tcIH.pszText = tcIINow.szFileName;

		TabCtrl_SetItem(hTabCtrl, TabCtrl_GetCurSel(hTabCtrl), &tcIINow);

		OpenFileShowEdit(hWnd);
		return(TRUE);
	}

	for(i = 0; i < cDragFile; i++)
	{
		SendMessage(hWnd, WM_COMMAND, (WPARAM)IDM_FILE_NEW, (LPARAM)lParam);
		DragQueryFile((HDROP)wParam, i, tcIINow.szOpenPath, sizeof(tcIINow.szOpenPath));
		GetFileTitle(tcIINow.szOpenPath, tcIINow.szFileName, sizeof(tcIINow.szFileName));
		tcIINow.tcIH.pszText = tcIINow.szFileName;
		TabCtrl_SetItem(hTabCtrl, TabCtrl_GetCurSel(hTabCtrl), &tcIINow);
		OpenFileShowEdit(hWnd);
	}

	DragFinish((HDROP)wParam);

	return(TRUE);
}

//======================================================================
// GetTabItemInfo
// タブアイテムに登録してある情報を取得し、TC_ITEMINFO構造体にセット
//======================================================================

void GetTabItemInfo(int uTabCur, UINT uMask, TC_ITEMINFO *tcII)
{
	ZeroMemory(tcII, sizeof(TC_ITEMINFO));
	tcII->tcIH.mask = uMask;
	tcII->tcIH.pszText = tcII->szFileName;
	tcII->tcIH.cchTextMax = _MAX_FNAME;
	TabCtrl_GetItem(hTabCtrl, uTabCur, (LPARAM)tcII);
}

//======================================================================
// LastTabCtrlNum
// タブアイテムの最後は何番目かを返す
//======================================================================

int LastTabCtrlNum(void)
{
	return(TabCtrl_GetItemCount(hTabCtrl) - 1);
}

//======================================================================
// SetTabCurSel
// タブアイテムを変更する
//======================================================================

void SetTabCurSel(int iNewTabCur)
{
	TabCtrl_SetCurSel(hTabCtrl, iNewTabCur);
	GetTabItemInfo(iNewTabCur, TCIF_TEXT | TCIF_PARAM, &tcIINow);
}

//======================================================================
// GetFileTimeInfo
// ファイルの（作成・最終アクセス・最終変更）時間を取得
//======================================================================

void GetFileTimeInfo(HANDLE hFile, SYSTEMTIME *stCreation, SYSTEMTIME *stLastAccess, SYSTEMTIME *stLastWrite)
{
	FILETIME ftCreation, ftLastAccess, ftLastWrite;

	ZeroMemory(&ftCreation, sizeof(FILETIME));
	ZeroMemory(&ftLastAccess, sizeof(FILETIME));
	ZeroMemory(&ftLastWrite, sizeof(FILETIME));
	ZeroMemory(stCreation, sizeof(SYSTEMTIME));
	ZeroMemory(stLastAccess, sizeof(SYSTEMTIME));
	ZeroMemory(stLastWrite, sizeof(SYSTEMTIME));

	GetFileTime(hFile, &ftCreation, &ftLastAccess, &ftLastWrite);
	FileTimeToSystemTime(&ftCreation, stCreation);
	FileTimeToSystemTime(&ftLastAccess, stLastAccess);
	FileTimeToSystemTime(&ftLastWrite, stLastWrite);
}

//======================================================================
// SetWindowTitle
// メインウィンドウのタイトルをセット
//======================================================================

void SetWindowTitle(HWND hWnd)
{
	char szTitle[256];

	wsprintf(szTitle, "%s - [%s]", WINDOW_TITLE,
			 *tcIINow.szOpenPath ? tcIINow.szOpenPath : tcIINow.szFileName);

	SetWindowText(hWnd, szTitle);
}

//======================================================================
// CheckEditChange
// 内容が変更されているかチェック
//======================================================================

BOOL CheckEditChange(HWND hWnd, int iTabCur)
{
	TC_ITEMINFO tcII;
	const char szFormat[] = " \"%s\" の内容が変更されています。\n"
							"変更を保存しますか？";
	char szDlgMsg[256];

	GetTabItemInfo(iTabCur, TCIF_TEXT | TCIF_PARAM, &tcII);

	if(SendMessage(tcII.hEdit, EM_GETMODIFY, 0, 0) == FALSE)
		return(TRUE);

	ShowEdit(hWnd, iTabCur);
	wsprintf(szDlgMsg, szFormat, tcII.tcIH.pszText);

	switch(MessageBox(hWnd, szDlgMsg, WINDOW_TITLE,
					  MB_ICONEXCLAMATION | MB_YESNOCANCEL))
	{
	case IDYES:
		SendMessage(hWnd, WM_COMMAND, IDM_FILE_SAVE, 0);
		break;

	case IDNO:
		break;

	case IDCANCEL:
		return(FALSE);
	}

	return(TRUE);
}

