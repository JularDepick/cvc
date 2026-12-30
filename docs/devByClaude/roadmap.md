# CVC 长期路线图

## 当前状态: v1.1.0 (23个命令)

---

## 阶段A: 核心增强 (v1.2.0)

### A1: 注册表搜索 ✓
- [x] 搜索Windows注册表中已安装的程序
- [x] 读取Uninstall键获取安装路径
- [x] 与PATH搜索结果合并去重
- [x] 过滤误匹配(NVIDIA/VS Code等)

### A2: 版本比较 ✓
- [x] `--compare [lang] [v1] [v2]` 比较两个版本
- [x] 语义化版本解析(X.Y.Z)
- [x] 显示配置状态

### A3: 历史记录 ✓
- [x] 记录每次switch操作到`_history`
- [x] `--history` 查看切换历史(倒序)
- [ ] `--undo` 撤销上次切换

### A4: 配置验证 ✓
- [x] `--validate` 验证所有配置路径
- [x] 标记无效/空路径
- [x] 统计有效/无效/空路径数量

---

## 阶段B: 自动化 (v1.3.0)

### B1: 目录自动切换 ✓
- [x] `--hook` 生成shell钩子脚本(bash/zsh/powershell/cmd)
- [x] 自动读取.cvcrc并切换版本

### B2: 批量操作 ✓
- [x] `--batch [file]` 从文件批量导入
- [x] `--reset` 重置所有cvc管理的环境变量
- [ ] `--sync` 同步配置到云端

### B3: 智能检测 ✓
- [x] `--detect` 检测当前目录的项目语言
- [x] 支持package.json/requirements.txt/pom.xml/go.mod/Cargo.toml等
- [ ] 自动建议使用哪个版本

---

## 阶段C: 生态扩展 (v2.0.0)

### C1: 插件系统
- 支持自定义语言定义
- 插件目录结构规范
- `--plugin add/remove/list`

### C2: 远程配置
- 配置文件存储到GitHub Gist
- `--push`/`--pull` 远程同步
- 团队共享配置

### C3: TUI界面
- 交互式终端UI
- 键盘导航选择版本
- 实时搜索过滤

### C4: Web管理
- 本地Web界面
- REST API
- 浏览器中管理配置

### 已额外实现
- [x] `--info` 版本详细信息
- [x] `--diff` 配置差异比较
- [x] `--merge` 配置合并
- [x] `--export-env` 环境变量导出

---

## 持续改进

### 代码质量
- [ ] 单元测试框架
- [ ] CI/CD集成
- [ ] 代码覆盖率
- [ ] 静态分析

### 文档
- [ ] 用户手册
- [ ] 开发者文档
- [ ] API文档
- [ ] 示例教程

### 国际化
- [ ] UItextdefine.h实现
- [ ] 中文/英文切换
- [ ] 多语言帮助文本
