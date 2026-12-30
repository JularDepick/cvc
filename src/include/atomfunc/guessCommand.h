string guessCommand() {
	string input=argv[1];
	//去除"--"前缀用于比较
	string strippedInput=input;
	if(strippedInput.size()>2 && strippedInput[0]=='-' && strippedInput[1]=='-') {
		strippedInput=strippedInput.substr(2);
	}
	double bestScore=0;
	string bestMatch="";
	for(const auto& af:fvec) {
		string strippedName=af.fname;
		if(strippedName.size()>2 && strippedName[0]=='-' && strippedName[1]=='-') {
			strippedName=strippedName.substr(2);
		}
		//比较原始输入与完整命令名
		double score1=getSimilarity(input,af.fname);
		//比较去除前缀后的输入与命令名
		double score2=getSimilarity(strippedInput,strippedName);
		//比较原始输入与去除前缀后的命令名
		double score3=getSimilarity(input,strippedName);
		double score=max({score1,score2,score3});
		if(score>bestScore) {
			bestScore=score;
			bestMatch=af.fname;
		}
	}
	if(bestScore>=0.4) {
		restext="你是不是想输入: "+bestMatch;
	}
	return _0_;
}
