bool colorPrint(string target,unsigned short color=0x0407,string then="",ostream& fout=cout) {
	//color: 高8位为高亮颜色,低8位为控制台原色(默认黑底白字,黑底红字)
	if(!fout.good()) {
		return 1;
	}
	if(target.size()==0) {
		return 1;
	}
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),color/256%256);
	fout<<target;
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),color%256);
	fout<<then;
	return 0;
}
