/*函数层级规范
0. 按复杂度/调用频率/耦合度设定层级: 库函数 < 原子函数 < 命令函数
1. 只允许高层级调用低层级,同层级间禁止互相调用
2. 禁止递归函数,如需循环用迭代,递归在极少数有必要场景除外
3. 库函数应写入到独立文件中,原子函数和命令函数可以写在外部链接或DLL文件中
4. 库函数和原子函数用 小驼峰 命令,命令函数不用
5. 库函数和原子函数按功能分类命名,自定义词头,命令函数用 __关键字 形式命名
6. 库函数和原子函数按文件分类写入,头文件名与函数名保持一致
7. 命令函数定义在 function.h 中,不单独建文件
8. 库函数和原子函数按调用顺序和解耦程度定义顺序,命令函数按文件夹字母顺序,按功能模块分组
9. 所有函数不做任何无效的调用,返回为string的返回值,非特殊情况下一概用空字符串,不导致逻辑架构变化
*/

//库函数
#include "./quarkfunc/getRoot.h"
#include "./quarkfunc/getConfigPath.h"
#include "./quarkfunc/loadConfig.h"
#include "./quarkfunc/saveConfig.h"
#include "./quarkfunc/changeColor.h"
#include "./quarkfunc/checkConfig.h"
#include "./quarkfunc/checkReg.h"
#include "./quarkfunc/colorPrint.h"
#include "./quarkfunc/getHelpText.h"
#include "./quarkfunc/getSimilarity.h"
#include "./quarkfunc/isOpt.h"
#include "./quarkfunc/logErr.h"
#include "./quarkfunc/envHelper.h"

//原子函数
#include "atomfunc/searchIDE.h"

//命令函数

string __help() {
	return getHelpText();
}

string __version() {
	return string("cvc version ")+_VERSION_+"\n"+_COPYRIGHT_;
}

string __root() {
	string root=getRoot();
	if(root.empty()) {
		return "(未写入注册表,使用当前目录配置)";
	}
	return root;
}

string __support() {
	return "支持的语言: "+string(_SUPPORT_);
}

string __check() {
	string root=getRoot();
	string rootStatus=root.empty()? "(未写入注册表,使用当前目录配置)":root;
	string configPath=getConfigPath();
	ifstream fin(configPath);
	if(!fin.is_open()) {
		return "安装路径: "+rootStatus+"\n"+"配置文件: 未找到 ("+configPath+")";
	}
	return "安装路径: "+rootStatus+"\n"+"配置文件: "+configPath;
}

string __cfg() {
	string path=getConfigPath();
	ifstream fin(path);
	if(!fin.is_open()) {
		return "配置文件: "+path+"\n"+"状态: 未创建";
	}
	string content((istreambuf_iterator<char>(fin)),istreambuf_iterator<char>());
	return "配置文件: "+path+"\n\n"+content;
}

string __edit() {
	string path=getConfigPath();
	//使用系统默认程序打开配置文件
	string cmd="start \"\" \""+path+"\"";
	system(cmd.c_str());
	return "已打开配置文件: "+path;
}

string __export() {
	string exportPath="cvc_record_backup.json";
	if(argc>=3) {
		exportPath=argv[2];
	}
	json config=loadConfig();
	if(config.empty()) {
		return "配置为空,无需导出";
	}
	ofstream fout(exportPath);
	if(!fout.is_open()) {
		echocode=_DENIED_;
		return "无法写入文件: "+exportPath;
	}
	fout<<config.dump(4);
	return "已导出配置到: "+exportPath;
}

string __import() {
	if(argc<3) {
		echocode=_MISSARG_;
		return "用法: cvc import [文件路径]";
	}
	string importPath=argv[2];
	ifstream fin(importPath);
	if(!fin.is_open()) {
		echocode=_DENIED_;
		return "无法读取文件: "+importPath;
	}
	json config;
	try {
		fin>>config;
	} catch(...) {
		echocode=_FERARG_;
		return "JSON格式错误: "+importPath;
	}
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已导入配置: "+importPath;
}

string __setDefault() {
	if(argc<4) {
		echocode=_MISSARG_;
		return "用法: cvc --set-default [语言名] [版本]";
	}
	string lang=argv[2];
	string version=argv[3];
	json config=loadConfig();
	//如果版本不存在,自动添加
	if(!config.contains(lang)) {
		config[lang]=json::object();
	}
	if(!config[lang].contains(version)) {
		config[lang][version]={{"path",""}};
	}
	config["_default"][lang]=version;
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已设置默认版本: "+lang+" → "+version;
}

