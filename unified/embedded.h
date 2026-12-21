#include <filesystem>
#include <fstream>
#include <vector>
#include <shlobj.h>
namespace embedded {
namespace fs=std::filesystem;
HANDLE pinned=INVALID_HANDLE_VALUE;
void materialize(int id,const fs::path& dest,bool executable=false){
 auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
 if(!res)throw 1;
 auto bytes=(const char*)LockResource(LoadResource(nullptr,res));DWORD length=SizeofResource(nullptr,res);
 if(!length||!bytes)throw 2;
 auto verify=[&](){
 HANDLE f=CreateFileW(dest.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 LARGE_INTEGER size;bool ok=GetFileSizeEx(f,&size)&&size.QuadPart==length;
 std::vector<char> buffer(1024*1024);
 for(DWORD i=0;ok&&i<length;){DWORD n=std::min<DWORD>(DWORD(buffer.size()),length-i),r=0;
 ok=ReadFile(f,buffer.data(),n,&r,nullptr)&&r==n&&!memcmp(bytes+i,buffer.data(),n);i+=n;}
 if(ok&&executable)pinned=f;else CloseHandle(f);return ok;};
 if(verify())return;
 auto tmp=dest.wstring()+L"."+std::to_wstring(GetCurrentProcessId())+L".part";
 HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)throw 3;
 DWORD w=0;bool ok=WriteFile(f,bytes,length,&w,nullptr)&&w==length;CloseHandle(f);
 if(!ok||!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(tmp.c_str());throw 4;}
 if(!verify())throw 5;
}
fs::path runtime(){
 wchar_t dir[MAX_PATH];if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,dir)))throw 6;
 auto root=fs::path(dir)/L"MeteorLensUnified200"/
#ifdef LITE
 L"runtime-lite-2.0.0";
#else
 L"runtime-2.0.0";
#endif
 fs::create_directories(root);materialize(4,root/L"Licenses.txt");materialize(3,root/L"ffmpeg.exe",true);return root;
}
}
