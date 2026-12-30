bool saveConfig(const json& config) {
	string path=getConfigPath();
	if(path.empty()) {
		return 1;
	}
	ofstream fout(path);
	if(!fout.is_open()) {
		return 1;
	}
	fout<<config.dump(4);
	return 0;
}