string __init() {
	string cvcrcPath=".cvcrc";
	ifstream fin(cvcrcPath);
	if(fin.is_open()) {
		return ".cvcrc 已存在";
	}
	//创建模板
	ofstream fout(cvcrcPath);
	if(!fout.is_open()) {
		echocode=_DENIED_;
		return "无法创建 .cvcrc";
	}
	fout<<"# CVC 项目配置文件\n";
	fout<<"# 格式: [语言] [版本]\n";
	fout<<"# 示例: python 3.10\n";
	return "已创建 .cvcrc 配置文件";
}

string __local() {
	string cvcrcPath=".cvcrc";
	ifstream fin(cvcrcPath);
	if(!fin.is_open()) {
		return "未找到 .cvcrc 文件,使用 cvc --init 创建";
	}
	json config=loadConfig();
	string result="项目配置 (.cvcrc):\n";
	string line;
	int count=0;
	while(getline(fin,line)) {
		if(line.empty()||line[0]=='#') continue;
		stringstream ss(line);
		string lang,version;
		if(ss>>lang>>version) {
			if(config.contains(lang)&&config[lang].contains(version)) {
				string path=config[lang][version]["path"].get<string>();
				result+="  "+lang+" "+version+": "+path+"\n";
				count++;
			} else {
				result+="  "+lang+" "+version+": 未配置\n";
			}
		}
	}
	if(count==0) {
		result+="  (空)";
	}
	return result;
}

string __auto() {
	json found=mergeSearchResults(searchIDE(),searchRegistry());
	if(found.empty()) {
		return "未找到任何已安装的IDE/编译器";
	}
	json config=loadConfig();
	int added=0;
	for(auto& [lang,entries]:found.items()) {
		for(auto& entry:entries) {
			string path=entry["path"].get<string>();
			string ver=entry.contains("version")? entry["version"].get<string>():"";
			if(!ver.empty() && isVersionError(ver)) continue;
			//提取版本号(跳过括号内容,取最长的X.Y.Z格式)
			string version="default";
			if(!ver.empty()) {
				string bestVer="";
				bool inParen=false;
				for(size_t i=0;i<ver.size();i++) {
					if(ver[i]=='(') {inParen=true; continue;}
					if(ver[i]==')') {inParen=false; continue;}
					if(inParen) continue;
					if(isdigit(ver[i])) {
						size_t j=i;
						while(j<ver.size() && (isdigit(ver[j])||ver[j]=='.')) j++;
						string candidate=ver.substr(i,j-i);
						if(candidate.size()>bestVer.size()) bestVer=candidate;
					}
				}
				if(!bestVer.empty()) version=bestVer;
			}
			//跳过已存在的
			if(config.contains(lang) && config[lang].contains(version)) continue;
			//添加
			if(!config.contains(lang)) config[lang]=json::object();
			config[lang][version]={{"path",path}};
			added++;
		}
	}
	if(added==0) {
		return "所有已安装的IDE均已配置";
	}
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已自动添加 "+to_string(added)+" 条IDE记录,使用 cvc --list 查看";
}

string __clean() {
	json config=loadConfig();
	if(config.empty()) {
		return "配置为空";
	}
	int removed=0;
	vector<string> emptyLangs;
	for(auto& [lang,versions]:config.items()) {
		if(lang[0]=='_') continue;
		vector<string> emptyVers;
		for(auto& [ver,info]:versions.items()) {
			if(!info.contains("path") || info["path"].get<string>().empty()) {
				emptyVers.push_back(ver);
			}
		}
		for(const auto& ver:emptyVers) {
			versions.erase(ver);
			removed++;
		}
		if(versions.empty()) {
			emptyLangs.push_back(lang);
		}
	}
	for(const auto& lang:emptyLangs) {
		config.erase(lang);
	}
	if(removed==0) {
		return "没有空路径的记录";
	}
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已清理 "+to_string(removed)+" 条空路径记录";
}

string __which() {
	if(argc<4) {
		echocode=_MISSARG_;
		return "用法: cvc --which [语言名] [版本]";
	}
	string lang=argv[2];
	string version=argv[3];
	json config=loadConfig();
	if(!config.contains(lang)||!config[lang].contains(version)) {
		return "未找到: "+lang+" "+version;
	}
	string path=config[lang][version]["path"].get<string>();
	if(path.empty()) {
		return "(路径未配置)";
	}
	return path;
}

