#define UNICODE
#define COBJMACROS
#include <windows.h>
#include <shlobj.h>
#include <restartmanager.h>
#include <stdint.h>
#include <wchar.h>
#include <stdio.h>

uint64_t dd_space(uint32_t letter,uint32_t mode){
 wchar_t root[]={letter,':','\\',0};
 if(letter<65||letter>90||!(GetLogicalDrives()&(1u<<(letter-65))))return 0;
 UINT type=GetDriveTypeW(root);
 if(type!=DRIVE_FIXED&&type!=DRIVE_REMOVABLE)return 0;
 ULARGE_INTEGER free,total;
 if(!GetDiskFreeSpaceExW(root,NULL,&total,&free))return 0;
 return mode?free.QuadPart:total.QuadPart;
}
static size_t utf8(const wchar_t *s,char *out,size_t cap){
 int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s,-1,out,(int)cap,NULL,NULL);
 return n>0?n-1:0;
}
size_t dd_pick(uint32_t kind,char *out,size_t cap){
 wchar_t path[MAX_PATH]={0};
 if(kind==1||kind==2||kind==3){
  const wchar_t *key=kind==1?L"ProgramFiles":kind==2?L"ProgramFiles(x86)":L"USERPROFILE";
  DWORD n=GetEnvironmentVariableW(key,path,MAX_PATH);
  if(!n||n>=MAX_PATH)return 0;
 }else{
  BROWSEINFOW b={0};b.hwndOwner=GetActiveWindow(); b.lpszTitle=L"Choose a folder to scan";
  b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
  PIDLIST_ABSOLUTE pid=SHBrowseForFolderW(&b);
  if(!pid)return 0;
  BOOL ok=SHGetPathFromIDListW(pid,path);CoTaskMemFree(pid);if(!ok)return 0;
 }
 return utf8(path,out,cap);
}
static BOOL convert(const char *s,size_t len,wchar_t *p){
 if(!len||len>4096||memchr(s,0,len))return FALSE;
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,(int)len,p,MAX_PATH-2);
 if(n<=0)return FALSE;
 p[n]=p[n+1]=0;
 return TRUE;
}
static BOOL within(const wchar_t *p,const wchar_t *dir){
 size_t n=wcslen(dir);return n&&!_wcsnicmp(p,dir,n)&&(!p[n]||p[n]=='\\');
}
static BOOL safe(const wchar_t *p, uint64_t size,BOOL folder){
 wchar_t full[MAX_PATH],root[]={p[0],':','\\',0},self[MAX_PATH]={0},home[MAX_PATH]={0};
 if(!iswalpha(p[0])||p[1]!=':'||p[2]!='\\'||!wcschr(p+3,'\\')||wcspbrk(p+3,L":/*?\"<>|")||GetDriveTypeW(root)!=DRIVE_FIXED)return FALSE;
 DWORD len=GetFullPathNameW(p,MAX_PATH,full,NULL);
 if(!len||len>=MAX_PATH||wcscmp(p,full))return FALSE;
 const wchar_t *deny[]={L"Windows",L"Program Files",L"Program Files (x86)",L"ProgramData",L"WindowsApps",L"Recovery",L"$Recycle.Bin",L"System Volume Information",L"Boot",L"PerfLogs",L"Config.Msi",NULL};
 for(int i=0;deny[i];i++)if(within(p+3,deny[i]))return FALSE;
 DWORD hn=GetEnvironmentVariableW(L"USERPROFILE",home,MAX_PATH),sn=GetModuleFileNameW(NULL,self,MAX_PATH);
 if(!hn||hn>=MAX_PATH||!sn||sn>=MAX_PATH)return FALSE;
 if(within(self,p)||within(home,p))return FALSE;
 if(within(p+3,L"Users")&&!within(p,home))return FALSE;
 if(within(p,home)){
  const wchar_t *rel=p+wcslen(home)+1;
  if(within(rel,L"AppData")||!wcschr(rel,'\\')&&folder)return FALSE;
 }
 for(size_t i=3;i<=len;i++)if(!full[i]||full[i]=='\\'){
  if(full[i-1]=='.'||full[i-1]==' ')return FALSE;
  full[i]=0;DWORD a=GetFileAttributesW(full);full[i]='\\';
  if(a&(FILE_ATTRIBUTE_SYSTEM|FILE_ATTRIBUTE_REPARSE_POINT))return FALSE;
 }
 WIN32_FILE_ATTRIBUTE_DATA info;
 if(!GetFileAttributesExW(p,GetFileExInfoStandard,&info))return FALSE;
 if(folder)return !!(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY);
 return !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&(((uint64_t)info.nFileSizeHigh<<32)|info.nFileSizeLow)==size;
}
static void locks(HWND w,wchar_t *p){
 DWORD h,reason=0;WCHAR key[CCH_RM_SESSION_KEY+1]={0};
 const WCHAR *files[]={p};WCHAR text[4096]=L"No lock reported. Check permissions or try again after restarting Windows.";
 if(!RmStartSession(&h,0,key)){
  UINT n=32,needed=0;RM_PROCESS_INFO info[32];
  if(!RmRegisterResources(h,1,files,0,NULL,0,NULL)&&!RmGetList(h,&needed,&n,info,&reason)&&n){
   wcscpy_s(text,4096,L"Save your work and close these apps before retrying:\n");
   for(UINT i=0;i<n&&i<12;i++){
    WCHAR row[300];swprintf_s(row,300,L"\n%s   PID %lu",info[i].strAppName,info[i].Process.dwProcessId);wcscat_s(text,4096,row);
   }
  }
  RmEndSession(h);
 }
 MessageBoxW(w,text,L"File locks",MB_OK);
}
uint32_t dd_action(uint32_t op,const char *s,size_t len,uint64_t size,uint32_t folder){
 HWND w=GetActiveWindow();
 if(op<3){
  ShellExecuteW(w,L"open",op==0?L"ms-settings:appsfeatures":op==1?L"shell:RecycleBinFolder":L"ms-settings:storagesense",NULL,NULL,SW_SHOW);return 0;
 }
 wchar_t p[MAX_PATH+1]={0};
 if(!convert(s,len,p))return 2;
 if(op==3){
  PIDLIST_ABSOLUTE id=ILCreateFromPathW(p);
  if(id){SHOpenFolderAndSelectItems(id,0,NULL,0);ILFree(id);}return 0;
 }
 if(op==4){locks(w,p);return 0;}
 if(op!=5||!safe(p,size,folder))return 2;
 wchar_t msg[600];swprintf_s(msg,600,L"Move %s to the Recycle Bin?\n\n%s\n\nCancel if Windows offers permanent deletion.",folder?L"this folder and all its contents":L"this file",p);
 if(MessageBoxW(w,msg,L"Disk Deflator",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return 0;
 if(!safe(p,size,folder))return 2;
 SHFILEOPSTRUCTW f={0};f.hwnd=w;f.wFunc=FO_DELETE;f.pFrom=p;f.fFlags=FOF_ALLOWUNDO;
 int result=SHFileOperationW(&f);
 if(result&&!folder)locks(w,p);
 return result||f.fAnyOperationsAborted?3:1;
}



// Single UI-thread subscription. Never wait for a change in the event loop.
static HANDLE wd=INVALID_HANDLE_VALUE;
static OVERLAPPED ov;
static DWORD events[16384],cursor,limit;
static int pending;
static void unwatch(void){
 if(wd!=INVALID_HANDLE_VALUE){
  if(pending){DWORD ignored;CancelIoEx(wd,&ov);GetOverlappedResult(wd,&ov,&ignored,TRUE);}
  CloseHandle(wd);wd=INVALID_HANDLE_VALUE;
 }
 if(ov.hEvent)CloseHandle(ov.hEvent);
 ZeroMemory(&ov,sizeof ov);pending=cursor=limit=0;
}
static int arm(void){
 ResetEvent(ov.hEvent);
 pending=ReadDirectoryChangesW(wd,events,sizeof events,TRUE,
  FILE_NOTIFY_CHANGE_FILE_NAME|FILE_NOTIFY_CHANGE_DIR_NAME|FILE_NOTIFY_CHANGE_SIZE|FILE_NOTIFY_CHANGE_LAST_WRITE,
  NULL,&ov,NULL);
 return pending;
}
uint32_t dd_watch(const char *s,size_t len){
 unwatch();
 wchar_t p[MAX_PATH+1];
 if(!convert(s,len,p))return 0;
 wd=CreateFileW(p,FILE_LIST_DIRECTORY,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,
  OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OVERLAPPED,NULL);
 if(wd==INVALID_HANDLE_VALUE)return 0;
 ov.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);
 if(!ov.hEvent||!arm()){unwatch();return 0;}
 return 1;
}
uint64_t dd_change(char *out,size_t cap){
 if(wd==INVALID_HANDLE_VALUE)return 0;
 if(cursor>=limit){
  DWORD n=0;
  if(!GetOverlappedResult(wd,&ov,&n,FALSE)){
   if(GetLastError()==ERROR_IO_INCOMPLETE)return 0;
   unwatch();return cap;
  }
  pending=0;cursor=0;limit=n;
  if(!n){unwatch();return cap;}
 }
 FILE_NOTIFY_INFORMATION *e=(void*)((BYTE*)events+cursor);
 out[0]=(char)e->Action;
 int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,e->FileName,e->FileNameLength/2,out+1,(int)cap-1,NULL,NULL);
 cursor=e->NextEntryOffset?cursor+e->NextEntryOffset:limit;
 if(n<=0||(size_t)n>=cap||(cursor>=limit&&!arm())){unwatch();return cap;}
 return n+1;
}
// Reserved high values indicate directory, missing, or unavailable metadata.
uint64_t dd_info(const char *s,size_t len){
 wchar_t p[MAX_PATH+1];WIN32_FILE_ATTRIBUTE_DATA d;
 if(!convert(s,len,p))return UINT64_MAX;
 if(!GetFileAttributesExW(p,GetFileExInfoStandard,&d)){
  DWORD err=GetLastError();
  return err==ERROR_FILE_NOT_FOUND||err==ERROR_PATH_NOT_FOUND?UINT64_MAX-1:UINT64_MAX;
 }
 if(d.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)return UINT64_MAX-1;
 if(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)return UINT64_MAX-2;
 return ((uint64_t)d.nFileSizeHigh<<32)|d.nFileSizeLow;
}

