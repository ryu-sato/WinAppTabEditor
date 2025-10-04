//----------------------------------------------------------------------
// Define
//----------------------------------------------------------------------

#define WND_CLASS_NAME	"Multi Editor Class Name"	//ウインドウのクラス名
#define WINDOW_TITLE	"Tab Editor"				//ウインドウのタイトル
#define EDIT_SPACE		3							//タブコントロールとエディットコントロールの間
#define BUF_SIZE		256							//バッファサイズ
#define FILE_FILTER		"テキストファイル(*.txt)\0*.txt\0すべてのファイル(*.*)\0*.*\0\0"

//----------------------------------------------------------------------
// Struct
//----------------------------------------------------------------------

typedef struct{
	TC_ITEMHEADER tcIH;
	HWND hEdit;
	char szOpenPath[BUF_SIZE];
	char szFileName[64];
	FARPROC EditFarProc;
	SYSTEMTIME stCreation;
	SYSTEMTIME stLastAccess;
	SYSTEMTIME stLastWrite;
}TC_ITEMINFO;

//----------------------------------------------------------------------
// Variables
//----------------------------------------------------------------------

extern TC_ITEMINFO tcIINow;

//----------------------------------------------------------------------
// main
//----------------------------------------------------------------------

/* Edit */
BOOL CheckEditChange(HWND, int);
void ShowEdit(HWND, int);

/* File */
void GetFileTimeInfo(HANDLE, SYSTEMTIME *, SYSTEMTIME *, SYSTEMTIME *);

/* Window */
void SetWindowTitle(HWND);

/* Tab Ctrl */
void GetTabItemInfo(int, UINT, TC_ITEMINFO *);
void SetTabItemInfo(int, TC_ITEMINFO *);

//----------------------------------------------------------------------
// File
//----------------------------------------------------------------------

BOOL OpenFileShowEdit(HWND);
BOOL SaveFile(HWND);
BOOL _GetOpenFileName(HWND);
BOOL _GetSaveFileName(HWND);