string __current() {
	json config=loadConfig();
	if(!config.contains("_cvc_active") && !config.contains("_default")) {
		return "未设置任何活跃版本";
	}
	string result="当前活跃版本:\n";
	if(config.contains("_default")) {
		for(auto& [lang,ver]:config["_default"].items()) {
			result+="  "+lang+": "+ver.get<string>()+" (默认)\n";
		}
	}
	if(config.contains("_cvc_active")) {
		for(auto& [lang,paths]:config["_cvc_active"].items()) {
			if(config.contains("_default") && config["_default"].contains(lang)) continue;
			result+="  "+lang+": ";
			if(paths.is_array() && !paths.empty()) {
				result+=paths[0].get<string>();
			}
			result+="\n";
		}
	}
	return result;
}

//版本比较: 解析X.Y.Z格式
struct Version {
	int major=0,minor=0,patch=0;
	Version(const string& s) {
		sscanf(s.c_str(),"%d.%d.%d",&major,&minor,&patch);
	}
	string str() const {
		return to_string(major)+"."+to_string(minor)+"."+to_string(patch);
	}
};

string __compare() {
	if(argc<5) {
		echocode=_MISSARG_;
		return "用法: cvc --compare [语言名] [版本1] [版本2]";
	}
	string lang=argv[2];
	string v1str=argv[3];
	string v2str=argv[4];
	Version v1(v1str),v2(v2str);
	string result=lang+" 版本比较:\n";
	result+="  "+v1.str();
	if(v1.major>v2.major) result+=" > ";
	else if(v1.major<v2.major) result+=" < ";
	else if(v1.minor>v2.minor) result+=" > ";
	else if(v1.minor<v2.minor) result+=" < ";
	else if(v1.patch>v2.patch) result+=" > ";
	else if(v1.patch<v2.patch) result+=" < ";
	else result+=" == ";
	result+=v2.str()+"\n";
	//显示配置状态
	json config=loadConfig();
	bool has1=config.contains(lang) && config[lang].contains(v1str);
	bool has2=config.contains(lang) && config[lang].contains(v2str);
	result+="  配置状态:\n";
	result+="    "+v1.str()+": "+(has1?"已配置":"未配置")+"\n";
	result+="    "+v2.str()+": "+(has2?"已配置":"未配置");
	return result;
}

string __history() {
	json config=loadConfig();
	if(!config.contains("_history") || config["_history"].empty()) {
		return "无切换历史";
	}
	string result="切换历史 (最近"+to_string(config["_history"].size())+"条):\n";
	//倒序显示(最新的在前)
	auto& hist=config["_history"];
	for(int i=hist.size()-1;i>=0;i--) {
		auto& entry=hist[i];
		string lang=entry["lang"].get<string>();
		string ver=entry["version"].get<string>();
		string time=entry.contains("time")? entry["time"].get<string>():"";
		result+="  ";
		if(!time.empty()) result+=time+" ";
		result+=lang+" "+ver+"\n";
	}
	return result;
}

string __list() {
	json config=loadConfig();
	if(config.empty()) {
		return "未配置任何 IDE 记录";
	}
	int langCount=0,verCount=0;
	string result="已配置的 IDE 记录:\n";
	for(auto& [lang,versions]:config.items()) {
		if(lang[0]=='_') continue;
		langCount++;
		result+="\n["+lang+"]\n";
		for(auto& [ver,info]:versions.items()) {
			verCount++;
			result+="  "+ver;
			//标记默认版本
			if(config.contains("_default") && config["_default"].contains(lang) && config["_default"][lang]==ver) {
				result+=" (default)";
			}
			//标记活跃版本
			if(config.contains("_cvc_active") && config["_cvc_active"].contains(lang)) {
				result+=" *";
			}
			result+=": ";
			if(info.contains("path")) {
				result+=info["path"].get<string>();
			}
			result+="\n";
		}
	}
	result+="\n共 "+to_string(langCount)+" 种语言, "+to_string(verCount)+" 个版本";
	return result;
}

string __validate() {
	json config=loadConfig();
	if(config.empty()) {
		return "配置为空";
	}
	int total=0,valid=0,invalid=0,empty=0;
	string result="配置验证:\n";
	for(auto& [lang,versions]:config.items()) {
		if(lang[0]=='_') continue;
		for(auto& [ver,info]:versions.items()) {
			total++;
			if(!info.contains("path") || info["path"].get<string>().empty()) {
				empty++;
				result+="  [空] "+lang+" "+ver+"\n";
				continue;
			}
			string path=info["path"].get<string>();
			DWORD attr=GetFileAttributesA(path.c_str());
			if(attr!=INVALID_FILE_ATTRIBUTES) {
				valid++;
			} else {
				invalid++;
				result+="  [无效] "+lang+" "+ver+": "+path+"\n";
			}
		}
	}
	result+="\n总计: "+to_string(total)+" 条 | 有效: "+to_string(valid)+" | 无效: "+to_string(invalid)+" | 空路径: "+to_string(empty);
	return result;
}

