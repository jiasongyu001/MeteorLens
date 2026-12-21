#pragma once
// Keep the first spelling and order, including for aliases of the same directory.
size_t appendFolders(vector<P>& selected,const vector<P>& incoming){
 const auto before=selected.size();
 for(auto& path:incoming){
  if(path.empty())continue;
  auto normalized=path.lexically_normal();
  if(normalized.filename().empty()&&normalized.has_relative_path())normalized=normalized.parent_path();
  bool known=any_of(selected.begin(),selected.end(),[&](const P& old){
   if(old==normalized)return true;
   error_code ec;
   return fs::equivalent(old,normalized,ec)&&!ec;
  });
  if(!known)selected.push_back(normalized);
 }
 return selected.size()-before;
}
