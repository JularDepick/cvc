//环境变量操作工具函数

//设置用户级环境变量(持久化,写入注册表)
bool setUserEnvVar(const string& name,const string& value) {
	HKEY hkey;
	long code=RegOpenKeyExA(HKEY_CURRENT_USER,"Environment",0,KEY_SET_VALUE,&hkey);
	if(code) return 1;
	code=RegSetValueExA(hkey,name.c_str(),0,REG_SZ,(const BYTE*)value.c_str(),value.size()+1);
	RegCloseKey(hkey);
	return (code!=0);
}

//获取用户级环境变量
string getUserEnvVar(const string& name) {
	HKEY hkey;
	long code=RegOpenKeyExA(HKEY_CURRENT_USER,"Environment",0,KEY_QUERY_VALUE,&hkey);
	if(code) return "";
	char buffer[4096];
	DWORD size=sizeof(buffer);
	DWORD type=0;
	code=RegQueryValueExA(hkey,name.c_str(),NULL,&type,(BYTE*)buffer,&size);
	RegCloseKey(hkey);
	if(code) return "";
	return string(buffer);
}

//获取用户PATH环境变量
string getUserPath() {
	return getUserEnvVar("Path");
}

//设置用户PATH环境变量
bool setUserPath(const string& newPath) {
	bool result=setUserEnvVar("Path",newPath);
	if(!result) {
		SendMessageTimeoutA(HWND_BROADCAST,WM_SETTINGCHANGE,0,(LPARAM)"Environment",SMTO_ABORTIFHUNG,5000,NULL);
	}
	return result;
}

//规范化路径(统一反斜杠,去除末尾分隔符,转小写)
string normPath(const string& path) {
	string result=path;
	for(auto& c:result) {
		if(c=='/') c='\\';
	}
	while(!result.empty() && result.back()=='\\') result.pop_back();
	transform(result.begin(),result.end(),result.begin(),::tolower);
	return result;
}

//从PATH中移除指定路径列表,返回清理后的PATH
string removeFromPath(const string& pathVar,const vector<string>& toRemove) {
	string result="";
	stringstream ss(pathVar);
	string segment;
	while(getline(ss,segment,';')) {
		if(segment.empty()) continue;
		bool shouldRemove=false;
		string normSeg=normPath(segment);
		for(const auto& r:toRemove) {
			if(normSeg==normPath(r)) {
				shouldRemove=true;
				break;
			}
		}
		if(!shouldRemove) {
			if(!result.empty()) result+=";";
			result+=segment;
		}
	}
	return result;
}

//向PATH开头添加路径(不重复)
string prependToPath(const string& pathVar,const vector<string>& newPaths) {
	//先从现有PATH中移除要添加的路径(避免重复)
	string cleaned=removeFromPath(pathVar,newPaths);
	string result="";
	for(const auto& p:newPaths) {
		if(!result.empty()) result+=";";
		result+=p;
	}
	if(!cleaned.empty()) {
		if(!result.empty()) result+=";";
		result+=cleaned;
	}
	return result;
}
