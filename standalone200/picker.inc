#include <shlguid.h>
struct MixedPicker: IFileDialogEvents,IFileDialogControlEvents{
 IFileOpenDialog* dlg;vector<P> selected;LONG refs=1;
 explicit MixedPicker(IFileOpenDialog*d):dlg(d){}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid,void**p)override{
 if(!p)return E_POINTER;*p=nullptr;
 if(riid==IID_IUnknown||riid==IID_IFileDialogEvents)*p=static_cast<IFileDialogEvents*>(this);
 else if(riid==IID_IFileDialogControlEvents)*p=static_cast<IFileDialogControlEvents*>(this);
 else return E_NOINTERFACE;AddRef();return S_OK;}
 ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs);}
 ULONG STDMETHODCALLTYPE Release()override{LONG n=InterlockedDecrement(&refs);if(!n)delete this;return n;}
 void collect(IShellItemArray*a){
 DWORD count=0;a->GetCount(&count);
 for(DWORD i=0;i<count;i++){
 IShellItem*item=nullptr;if(FAILED(a->GetItemAt(i,&item)))continue;
 PWSTR raw=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&raw))){
 P p=raw;CoTaskMemFree(raw);error_code ec;if(fs::is_directory(p,ec)||supported(p))selected.push_back(p);}
 item->Release();}}
 HRESULT STDMETHODCALLTYPE OnButtonClicked(IFileDialogCustomize*,DWORD id)override{
 if(id!=501)return S_OK;selected.clear();IShellItemArray*a=nullptr;
 IServiceProvider*sp=nullptr;IFolderView2*view=nullptr;
 if(SUCCEEDED(dlg->QueryInterface(IID_PPV_ARGS(&sp)))){
 if(SUCCEEDED(sp->QueryService(SID_SFolderView,IID_PPV_ARGS(&view)))){
 if(SUCCEEDED(view->GetSelection(FALSE,&a))&&a){collect(a);a->Release();a=nullptr;}
 view->Release();}sp->Release();}
 if(selected.empty()&&SUCCEEDED(dlg->GetSelectedItems(&a))&&a){collect(a);a->Release();}
 if(selected.empty()){MessageBoxW(GetActiveWindow(),L"请先选中照片或文件夹。按住 Ctrl 可混合多选。",L"选择照片/文件夹",MB_OK|MB_ICONINFORMATION);return S_OK;}
 return dlg->Close(S_OK);}
 HRESULT STDMETHODCALLTYPE OnFileOk(IFileDialog*)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnFolderChanging(IFileDialog*,IShellItem*)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnFolderChange(IFileDialog*)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnSelectionChange(IFileDialog*)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnShareViolation(IFileDialog*,IShellItem*,FDE_SHAREVIOLATION_RESPONSE*r)override{*r=FDESVR_DEFAULT;return S_OK;}
 HRESULT STDMETHODCALLTYPE OnTypeChange(IFileDialog*)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnOverwrite(IFileDialog*,IShellItem*,FDE_OVERWRITE_RESPONSE*r)override{*r=FDEOR_DEFAULT;return S_OK;}
 HRESULT STDMETHODCALLTYPE OnItemSelected(IFileDialogCustomize*,DWORD,DWORD)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnCheckButtonToggled(IFileDialogCustomize*,DWORD,BOOL)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnControlActivating(IFileDialogCustomize*,DWORD)override{return S_OK;}
};
bool mixedImport(){
 IFileOpenDialog*d=nullptr;if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&d))))return false;
 auto listener=new MixedPicker(d);DWORD cookie=0;
 d->SetOptions(FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR|FOS_FILEMUSTEXIST|FOS_ALLOWMULTISELECT);
 COMDLG_FILTERSPEC fspec={L"照片",L"*.jpg;*.jpeg;*.arw;*.sr2;*.srf;*.cr2;*.cr3;*.crw;*.nef;*.nrw;*.dng;*.raf;*.orf;*.rw2;*.pef;*.srw;*.rwl;*.3fr;*.iiq;*.mos;*.mrw;*.erf;*.x3f;*.raw"};
 d->SetFileTypes(1,&fspec);d->SetTitle(L"选择照片/文件夹   ·   按 Ctrl 混选后点击「导入选中项」");
 IFileDialogCustomize*c=nullptr;
 HRESULT hr=d->Advise(listener,&cookie);
 if(SUCCEEDED(hr))hr=d->QueryInterface(IID_PPV_ARGS(&c));
 if(SUCCEEDED(hr)){hr=c->AddPushButton(501,L"导入选中项");c->MakeProminent(501);c->Release();}
 if(FAILED(hr))msg(L"无法打开混选窗口，可将照片与文件夹同时拖入列表。");
 else if(SUCCEEDED(d->Show(win))&&listener->selected.empty()){
 IShellItemArray*a=nullptr;if(SUCCEEDED(d->GetResults(&a))){listener->collect(a);a->Release();}}
 if(cookie)d->Unadvise(cookie);
 auto paths=move(listener->selected);listener->Release();d->Release();
 size_t old=dirs.size();appendPhotos(paths);
 if(paths.empty())return false;
 hint=dirs.size()==old?L"没有新增照片，所选内容可能已导入或文件夹当前层没有照片。":L"新增 "+to_wstring(dirs.size()-old)+L" 项素材，共 "+to_wstring(dirs.size())+L" 个。";
 return dirs.size()>old;
}

