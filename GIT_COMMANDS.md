# Git推送命令

由于PowerShell环境问题，请手动执行以下命令来推送代码到GitHub：

## 方法1：使用批处理脚本
直接运行 `push_to_github.bat` 文件

## 方法2：手动执行命令

```bash
# 1. 初始化git仓库
git init

# 2. 添加远程仓库
git remote add origin https://github.com/ZhangBoyanEvens/MAPP_Fall-Detection-Safety-Vest.git

# 3. 添加所有文件
git add .

# 4. 提交更改
git commit -m "Initial commit: Fall Detection Safety Vest system with ESP32 and STM32 modules"

# 5. 设置主分支并推送
git branch -M main
git push -u origin main
```

## 如果远程仓库已存在

如果远程仓库已经存在并且有内容，你可能需要先拉取：

```bash
git pull origin main --allow-unrelated-histories
```

然后再推送：

```bash
git push -u origin main
```

## 注意事项

- 确保你已经配置了git用户信息：
  ```bash
  git config --global user.name "Your Name"
  git config --global user.email "your.email@example.com"
  ```

- 如果使用HTTPS，GitHub可能会要求输入用户名和访问令牌（Personal Access Token）
- 如果使用SSH，确保你的SSH密钥已添加到GitHub账户