uint64_t dd_modified(const char *path, size_t length) {
    wchar_t wide[32768];
    if (!length || length > 32760) return 0;
    memcpy(wide, L"\\\\?\\", 4 * sizeof(wchar_t));
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, (int)length, wide+4, 32763);
    if (n <= 0) return 0;
    wide[n+4] = 0;
    WIN32_FILE_ATTRIBUTE_DATA data;
    SYSTEMTIME utc, local;
    if (!GetFileAttributesExW(wide, GetFileExInfoStandard, &data) ||
        !FileTimeToSystemTime(&data.ftLastWriteTime, &utc) ||
        !SystemTimeToTzSpecificLocalTime(NULL, &utc, &local)) return 0;
    return (((((uint64_t)local.wYear * 100 + local.wMonth) * 100 + local.wDay) * 100
             + local.wHour) * 100 + local.wMinute);
}

uint32_t dd_copy_path(const char *text, size_t length) {
    if (!length || length > 32760) return 0;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, (int)length, NULL, 0);
    if (!n) return 0;
    HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, (n + 1) * sizeof(wchar_t));
    if (!data) return 0;
    wchar_t *buffer = GlobalLock(data);
    if (!buffer) { GlobalFree(data); return 0; }
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, (int)length, buffer, n);
    buffer[n] = 0;
    GlobalUnlock(data);
    if (!OpenClipboard(GetActiveWindow())) { GlobalFree(data); return 0; }
    BOOL copied = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, data);
    CloseClipboard();
    if (!copied) GlobalFree(data);
    return copied;
}