string __fixAll() {
	json config=loadConfig();
	if(config.empty()) {
		return "配置为空";
	}
	json found=mergeSearchResults(searchIDE(),searchRegistry());
	int fixed=0;
	for(auto& [lang,versions]:config.items()) {
		if(lang[0]=='_') continue;
		for(auto& [ver,info]:versions.items()) {
			if(!info.contains("path") || info["path"].get<string>().empty()) {
				if(found.contains(lang)) {
					string bestPath="";
					for(auto& entry:found[lang]) {
						string foundVer=entry.contains("version")? entry["version"].get<string>():"";
						string foundPath=entry["path"].get<string>();
						//严格版本匹配:版本号必须出现在foundVer的开头
						if(!foundVer.empty()) {
							//提取纯版本号(去掉前缀文字)
							string cleanVer="";
							for(size_t i=0;i<foundVer.size();i++) {
								if(isdigit(foundVer[i])) {
									size_t j=i;
									while(j<foundVer.size() && (isdigit(foundVer[j])||foundVer[j]=='.')) j++;
									cleanVer=foundVer.substr(i,j-i);
									break;
								}
							}
							//检查版本号是否以ver开头
							if(cleanVer.find(ver)==0 || ver.find(cleanVer)==0) {
								bestPath=foundPath;
								break;
							}
						}
					}
					//如果没有精确匹配,且只有一个搜索结果,使用它
					if(bestPath.empty() && found[lang].size()==1) {
						bestPath=found[lang][0]["path"].get<string>();
					}
					if(!bestPath.empty()) {
						info["path"]=bestPath;
						fixed++;
					}
				}
			}
		}
	}
	if(fixed==0) {
		return "没有找到可修复的空路径";
	}
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已自动修复 "+to_string(fixed)+" 条空路径";
}

string __hook() {
	string shell="powershell";
	if(argc>=3) {
		shell=argv[2];
	}
	string result;
	if(shell=="bash" || shell=="zsh") {
		result=R"(# Add to ~/.bashrc or ~/.zshrc:
cvc_hook() {
    if [ -f ".cvcrc" ]; then
        while IFS= read -r line; do
            [[ "$line" =~ ^#.*$ || -z "$line" ]] && continue
            lang=$(echo "$line" | awk '{print $1}')
            ver=$(echo "$line" | awk '{print $2}')
            cvc switch "$lang" "$ver" 2>/dev/null
        done < .cvcrc
    fi
}
alias cd='cd;cvc_hook'))";
	} else if(shell=="powershell" || shell=="ps") {
		result=R"(# Add to PowerShell profile ($PROFILE):
function Set-LocationWithCvc {
    param([string]$Path)
    Microsoft.PowerShell.Management\Set-Location $Path
    if (Test-Path ".cvcrc") {
        Get-Content ".cvcrc" | ForEach-Object {
            if ($_ -match '^#' -or $_ -match '^\s*$') { return }
            $parts = $_ -split '\s+'
            if ($parts.Count -ge 2) {
                cvc switch $parts[0] $parts[1] 2>$null
            }
        }
    }
}
Set-Alias -Name cd -Value Set-LocationWithCvc -Option AllScope -Force)";
	} else if(shell=="cmd") {
		result=R"(:: Add to autoexec.bat or use doskey:
:: Limited support - use PowerShell or Bash instead)";
	} else {
		echocode=_FERARG_;
		return "支持的shell: bash, zsh, powershell, cmd";
	}
	return "Shell钩子脚本 ("+shell+"):\n\n"+result+"\n\n将以上内容添加到对应的shell配置文件中";
}

