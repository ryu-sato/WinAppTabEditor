//======================================================================
//
//		File.c
//
//======================================================================

//----------------------------------------------------------------------
// Include
//----------------------------------------------------------------------

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include "Common.h"

//----------------------------------------------------------------------
// Define
//----------------------------------------------------------------------

#define WINDOW_TITLE_SAVE		"名前を付けて保存"
#define WINDOW_TITLE_OPEN		"開く"

//----------------------------------------------------------------------
// Local Function
//----------------------------------------------------------------------

static void FileHandleError(HWND, HANDLE, char *, char *);

//----------------------------------------------------------------------
// Grobal Variables
//----------------------------------------------------------------------
extern HWND hWnd;
extern HWND hTabCtrl;
extern char path[BUF_SIZE];

TC_ITEMINFO tcIINow;

//======================================================================
// GetFileNameOpen
// 開くファイル名を獲得
//======================================================================

BOOL _GetOpenFileName(HWND hWnd)
{
	OPENFILENAME ofn;

	ZeroMemory(&ofn, sizeof(OPENFILENAME));
	ofn.lStructSize		= sizeof(OPENFILENAME);
	ofn.hwndOwner		= hWnd;
	ofn.lpstrFilter		= FILE_FILTER;
	ofn.lpstrTitle		= WINDOW_TITLE_OPEN;
	ofn.lpstrFile		= tcIINow.szOpenPath;
	ofn.lpstrFileTitle	= tcIINow.szFileName;
	ofn.nMaxFile		= MAX_PATH;
	ofn.Flags			= OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
	ofn.lpstrDefExt		= "txt";

	// 開くダイアログ表示
	if(!GetOpenFileName(&ofn))
		return(FALSE);

	tcIINow.tcIH.pszText = tcIINow.szFileName;
	TabCtrl_SetItem(hTabCtrl, TabCtrl_GetCurSel(hTabCtrl), &tcIINow);

	return(TRUE);
}

//======================================================================
// GetSaveFileName
// 保存するファイル名取得
//======================================================================

BOOL _GetSaveFileName(HWND hWnd)
{
	OPENFILENAME ofn;

	ZeroMemory(&ofn, sizeof(OPENFILENAME));
	ofn.lStructSize		= sizeof(OPENFILENAME);
	ofn.hwndOwner		= hWnd;
	ofn.lpstrFilter		= FILE_FILTER;
	ofn.lpstrTitle		= WINDOW_TITLE_SAVE;
	ofn.lpstrFile		= tcIINow.szOpenPath;
	ofn.lpstrFileTitle	= tcIINow.szFileName;
	ofn.nMaxFile		= MAX_PATH;
	ofn.Flags			= OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
	ofn.lpstrDefExt		= "txt";

	// ダイアログボックスを表示
	if(!GetSaveFileName(&ofn))
		return(FALSE);

	tcIINow.tcIH.pszText = tcIINow.szFileName;
	TabCtrl_SetItem(hTabCtrl, TabCtrl_GetCurSel(hTabCtrl), &tcIINow);

	return(TRUE);
}

//======================================================================
// OpenFileShowEdit
// ファイルを開いてエディットに表示
//======================================================================

BOOL OpenFileShowEdit(HWND hWnd)
{
	HANDLE hFile;
	DWORD dwfSizeLow, dwfSizeHigh;
	DWORD dwAccBytes;
	char *buf;

	// ファイルを開く
	hFile = CreateFile(tcIINow.szOpenPath, GENERIC_READ,
					   0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == NULL) {
		FileHandleError(hWnd, hFile, buf, "ファイルを開けませんでした");
		return(FALSE);
	}

	// ファイルの（作成・最終アクセス・最終変更）時間を取得
	GetFileTimeInfo(hFile, &tcIINow.stCreation, &tcIINow.stLastAccess, &tcIINow.stLastWrite);

	// ファイルサイズ獲得
	dwfSizeLow = GetFileSize(hFile, &dwfSizeHigh);
	if(dwfSizeLow == 0xFFFFFFFF) {
		FileHandleError(hWnd, hFile, buf, "ファイルサイズの取得に失敗しました");
		return(FALSE);
	}

	// メモリの確保
	buf = (char *)LocalAlloc(LPTR, dwfSizeLow + 1);
	if(buf == NULL) {
		FileHandleError(hWnd, hFile, buf, "メモリの確保に失敗しました");
		return(FALSE);
	}

	// ファイルの読み込み
	if(ReadFile(hFile, buf, dwfSizeLow, &dwAccBytes, NULL) == FALSE) {
		FileHandleError(hWnd, hFile, buf, "ファイルの読み込みに失敗しました");
		return(FALSE);
	}

	// エディットに表示
	Edit_SetText(tcIINow.hEdit, buf);

	// 後始末
	LocalFree(buf);
	CloseHandle(hFile);

	SendMessage(tcIINow.hEdit, EM_SETMODIFY, FALSE, 0);
	TabCtrl_SetItem(hTabCtrl, TabCtrl_GetCurSel(hTabCtrl), &tcIINow);
	SetWindowTitle(hWnd);
	ShowEdit(hWnd, TabCtrl_GetCurSel(hTabCtrl));

	return(TRUE);
}

//======================================================================
// SaveFile
// ファイルを保存
//======================================================================

BOOL SaveFile(HWND hWnd)
{
	HANDLE hFile;
	DWORD dwAccBytes;
	char *buf;
	int uLen;

	// ファイルを開く
	hFile = CreateFile(tcIINow.szOpenPath, GENERIC_WRITE,
		0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == NULL) {
		FileHandleError(hWnd, hFile, buf, "ファイルを開けませんでした");
		return(FALSE);
	}

	// メモリの確保
	uLen = GetWindowTextLength(tcIINow.hEdit);
	buf = (char *)LocalAlloc(LPTR, uLen + 1);
	GetWindowText(tcIINow.hEdit, buf, uLen + 1);
	if(buf == NULL) {
		FileHandleError(hWnd, hFile, buf, "メモリの確保に失敗しました");
		return(FALSE);
	}

	// ファイルの保存
	if(WriteFile(hFile, buf, uLen, &dwAccBytes, NULL) == FALSE) {
		FileHandleError(hWnd, hFile, buf, "ファイルの保存に失敗しました");
		return(FALSE);
	}

	// 後始末
	LocalFree(buf);
	CloseHandle(hFile);

	// 変更フラグ解除
	SendMessage(tcIINow.hEdit, EM_SETMODIFY, FALSE, 0);

	SetWindowTitle(hWnd);
	ShowEdit(hWnd, TabCtrl_GetCurSel(hTabCtrl));

	return(TRUE);
}

//======================================================================
// FileHandleError
// ファイル操作に関するエラー表示
//======================================================================

void FileHandleError(HWND hWnd, HANDLE hFile, char *buf, char *szErrorMsg)
{
	if(hFile) {
		CloseHandle(hFile);
	}
	if(buf) {
		LocalFree(buf);
	}
	MessageBox(hWnd, szErrorMsg, WINDOW_TITLE, MB_ICONEXCLAMATION);
}
