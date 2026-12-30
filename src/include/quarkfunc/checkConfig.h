string checkConfig() {
	string path=getConfigPath();
	if(path.empty()) {
		return "未找到安装路径";
	}
	ifstream fin(path);
	if(!fin.is_open()) {
		return "配置文件不存在: "+path;
	}
	return "配置文件正常: "+path;
} 

