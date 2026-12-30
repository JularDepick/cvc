bool checkReg() {
	HKEY hkey=nullptr;
	long code=RegOpenKeyExA(HKEY_LOCAL_MACHINE,_REGPATH_,0,KEY_READ,&hkey);
	if(!code) {
		RegCloseKey(hkey);
		return 1;
	}
	return 0;
}
