string getConfigPath() {
	string root=getRoot();
	if(!root.empty()) {
		return root+"\\cvc_record.json";
	}
	//回退:使用可执行文件所在目录
	char exePath[MAX_PATH];
	GetModuleFileNameA(NULL,exePath,MAX_PATH);
	string exeDir=exePath;
	size_t lastSlash=exeDir.find_last_of("\\/");
	if(lastSlash!=string::npos) {
		exeDir=exeDir.substr(0,lastSlash);
	}
	return exeDir+"\\cvc_record.json";
}
