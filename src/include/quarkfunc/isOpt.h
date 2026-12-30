bool isOpt(string str) {
	if(str.size()<3) {
		return 0;
	}
	return (str[0]=='-' && str[1]=='-');
}
