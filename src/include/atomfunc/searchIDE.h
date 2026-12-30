//搜索系统中已安装的IDE/编译器
//返回JSON格式的搜索结果

//规范化路径(统一使用反斜杠,转小写)
string normalizePath(const string& path) {
	string result=path;
	//替换正斜杠为反斜杠
	for(auto& c:result) {
		if(c=='/') c='\\';
	}
	//去除末尾反斜杠
	while(!result.empty() && result.back()=='\\') {
		result.pop_back();
	}
	//转小写
	transform(result.begin(),result.end(),result.begin(),::tolower);
	return result;
}

//检查路径是否在结果中已存在
bool pathExistsInResult(const json& arr,const string& path) {
	string norm=normalizePath(path);
	for(const auto& entry:arr) {
		if(normalizePath(entry["path"].get<string>())==norm) {
			return true;
		}
	}
	return false;
}

//检查版本字符串是否是错误信息
bool isVersionError(const string& ver) {
	string lower=ver;
	transform(lower.begin(),lower.end(),lower.begin(),::tolower);
	if(lower.find("error")!=string::npos) return true;
	if(lower.find("could not")!=string::npos) return true;
	if(lower.find("failed")!=string::npos) return true;
	if(lower.find("not found")!=string::npos) return true;
	if(lower.find("unable")!=string::npos) return true;
	if(lower.find("exception")!=string::npos) return true;
	return false;
}

//过滤掉不应被识别为独立安装的路径
bool shouldSkipPath(const string& dir) {
	string lower=dir;
	transform(lower.begin(),lower.end(),lower.begin(),::tolower);
	//跳过Git自带的工具目录
	if(lower.find("git\\usr\\bin")!=string::npos) return true;
	if(lower.find("git\\mingw")!=string::npos) return true;
	//跳过Windows系统目录
	if(lower.find("\\system32")!=string::npos) return true;
	if(lower.find("\\syswow64")!=string::npos) return true;
	return false;
}

