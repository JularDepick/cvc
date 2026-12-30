string getRoot() {
	HKEY hkey=nullptr;
	long code=RegOpenKeyExA(HKEY_LOCAL_MACHINE,_REGPATH_,0,KEY_READ,&hkey);
	if(!code) {
		string rootstr="";
		DWORD pathsize=2048;
		rootstr.resize(pathsize);
		long code1=RegQueryValueExA(hkey,"",NULL,NULL,(unsigned char*)(rootstr.data()),&pathsize);
		if(!code1) {
			rootstr.resize(strlen(rootstr.c_str()));
			RegCloseKey(hkey);
			return rootstr;
		}
		RegCloseKey(hkey);
	}
	return _0_;
}

