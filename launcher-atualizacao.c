#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
#include <string.h>

static const unsigned char html[] = {
#include "html-icones.inc"
};
static void fail(const wchar_t *message) { MessageBoxW(NULL, message, L"Teia de Ideias", MB_OK|MB_ICONERROR); }
static int existing(const wchar_t* path) { DWORD a=GetFileAttributesW(path); return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY); }
static int edge_path(wchar_t *out, int cap) {
 const wchar_t *roots[]={L"ProgramFiles(x86)",L"ProgramFiles",L"LOCALAPPDATA"};
 const wchar_t *tails[]={L"\\Microsoft\\Edge\\Application\\msedge.exe",L"\\Microsoft\\Edge\\Application\\msedge.exe",L"\\Microsoft\\Edge\\Application\\msedge.exe"};
 wchar_t root[2048];
 for(int i=0;i<3;i++){ DWORD n=GetEnvironmentVariableW(roots[i],root,2048); if(n>0 && n<2048){_snwprintf(out,cap-1,L"%ls%ls",root,tails[i]);out[cap-1]=0;if(existing(out))return 1;} }
 return 0;
}
static int url_for_file(const wchar_t *path, wchar_t *out, int cap) {
 char bytes[8192]; int n=WideCharToMultiByte(CP_UTF8,0,path,-1,bytes,sizeof bytes,NULL,NULL); if(!n)return 0;
 const wchar_t hex[]=L"0123456789ABCDEF"; int j=0; const wchar_t *prefix=L"file:///"; while(*prefix && j<cap-1)out[j++]=*prefix++;
 for(int i=0;i<n-1;i++){unsigned char c=(unsigned char)bytes[i];if(c=='\\')c='/'; int safe=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='/'||c==':'||c=='-'||c=='_'||c=='.'||c=='~'; if(j+(safe?1:3)>=cap)return 0; if(safe)out[j++]=c;else{out[j++]=L'%';out[j++]=hex[c>>4];out[j++]=hex[c&15];}} out[j]=0; return 1;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,LPWSTR cmd,int show) {
 wchar_t base[2048],dir[2200],file[2400],temp[2400],profile[2400],browser[3000],url[10000],command[16000];
 DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,2048); if(n==0||n>=2048){fail(L"Não foi possível localizar a pasta de dados do Windows.");return 1;}
 _snwprintf(dir,2199,L"%ls\\TeiaDeIdeiasPC",base);dir[2199]=0;
 if(!CreateDirectoryW(dir,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS){fail(L"Não foi possível criar a pasta de dados da Teia.");return 1;}
 _snwprintf(file,2399,L"%ls\\index.html",dir);file[2399]=0; _snwprintf(temp,2399,L"%ls\\pagina-nova.tmp",dir);temp[2399]=0; _snwprintf(profile,2399,L"%ls\\perfil",dir);profile[2399]=0;
 if(!edge_path(browser,3000)){fail(L"Esta versão precisa do Microsoft Edge instalado. Instale ou atualize o Edge e tente novamente.");return 1;}
 FILE *f=_wfopen(temp,L"wb"); if(!f){fail(L"Não foi possível preparar a página da Teia. Confira o espaço e as permissões.");return 1;}
 size_t wrote=fwrite(html,1,sizeof(html),f); int closed=fclose(f); if(wrote!=sizeof(html)||closed!=0){DeleteFileW(temp);fail(L"Não foi possível gravar a página da Teia.");return 1;}
 if(!MoveFileExW(temp,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(temp);fail(L"Não foi possível atualizar a página da Teia. Feche a Teia e tente novamente.");return 1;}
 if(!url_for_file(file,url,10000)){fail(L"O caminho da Teia é longo demais.");return 1;}
 int count=_snwprintf(command,15999,L"\"%ls\" --user-data-dir=\"%ls\" --no-first-run --disable-background-networking --app=\"%ls\"",browser,profile,url); if(count<0||count>=15999){fail(L"O caminho da Teia é longo demais.");return 1;}
 STARTUPINFOW si; PROCESS_INFORMATION pi; ZeroMemory(&si,sizeof(si));si.cb=sizeof(si);ZeroMemory(&pi,sizeof(pi));
 if(!CreateProcessW(browser,command,NULL,NULL,FALSE,0,NULL,NULL,&si,&pi)){fail(L"Não foi possível abrir o Microsoft Edge para iniciar a Teia.");return 1;}
 CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return 0;
}