uint32_t dd_item_menu(uint32_t flags) {
    HWND window = GetActiveWindow();
    if (!window) return 0;
    HMENU menu = CreatePopupMenu();
    if (!menu) return 0;
    if (flags & 1) AppendMenuW(menu, MF_STRING, 1, L"Open folder");
    AppendMenuW(menu, MF_STRING, 2, L"Show in Explorer");
    AppendMenuW(menu, MF_STRING, 3, L"Copy path");
    if (!(flags & 1)) AppendMenuW(menu, MF_STRING, 4, L"Check locks");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | ((flags & 2) ? MF_ENABLED : MF_GRAYED), 5, L"Move to Recycle Bin...");
    POINT point;
    UINT action = 0;
    if (GetCursorPos(&point)) {
        action = TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
            point.x, point.y, window, NULL);
    }
    DestroyMenu(menu);
    return action;
}

#include <stdlib.h>

static BOOL validate_recycle_batch(wchar_t *paths, const uint64_t *metadata, size_t count) {
    wchar_t *item = paths;
    for (size_t i = 0; i < count; ++i) {
        if (!safe(item, metadata[i*2], metadata[i*2+1] != 0)) return FALSE;
        item += wcslen(item) + 1;
    }
    return TRUE;
}

uint32_t dd_recycle_batch(const char *paths, size_t length, const uint64_t *metadata, size_t fields) {
    if (!fields || fields % 2 || fields > 20000 || length > 4000000) return 2;
    size_t count = fields / 2;
    wchar_t *items = calloc(count * MAX_PATH + 1, sizeof(wchar_t));
    if (!items) return 2;
    uint32_t result = 2;
    wchar_t *item = items;
    size_t start = 0;
    for (size_t i = 0; i < count; ++i) {
        if (start >= length) goto done;
        const char *end = memchr(paths+start, '\n', length-start);
        if (!end || !convert(paths+start, (size_t)(end-paths-start), item)) goto done;
        item += wcslen(item) + 1;
        start = (size_t)(end-paths) + 1;
    }
    if (start != length || !validate_recycle_batch(items, metadata, count)) goto done;

    HWND window = GetActiveWindow();
    wchar_t message[280];
    swprintf_s(message, 280, L"Move %zu selected items to the Recycle Bin?\n\n"
        L"Selected folders include all their contents. Cancel if Windows offers permanent deletion.", count);
    if (MessageBoxW(window, message, L"Disk Deflator", MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES) {
        result = 0;
        goto done;
    }
    if (!validate_recycle_batch(items, metadata, count)) goto done;
    SHFILEOPSTRUCTW request = {0};
    request.hwnd = window;
    request.wFunc = FO_DELETE;
    request.pFrom = items;
    request.fFlags = FOF_ALLOWUNDO;
    result = SHFileOperationW(&request) || request.fAnyOperationsAborted ? 3 : 1;
done:
    free(items);
    return result;
}

size_t dd_brand_image(unsigned char *out, size_t capacity) {
    HMODULE module = GetModuleHandleW(NULL);
    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (!resource) return 0;
    DWORD size = SizeofResource(module, resource);
    if (size != 48 * 48 * 4 || size > capacity) return 0;
    const void *pixels = LockResource(LoadResource(module, resource));
    if (!pixels) return 0;
    memcpy(out, pixels, size);
    return size;
}
