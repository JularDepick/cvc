using json=nlohmann::json;

json loadConfig() {
	string path=getConfigPath();
	if(path.empty()) {
		return json::object();
	}
	ifstream fin(path);
	if(!fin.is_open()) {
		return json::object();
	}
	json config;
	try {
		fin>>config;
	} catch(...) {
		return json::object();
	}
	return config;
}
