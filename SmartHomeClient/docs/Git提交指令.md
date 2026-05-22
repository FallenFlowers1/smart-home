# Git 提交到 Gitee 的常用指令

## 📝 基本提交流程

### 1️⃣ 查看当前状态
```bash
cd d:\SmartHome\smarthome
git status
```
*查看哪些文件被修改或新增*

---

### 2️⃣ 添加文件到暂存区

**添加所有修改的文件：**
```bash
git add .
```

**添加指定文件：**
```bash
git add 文件名
```

**示例：**
```bash
git add SmartHomeClient/MainWidget.cpp
git add SmartHomeClient/MainWidget.h
```

---

### 3️⃣ 提交到本地仓库
```bash
git commit -m "提交说明"
```

**常用提交说明示例：**
```bash
git commit -m "添加新功能"
git commit -m "修复登录界面bug"
git commit -m "更新设备管理模块"
git commit -m "优化界面样式"
git commit -m "添加网络请求功能"
```

---

### 4️⃣ 推送到 Gitee
```bash
git push origin main
```

---

## 🚀 快捷完整流程（一次性执行）

```bash
cd d:\SmartHome\smarthome
git add .
git commit -m "每日提交"
git push origin main
```

---

## 📋 其他常用命令

### 查看提交历史
```bash
git log
```

### 查看最近3条提交
```bash
git log -3
```

### 撤销未提交的修改
```bash
git restore 文件名
```

### 从暂存区移除文件（但保留修改）
```bash
git restore --staged 文件名
```

### 拉取远程最新代码
```bash
git pull origin main
```

### 查看分支
```bash
git branch
```

### 创建并切换到新分支
```bash
git checkout -b 新分支名
```

---

## ⚠️ 注意事项

1. **提交前先查看状态**：使用 `git status` 确认要提交的文件
2. **写清楚提交说明**：方便以后查找和回溯
3. **定期提交**：不要累积太多修改再提交
4. **提交前测试**：确保代码能正常运行
5. **不要提交敏感信息**：如密码、密钥等

---

## 🔧 遇到问题时的解决方案

### 推送被拒绝（远程有新提交）
```bash
# 先拉取远程代码
git pull origin main

# 如果有冲突，解决后再提交
git add .
git commit -m "解决冲突"
git push origin main
```

### 提交了错误的文件
```bash
# 撤销最后一次提交（但保留修改）
git reset --soft HEAD~1

# 重新添加正确的文件
git add 正确的文件
git commit -m "新的提交说明"
```

### 修改最后一次提交的说明
```bash
git commit --amend -m "新的提交说明"
```

---

## 📅 晚上提交模板

```bash
# 1. 进入项目目录
cd d:\SmartHome\smarthome

# 2. 查看修改了什么
git status

# 3. 添加所有修改
git add .

# 4. 提交（根据今天的工作内容修改说明）
git commit -m "2025-10-21 完成登录功能和设备列表显示"

# 5. 推送到 Gitee
git push origin main
```

---

## 💡 提交说明建议格式

```
✅ 功能开发：
   git commit -m "✨ 添加设备控制功能"

🐛 修复Bug：
   git commit -m "🐛 修复登录失败的问题"

🎨 界面优化：
   git commit -m "💄 优化主界面样式"

📝 文档更新：
   git commit -m "📝 更新README文档"

♻️ 代码重构：
   git commit -m "♻️ 重构网络请求模块"

⚡ 性能优化：
   git commit -m "⚡ 优化界面加载速度"
```

---

**快速链接：**
- Gitee 仓库地址：https://gitee.com/zhangjincan888/smarthome

**记住：先 add → 再 commit → 最后 push** 🎯