json searchIDE() {
	json result=json::object();

	//搜索PATH环境变量中的可执行文件
	string pathEnv=getenv("PATH")? getenv("PATH"):"";
	vector<string> pathDirs;
	{
		stringstream ss(pathEnv);
		string dir;
		while(getline(ss,dir,';')) {
			if(!dir.empty()) {
				pathDirs.push_back(dir);
			}
		}
	}

	//已知的语言可执行文件映射
	struct LangExe {
		string lang;
		string exe;
		string verArg;
	};
	vector<LangExe> knownLangs={
		{"python","python.exe","--version"},
		{"python","python3.exe","--version"},
		{"cpp","g++.exe","--version"},
		{"cpp","gcc.exe","--version"},
		{"cpp","cl.exe",""},
		{"java","java.exe","-version"},
		{"node","node.exe","--version"},
		{"go","go.exe","version"},
		{"rust","rustc.exe","--version"},
		{"ruby","ruby.exe","--version"},
		{"php","php.exe","--version"},
		{"perl","perl.exe","--version"},
		{"dotnet","dotnet.exe","--version"}
	};

	//在PATH目录中搜索
	for(const auto& dir:pathDirs) {
		if(shouldSkipPath(dir)) continue;
		for(const auto& lang:knownLangs) {
			string fullPath=dir+"\\"+lang.exe;
			DWORD attr=GetFileAttributesA(fullPath.c_str());
			if(attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY)) {
				if(!result.contains(lang.lang)) {
					result[lang.lang]=json::array();
				}
				if(pathExistsInResult(result[lang.lang],dir)) continue;
				//尝试获取版本
				string verStr="";
				if(!lang.verArg.empty()) {
					string cmd="\""+fullPath+"\" "+lang.verArg+" 2>&1";
					FILE* pipe=popen(cmd.c_str(),"r");
					if(pipe) {
						char buffer[256];
						string output="";
						while(fgets(buffer,sizeof(buffer),pipe)) {
							output+=buffer;
						}
						pclose(pipe);
						size_t nl=output.find('\n');
						if(nl!=string::npos) {
							verStr=output.substr(0,nl);
						} else {
							verStr=output;
						}
						while(!verStr.empty() && (verStr.back()=='\r'||verStr.back()=='\n'||verStr.back()==' ')) {
							verStr.pop_back();
						}
					}
				}
				result[lang.lang].push_back({{"path",dir},{"exe",lang.exe},{"version",verStr}});
			}
		}
	}

	//搜索常见安装目录
	vector<string> searchDirs={
		"C:/Program Files",
		"C:/Program Files (x86)"
	};

	char* appdata=getenv("APPDATA");
	if(appdata) searchDirs.push_back(string(appdata));
	char* localappdata=getenv("LOCALAPPDATA");
	if(localappdata) searchDirs.push_back(string(localappdata));

	//已知的IDE目录模式
	struct DirPattern {
		string lang;
		string prefix;
		string exe;
		string verArg;
	};
	vector<DirPattern> dirPatterns={
		{"python","Python","python.exe","--version"},
		{"java","jdk","java.exe","-version"},
		{"java","jre","java.exe","-version"},
		{"node","nodejs","node.exe","--version"},
		{"go","Go","go.exe","version"},
		{"rust","Rust","rustc.exe","--version"},
		{"ruby","Ruby","ruby.exe","--version"},
		{"php","PHP","php.exe","--version"},
		{"perl","Perl","perl.exe","--version"},
		{"dotnet","dotnet","dotnet.exe","--version"}
	};

	for(const auto& searchDir:searchDirs) {
		WIN32_FIND_DATAA findData;
		string pattern=searchDir+"\\*";
		HANDLE hFind=FindFirstFileA(pattern.c_str(),&findData);
		if(hFind==INVALID_HANDLE_VALUE) continue;
		do {
			string dirName=findData.cFileName;
			if(dirName=="."||dirName=="..") continue;
			string fullPath=searchDir+"\\"+dirName;
			if(!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;

			for(const auto& dp:dirPatterns) {
				string lowerDir=dirName;
				string lowerPrefix=dp.prefix;
				transform(lowerDir.begin(),lowerDir.end(),lowerDir.begin(),::tolower);
				transform(lowerPrefix.begin(),lowerPrefix.end(),lowerPrefix.begin(),::tolower);
				if(lowerDir.find(lowerPrefix)==0) {
					string exePath=fullPath+"\\"+dp.exe;
					DWORD attr=GetFileAttributesA(exePath.c_str());
					if(attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY)) {
						if(!result.contains(dp.lang)) {
							result[dp.lang]=json::array();
						}
						//检查exe所在目录是否已存在
						if(pathExistsInResult(result[dp.lang],fullPath)) continue;
						string verStr="";
						if(!dp.verArg.empty()) {
							string cmd="\""+exePath+"\" "+dp.verArg+" 2>&1";
							FILE* pipe=popen(cmd.c_str(),"r");
							if(pipe) {
								char buffer[256];
								string output="";
								while(fgets(buffer,sizeof(buffer),pipe)) {
									output+=buffer;
								}
								pclose(pipe);
								size_t nl=output.find('\n');
								if(nl!=string::npos) {
									verStr=output.substr(0,nl);
								} else {
									verStr=output;
								}
								while(!verStr.empty() && (verStr.back()=='\r'||verStr.back()=='\n'||verStr.back()==' ')) {
									verStr.pop_back();
								}
							}
						}
						result[dp.lang].push_back({{"path",fullPath},{"exe",dp.exe},{"version",verStr}});
					}
				}
			}
		} while(FindNextFileA(hFind,&findData));
		FindClose(hFind);
	}

	return result;
}