string __info() {
	if(argc<4) {
		echocode=_MISSARG_;
		return "用法: cvc --info [语言名] [版本]";
	}
	string lang=argv[2];
	string version=argv[3];
	json config=loadConfig();
	if(!config.contains(lang)||!config[lang].contains(version)) {
		return "未找到: "+lang+" "+version;
	}
	auto& entry=config[lang][version];
	string result=lang+" "+version+" 详细信息:\n";

	//基本信息
	if(entry.contains("path")) {
		string path=entry["path"].get<string>();
		result+="  路径: "+path+"\n";
		if(!path.empty()) {
			DWORD attr=GetFileAttributesA(path.c_str());
			result+="  状态: "+string(attr!=INVALID_FILE_ATTRIBUTES?"存在":"不存在")+"\n";
		}
	}

	//环境变量配置
	if(entry.contains("uevar_HOME")) {
		result+="  HOME变量: "+entry["uevar_HOME"].get<string>()+"\n";
	}
	if(entry.contains("uevar_VPATH")) {
		result+="  版本变量: "+entry["uevar_VPATH"].get<string>()+"\n";
	}
	if(entry.contains("uevar_Path") && entry["uevar_Path"].is_array()) {
		result+="  PATH子目录:\n";
		for(auto& sub:entry["uevar_Path"]) {
			result+="    "+sub.get<string>()+"\n";
		}
	}

	//其他自定义字段
	for(auto& [key,val]:entry.items()) {
		if(key=="path"||key=="uevar_HOME"||key=="uevar_VPATH"||key=="uevar_Path") continue;
		result+="  "+key+": "+val.get<string>()+"\n";
	}

	//默认版本标记
	if(config.contains("_default") && config["_default"].contains(lang) && config["_default"][lang]==version) {
		result+="  标记: 默认版本\n";
	}

	//活跃状态
	if(config.contains("_cvc_active") && config["_cvc_active"].contains(lang)) {
		result+="  状态: 当前活跃\n";
	}

	return result;
}

string __batch() {
	if(argc<3) {
		echocode=_MISSARG_;
		return "用法: cvc --batch [文件路径]\n文件格式: 每行一条 [语言] [版本] [路径]";
	}
	string filePath=argv[2];
	ifstream fin(filePath);
	if(!fin.is_open()) {
		echocode=_DENIED_;
		return "无法读取文件: "+filePath;
	}
	json config=loadConfig();
	int added=0;
	string line;
	while(getline(fin,line)) {
		if(line.empty()||line[0]=='#') continue;
		stringstream ss(line);
		string lang,version,path;
		if(!(ss>>lang>>version)) continue;
		getline(ss>>ws,path);
		//去除路径首尾引号
		if(path.size()>=2 && path.front()=='"' && path.back()=='"') {
			path=path.substr(1,path.size()-2);
		}
		if(!config.contains(lang)) config[lang]=json::object();
		if(config[lang].contains(version)) continue;
		config[lang][version]={{"path",path}};
		added++;
	}
	if(added==0) {
		return "没有新条目可添加";
	}
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已批量添加 "+to_string(added)+" 条记录";
}

string __diff() {
	if(argc<3) {
		echocode=_MISSARG_;
		return "用法: cvc --diff [备份文件路径]";
	}
	string filePath=argv[2];
	ifstream fin(filePath);
	if(!fin.is_open()) {
		echocode=_DENIED_;
		return "无法读取文件: "+filePath;
	}
	json backup;
	try {
		fin>>backup;
	} catch(...) {
		echocode=_FERARG_;
		return "JSON格式错误: "+filePath;
	}
	json current=loadConfig();
	string result="配置差异:\n";
	int added=0,removed=0,changed=0;

	//检查备份中有但当前没有的
	for(auto& [lang,versions]:backup.items()) {
		if(lang[0]=='_') continue;
		for(auto& [ver,info]:versions.items()) {
			if(!current.contains(lang)||!current[lang].contains(ver)) {
				result+="  [缺失] "+lang+" "+ver+"\n";
				removed++;
			} else {
				//检查路径是否不同
				string oldPath=info.contains("path")? info["path"].get<string>():"";
				string newPath=current[lang][ver].contains("path")? current[lang][ver]["path"].get<string>():"";
				if(oldPath!=newPath) {
					result+="  [修改] "+lang+" "+ver+": "+oldPath+" → "+newPath+"\n";
					changed++;
				}
			}
		}
	}

	//检查当前有但备份中没有的
	for(auto& [lang,versions]:current.items()) {
		if(lang[0]=='_') continue;
		for(auto& [ver,info]:versions.items()) {
			if(!backup.contains(lang)||!backup[lang].contains(ver)) {
				result+="  [新增] "+lang+" "+ver+"\n";
				added++;
			}
		}
	}

	if(added==0&&removed==0&&changed==0) {
		result+="  无差异";
	} else {
		result+="\n总计: 新增"+to_string(added)+" 缺失"+to_string(removed)+" 修改"+to_string(changed);
	}
	return result;
}

