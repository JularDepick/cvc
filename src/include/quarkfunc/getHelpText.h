string getHelpText() {
	return R"(
Usage:
  cvc <command> [options]
Commands:
  --help                                    查看cvc帮助文档
  --version                                 查看cvc当前版本
  --root                                    查看cvc安装路径
  --support                                 查看cvc支持的编程语言
  --check                                   检查cvc注册表和配置文件
  --cfg                                     查看IDE配置文件(cvc_record.json)
  --edit                                    用默认程序打开配置文件
  --export [filepath]                       导出配置到文件(默认cvc_record_backup.json)
  --import [filepath]                       从文件导入配置
  --list                                    列出已配置的IDE记录
  --set-default [langname] [version]        设置语言的默认版本
  --init                                    创建项目级 .cvcrc 配置文件
  --local                                   显示 .cvcrc 中配置的项目版本
  --auto                                    自动搜索并添加已安装的IDE
  --clean                                   清理空路径的记录
  --which [langname] [version]              显示指定版本的路径
  --current                                 显示当前活跃版本
  --compare [lang] [v1] [v2]               比较两个版本
  --history                                 显示切换历史
  --validate                                验证所有配置路径
  --fix-all                                 自动修复空路径(搜索已安装IDE)
  --hook [shell]                            生成shell钩子脚本(bash/zsh/powershell)
  --info [langname] [version]               显示版本详细信息
  --batch [file]                            从文件批量导入记录
  --diff [file]                             比较当前配置与备份文件的差异
  --merge [file]                            合并外部配置到当前配置
  --export-env [shell]                      导出环境变量脚本(bash/powershell)
  --reset                                   重置所有cvc管理的环境变量
  --detect                                  检测当前目录的项目语言
  add [langname] [version] [path]           添加IDE记录(路径可选)
  fix [langname] [version] [key] [newvalue] 修改目标语言的IDE记录的值
  remove [langname] [version]               删除目标语言的IDE记录
  search --evar                             自动搜索本机已有的所有可能的IDE路径
  show [langname]                           查看目标语言的IDE记录
  show [langname] [version]                 查看目标版本语言的IDE记录
  switch [langname] [version]               切换到目标语言的IDE版本(请确保修改cvc_record.json)
  )";
}