//搜索注册表中已安装的程序
json searchRegistry() {
	json result=json::object();

	//已知的注册表路径
	vector<pair<HKEY,string>> regPaths={
		{HKEY_LOCAL_MACHINE,"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall"},
		{HKEY_LOCAL_MACHINE,"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall"},
		{HKEY_CURRENT_USER,"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall"}
	};

	//语言关键词映射(排除词用于过滤误匹配)
	struct LangKeyword {
		string lang;
		vector<string> keywords;
		vector<string> exclude;
	};
	vector<LangKeyword> langKeywords={
		{"python",{"python","cpython"},{}},
		{"java",{"java","jdk","jre","openjdk","corretto","graalvm"},{"javascript","nvidia","cuda"}},
		{"cpp",{"mingw","tdm-gcc","dev-c++","gnu gcc","gnu g++"},{"nvidia","cuda","visual studio installer","visual studio code"}},
		{"node",{"node.js","nodejs"},{}},
		{"go",{"golang"},{"gone","google"}},
		{"rust",{"rust","rustc","cargo"},{"trust","crust"}},
		{"ruby",{"ruby"},{}},
		{"php",{"php"},{"phpstudy","phpts"}},
		{"perl",{"perl","strawberry perl"},{}},
		{"dotnet",{".net framework","dotnet runtime","dotnet sdk"},{"visual studio installer","visual studio code"}},
		{"kotlin",{"kotlin"},{}},
		{"scala",{"scala"},{}},
		{"swift",{"swift"},{}}
	};

	for(const auto& [hkey,subKey]:regPaths) {
		HKEY hKey;
		long code=RegOpenKeyExA(hkey,subKey.c_str(),0,KEY_READ,&hKey);
		if(code) continue;

		DWORD index=0;
		char keyName[256];
		DWORD keyNameSize=sizeof(keyName);
		while(RegEnumKeyExA(hKey,index,keyName,&keyNameSize,NULL,NULL,NULL,NULL)==ERROR_SUCCESS) {
			HKEY subHKey;
			string fullKey=subKey+"\\"+keyName;
			if(RegOpenKeyExA(hkey,fullKey.c_str(),0,KEY_READ,&subHKey)==ERROR_SUCCESS) {
				char displayName[512];
				DWORD displaySize=sizeof(displayName);
				DWORD type=0;
				if(RegQueryValueExA(subHKey,"DisplayName",NULL,&type,(BYTE*)displayName,&displaySize)==ERROR_SUCCESS) {
					string name=displayName;
					string lowerName=name;
					transform(lowerName.begin(),lowerName.end(),lowerName.begin(),::tolower);

					for(const auto& lk:langKeywords) {
						bool matched=false;
						for(const auto& kw:lk.keywords) {
							if(lowerName.find(kw)!=string::npos) {
								matched=true;
								break;
							}
						}
						if(!matched) continue;
						//检查排除词
						bool excluded=false;
						for(const auto& ex:lk.exclude) {
							if(lowerName.find(ex)!=string::npos) {
								excluded=true;
								break;
							}
						}
						if(excluded) continue;

						char installLoc[1024];
						DWORD locSize=sizeof(installLoc);
						string path="";
						if(RegQueryValueExA(subHKey,"InstallLocation",NULL,&type,(BYTE*)installLoc,&locSize)==ERROR_SUCCESS) {
							path=installLoc;
						}

						char displayVer[256];
						DWORD verSize=sizeof(displayVer);
						string version="";
						if(RegQueryValueExA(subHKey,"DisplayVersion",NULL,&type,(BYTE*)displayVer,&verSize)==ERROR_SUCCESS) {
							version=displayVer;
						}

						if(path.empty()) continue;
						//去除引号
						if(path.size()>=2 && path.front()=='"' && path.back()=='"') {
							path=path.substr(1,path.size()-2);
						}
						while(!path.empty() && (path.back()=='\\'||path.back()=='/')) path.pop_back();

						if(!result.contains(lk.lang)) {
							result[lk.lang]=json::array();
						}
						if(!pathExistsInResult(result[lk.lang],path)) {
							result[lk.lang].push_back({
								{"path",path},
								{"source","registry"},
								{"name",name},
								{"version",version}
							});
						}
						break;
					}
				}
				RegCloseKey(subHKey);
			}
			keyNameSize=sizeof(keyName);
			index++;
		}
		RegCloseKey(hKey);
	}

	return result;
}

//合并搜索结果(去重)
json mergeSearchResults(const json& a,const json& b) {
	json result=a;
	for(auto& [lang,entries]:b.items()) {
		if(!result.contains(lang)) {
			result[lang]=json::array();
		}
		for(const auto& entry:entries) {
			string path=entry["path"].get<string>();
			if(!pathExistsInResult(result[lang],path)) {
				result[lang].push_back(entry);
			}
		}
	}
	return result;
}