string __merge() {
	if(argc<3) {
		echocode=_MISSARG_;
		return "用法: cvc --merge [文件路径]\n合并外部配置到当前配置(不覆盖已有条目)";
	}
	string filePath=argv[2];
	ifstream fin(filePath);
	if(!fin.is_open()) {
		echocode=_DENIED_;
		return "无法读取文件: "+filePath;
	}
	json external;
	try {
		fin>>external;
	} catch(...) {
		echocode=_FERARG_;
		return "JSON格式错误: "+filePath;
	}
	json current=loadConfig();
	int merged=0;
	for(auto& [lang,versions]:external.items()) {
		if(lang[0]=='_') continue;
		if(!current.contains(lang)) current[lang]=json::object();
		for(auto& [ver,info]:versions.items()) {
			if(!current[lang].contains(ver)) {
				current[lang][ver]=info;
				merged++;
			}
		}
	}
	if(merged==0) {
		return "没有新条目需要合并";
	}
	if(saveConfig(current)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已合并 "+to_string(merged)+" 条记录";
}

string __exportEnv() {
	string shell="powershell";
	if(argc>=3) shell=argv[2];
	json config=loadConfig();
	if(!config.contains("_cvc_active") && !config.contains("_default")) {
		return "没有活跃的环境变量需要导出";
	}
	string result;
	if(shell=="bash"||shell=="zsh") {
		result="# CVC Environment Variables\n";
		if(config.contains("_default")) {
			for(auto& [lang,ver]:config["_default"].items()) {
				string v=ver.get<string>();
				if(config.contains(lang)&&config[lang].contains(v)) {
					auto& entry=config[lang][v];
					if(entry.contains("uevar_HOME")) {
						string varName=entry["uevar_HOME"].get<string>();
						string path=entry["path"].get<string>();
						result+="export "+varName+"=\""+path+"\"\n";
					}
				}
			}
		}
	} else {
		result="# CVC Environment Variables\n";
		if(config.contains("_default")) {
			for(auto& [lang,ver]:config["_default"].items()) {
				string v=ver.get<string>();
				if(config.contains(lang)&&config[lang].contains(v)) {
					auto& entry=config[lang][v];
					if(entry.contains("uevar_HOME")) {
						string varName=entry["uevar_HOME"].get<string>();
						string path=entry["path"].get<string>();
						result+="$env:"+varName+"=\""+path+"\"\n";
					}
				}
			}
		}
	}
	return result;
}

string __reset() {
	//重置所有环境变量(移除_cvc_active中的路径)
	json config=loadConfig();
	if(!config.contains("_cvc_active")) {
		return "没有活跃的环境变量需要重置";
	}
	string currentPath=getUserPath();
	for(auto& [lang,paths]:config["_cvc_active"].items()) {
		if(paths.is_array()) {
			vector<string> pathVec;
			for(auto& p:paths) pathVec.push_back(p.get<string>());
			currentPath=removeFromPath(currentPath,pathVec);
		}
	}
	setUserPath(currentPath);
	config.erase("_cvc_active");
	saveConfig(config);
	return "已重置所有cvc管理的环境变量(需重启终端生效)";
}

string __detect() {
	string result="项目语言检测:\n";
	int found=0;

	//检测Python
	ifstream pyReq("requirements.txt");
	ifstream pySetup("setup.py");
	ifstream pyProject("pyproject.toml");
	if(pyReq.is_open()||pySetup.is_open()||pyProject.is_open()) {
		result+="  [python] ";
		if(pyReq.is_open()) result+="requirements.txt ";
		if(pySetup.is_open()) result+="setup.py ";
		if(pyProject.is_open()) result+="pyproject.toml ";
		result+="\n";
		found++;
	}

	//检测Node.js
	ifstream nodePkg("package.json");
	if(nodePkg.is_open()) {
		result+="  [node] package.json\n";
		found++;
	}

	//检测Java
	ifstream javaPom("pom.xml");
	ifstream javaGradle("build.gradle");
	ifstream javaGradleK("build.gradle.kts");
	if(javaPom.is_open()||javaGradle.is_open()||javaGradleK.is_open()) {
		result+="  [java] ";
		if(javaPom.is_open()) result+="pom.xml ";
		if(javaGradle.is_open()) result+="build.gradle ";
		if(javaGradleK.is_open()) result+="build.gradle.kts ";
		result+="\n";
		found++;
	}

	//检测Go
	ifstream goMod("go.mod");
	if(goMod.is_open()) {
		result+="  [go] go.mod\n";
		found++;
	}

	//检测Rust
	ifstream rustToml("Cargo.toml");
	if(rustToml.is_open()) {
		result+="  [rust] Cargo.toml\n";
		found++;
	}

	//检测PHP
	ifstream phpComposer("composer.json");
	if(phpComposer.is_open()) {
		result+="  [php] composer.json\n";
		found++;
	}

	//检测Ruby
	ifstream rubyGemfile("Gemfile");
	if(rubyGemfile.is_open()) {
		result+="  [ruby] Gemfile\n";
		found++;
	}

	//检测C/C++
	ifstream cppCmake("CMakeLists.txt");
	ifstream cppMakefile("Makefile");
	ifstream cppVcxproj("*.vcxproj");
	if(cppCmake.is_open()||cppMakefile.is_open()) {
		result+="  [cpp] ";
		if(cppCmake.is_open()) result+="CMakeLists.txt ";
		if(cppMakefile.is_open()) result+="Makefile ";
		result+="\n";
		found++;
	}

	if(found==0) {
		result+="  未检测到项目配置文件";
	}
	return result;
}

string __add() {
	if(argc<4) {
		echocode=_MISSARG_;
		return "用法: cvc add [语言名] [版本] [路径](可选)";
	}
	string lang=argv[2];
	string version=argv[3];
	string path=(argc>=5)? argv[4]:"";
	json config=loadConfig();
	if(!config.contains(lang)) {
		config[lang]=json::object();
	}
	if(config[lang].contains(version)) {
		return lang+" "+version+" 已存在";
	}
	config[lang][version]={{"path",path}};
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	if(path.empty()) {
		return "已添加: "+lang+" "+version+" (路径为空,使用 cvc fix 设置)";
	}
	return "已添加: "+lang+" "+version+" → "+path;
}

string __fix() {
	if(argc<6) {
		echocode=_MISSARG_;
		return "用法: cvc fix [语言名] [版本] [键] [新值]";
	}
	string lang=argv[2];
	string version=argv[3];
	string key=argv[4];
	string value=argv[5];
	json config=loadConfig();
	if(!config.contains(lang)||!config[lang].contains(version)) {
		return "未找到: "+lang+" "+version;
	}
	config[lang][version][key]=value;
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已修改: "+lang+" "+version+"."+key+"="+value;
}

string __remove() {
	if(argc<4) {
		echocode=_MISSARG_;
		return "用法: cvc remove [语言名] [版本]";
	}
	string lang=argv[2];
	string version=argv[3];
	json config=loadConfig();
	if(!config.contains(lang)||!config[lang].contains(version)) {
		return "未找到: "+lang+" "+version;
	}
	config[lang].erase(version);
	if(config[lang].empty()) {
		config.erase(lang);
	}
	if(saveConfig(config)) {
		echocode=_DENIED_;
		return "保存配置失败";
	}
	return "已删除: "+lang+" "+version;
}

string __search() {
	bool evarMode=false;
	//检查是否有--evar参数
	for(int i=2;i<argc;i++) {
		if(string(argv[i])=="--evar") {
			evarMode=true;
			break;
		}
	}
	json found=mergeSearchResults(searchIDE(),searchRegistry());
	if(found.empty()) {
		return "未找到任何已安装的IDE/编译器";
	}
	json config=loadConfig();
	string result="搜索结果:\n";
	for(auto& [lang,entries]:found.items()) {
		result+="\n["+lang+"]\n";
		for(auto& entry:entries) {
			string path=entry["path"].get<string>();
			string ver=entry.contains("version")? entry["version"].get<string>():"";
			string exe=entry.contains("exe")? entry["exe"].get<string>():"";
			if(!ver.empty() && isVersionError(ver)) continue;
			result+="  "+path;
			if(!exe.empty()) result+=" ("+exe+")";
			if(!ver.empty()) result+=" - "+ver;
			//检查是否已配置
			if(!ver.empty() && config.contains(lang)) {
				for(auto& [cv,cinfo]:config[lang].items()) {
					if(cinfo.contains("path") && cinfo["path"].get<string>()==path) {
						result+=" [已配置:"+cv+"]";
						break;
					}
				}
			}
			result+="\n";
		}
	}
	if(evarMode) {
		result+="\n使用 cvc add [语言名] [版本] 添加记录,然后 cvc fix 设置路径";
	}
	return result;
}

string __show() {
	if(argc<3) {
		echocode=_MISSARG_;
		return "用法: cvc show [语言名] [版本](可选)";
	}
	string lang=argv[2];
	json config=loadConfig();
	if(!config.contains(lang)) {
		return "未找到语言: "+lang;
	}
	if(argc==3) {
		string result=lang+" 的 IDE 记录:\n";
		for(auto& [ver,info]:config[lang].items()) {
			result+="  "+ver+": ";
			if(info.contains("path")) {
				result+=info["path"].get<string>();
			}
			result+="\n";
		}
		return result;
	}
	string version=argv[3];
	if(!config[lang].contains(version)) {
		return "未找到版本: "+lang+" "+version;
	}
	string result=lang+" "+version+" 的记录:\n";
	for(auto& [key,val]:config[lang][version].items()) {
		result+="  "+key+": "+val.get<string>()+"\n";
	}
	return result;
}

string __switch() {
	if(argc<4) {
		echocode=_MISSARG_;
		return "用法: cvc switch [语言名] [版本]";
	}
	string lang=argv[2];
	string version=argv[3];
	json config=loadConfig();
	if(!config.contains(lang)||!config[lang].contains(version)) {
		return "未找到: "+lang+" "+version;
	}
	auto& entry=config[lang][version];
	string path=entry["path"].get<string>();
	if(path.empty()) {
		return "该版本未配置路径,使用 cvc fix 设置";
	}
	//验证路径是否存在
	DWORD attr=GetFileAttributesA(path.c_str());
	if(attr==INVALID_FILE_ATTRIBUTES) {
		return "路径不存在: "+path;
	}

	//设置HOME环境变量(如配置了uevar_HOME)
	if(entry.contains("uevar_HOME")) {
		string homeVar=entry["uevar_HOME"].get<string>();
		if(!homeVar.empty()) {
			setUserEnvVar(homeVar,path);
		}
	}

	//设置版本路径环境变量(如配置了uevar_VPATH)
	if(entry.contains("uevar_VPATH")) {
		string vpathVar=entry["uevar_VPATH"].get<string>();
		if(!vpathVar.empty()) {
			setUserEnvVar(vpathVar,path);
		}
	}

	//处理PATH环境变量(如配置了uevar_Path)
	if(entry.contains("uevar_Path") && entry["uevar_Path"].is_array()) {
		string currentPath=getUserPath();
		//构建新路径列表
		vector<string> newPaths;
		for(auto& sub:entry["uevar_Path"]) {
			string subPath=sub.get<string>();
			string fullPath=path;
			if(!subPath.empty() && subPath[0]=='\\') {
				fullPath+=subPath;
			} else if(!subPath.empty()) {
				fullPath+="\\"+subPath;
			}
			newPaths.push_back(fullPath);
		}
		//移除该语言旧版本的路径(从_cvc_active中获取)
		vector<string> oldPaths;
		if(config.contains("_cvc_active") && config["_cvc_active"].contains(lang)) {
			for(auto& p:config["_cvc_active"][lang]) {
				oldPaths.push_back(p.get<string>());
			}
		}
		string cleanedPath=removeFromPath(currentPath,oldPaths);
		string newPath=prependToPath(cleanedPath,newPaths);
		setUserPath(newPath);
		//记录当前激活的路径
		config["_cvc_active"][lang]=newPaths;
		saveConfig(config);
	}

	//记录历史
	{
		json historyEntry={
			{"lang",lang},
			{"version",version},
			{"path",path},
			{"time",[](){
				time_t now=time(nullptr);
				char buf[64];
				strftime(buf,sizeof(buf),"%Y-%m-%d %H:%M:%S",localtime(&now));
				return string(buf);
			}()}
		};
		json config2=loadConfig();
		if(!config2.contains("_history")) config2["_history"]=json::array();
		config2["_history"].push_back(historyEntry);
		//只保留最近50条
		while(config2["_history"].size()>50) config2["_history"].erase(config2["_history"].begin());
		saveConfig(config2);
	}

	return "已切换到: "+lang+" "+version+"\n路径: "+path+"\n环境变量已更新(需重启终端生效)";
}

struct afun {
	string fname;
	string (*fptr)();
};

const vector<afun> fvec={
	{"--help",
		&__help},
	{"--version",
		&__version},
	{"--root",
		&__root},
	{"--support",
		&__support},
	{"--check",
		&__check},
	{"--cfg",
		&__cfg},
	{"--edit",
		&__edit},
	{"--export",
		&__export},
	{"--import",
		&__import},
	{"--list",
		&__list},
	{"--set-default",
		&__setDefault},
	{"--init",
		&__init},
	{"--local",
		&__local},
	{"--auto",
		&__auto},
	{"--clean",
		&__clean},
	{"--which",
		&__which},
	{"--current",
		&__current},
	{"--compare",
		&__compare},
	{"--history",
		&__history},
	{"--validate",
		&__validate},
	{"--fix-all",
		&__fixAll},
	{"--hook",
		&__hook},
	{"--info",
		&__info},
	{"--batch",
		&__batch},
	{"--diff",
		&__diff},
	{"--merge",
		&__merge},
	{"--export-env",
		&__exportEnv},
	{"--reset",
		&__reset},
	{"--detect",
		&__detect},
	{"add",
		&__add},
	{"fix",
		&__fix},
	{"remove",
		&__remove},
	{"search",
		&__search},
	{"show",
		&__show},
	{"switch",
		&__switch}
};

//原子函数(依赖命令函数的)
#include "atomfunc/guessCommand.h"
