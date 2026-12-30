string logErr() {
	string root=getRoot();
	if(root.empty()) {
		return "";
	}
	string logPath=root+"\\cvc.log";
	ofstream fout(logPath,ios::app);
	if(!fout.is_open()) {
		return "";
	}
	time_t now=time(nullptr);
	char timeStr[64];
	strftime(timeStr,sizeof(timeStr),"%Y-%m-%d %H:%M:%S",localtime(&now));
	fout<<"["<<timeStr<<"] 错误码: "<<echocode<<" 描述: "<<echodesc<<endl;
	return "";
}
