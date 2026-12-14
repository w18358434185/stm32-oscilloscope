# Git + STM32CubeIDE + GitHub 手把手操作手册

> 面向零基础。每一步都写清楚：**做什么 → 敲什么/点哪里 → 看到什么算成功 → 错了怎么办**。
> 按顺序往下做，不要跳步。看不懂的名词先别管，照做一遍再回头看第 1 节。

## 0. 你的现状（已经帮你查过了）

| 项 | 状态 |
| --- | --- |
| Git | 已安装，`2.55.0.windows.3`，**不用下载** |
| 用户名 / 邮箱 | **还没配**，第 2 步做 |
| 默认分支 | **还没设**，第 3 步做（很重要，不做后面会报错） |
| 项目目录 | `G:/STM32_Oscilloscope` |
| `.gitignore` | 已配好，放在项目目录下，会自动生效，别删 |
| 仓库 | **还没建**，第 5 步做 |

**本文档的约定**：凡是要你在终端里敲的命令，都放在代码块里。敲完按 **回车（Enter）** 才会执行。命令里的引号要一起敲进去。

---

## 1. 先用大白话搞清楚三个东西

| 名字 | 是什么 | 打个比方 |
| --- | --- | --- |
| **STM32CubeIDE** | 你写代码、编译、烧程序的软件 | 你的书桌，活儿都在这干 |
| **Git** | 装在你电脑上的一个软件，负责给代码「存档」 | 书桌底下的档案柜，每存一次档就是一个版本 |
| **GitHub** | 一个网站，把档案柜复制到云上 | 银行保险箱，电脑丢了也不怕 |

**最容易搞混的一点**：Git 是**软件**，GitHub 是**网站**，两个不同的东西。Git 完全可以在没有 GitHub、没有网络的情况下用。

还有：CubeIDE 基于 Eclipse，**内置了 EGit 插件**，所以 Git 的按钮就在 IDE 菜单里。菜单和命令行是同一个 Git 的两种操作方式，效果完全一样。

### 三个区（记不住没关系，先有个印象）

```
你正在改的文件        选中准备存的改动        存好的历史版本
   【工作区】  --git add-->  【暂存区】  --git commit-->  【本地仓库 .git】
```

---

## 2. 第 0 步：打开终端

**做什么**：打开一个能敲命令的黑色窗口。

**怎么做**（三选一，推荐第一个）：

1. 按键盘上的 **Win 键**（Windows 图标那个），直接输入 `git bash`，看到 "Git Bash" 就按回车。
2. 或者：在任意文件夹里点鼠标右键 → 「Git Bash Here」。
3. 或者：VS Code 里按 `Ctrl + \``（键盘左上角 Esc 下面那个反引号键）。

**看到什么算成功**：出现一个窗口，里面有一行类似这样的文字，最后有个 `$` 符号：

```
wzw@DESKTOP MINGW64 ~
$
```

`~` 表示你现在在"用户主目录"，还没进项目目录，下一步就是进去。

> **出错了**：找不到 "Git Bash"？说明开始菜单没索引到，直接在文件管理器地址栏输入 `C:\Program Files\Git\git-bash.exe` 回车也能开。

---

## 3. 第 1 步：确认 Git 能用

**敲这个**（`$` 不用敲，只敲后面的部分）：

```bash
git --version
```

**看到什么算成功**：

```
git version 2.55.0.windows.3
```

有版本号就行，后面的小版本数字略有差异无所谓。

> **出错了**：提示 `'git' 不是内部或外部命令` → 说明终端开错了（用 cmd 开的），关掉重开 Git Bash。

---

## 4. 第 2 步：配置身份（一辈子只要做一次）

**为什么**：Git 每次存档都要写上"谁存的"。这只是个署名，**不需要注册任何账号**。

**敲这两行**，把引号里的内容换成你自己的（名字随意，邮箱填常用的就行；以后要用 GitHub 的话，建议和 GitHub 注册邮箱一致）：

```bash
git config --global user.name "你的名字"
git config --global user.email "你的邮箱@example.com"
```

**验证**（敲完不会有任何输出是正常的，用这行检查）：

```bash
git config --global user.name
git config --global user.email
```

**看到什么算成功**：分别打印出你刚才填的名字和邮箱。

> **注意**：邮箱可以用中文名/昵称，但**别写中文空格**。示例：`git config --global user.name "ZhangSan"`。

---

## 5. 第 3 步：设默认分支名为 main（只做一次，但很关键）

**为什么**：你的 Git 2.55 默认把第一个分支叫 `master`，而 GitHub 新建仓库默认叫 `main`。两边名字不一样，第一次推送会报 `src refspec main does not match any`。先统一成 `main`。

**敲**：

```bash
git config --global init.defaultBranch main
```

**验证**：

```bash
git config --global init.defaultBranch
```

**看到什么算成功**：输出 `main`。

---

## 6. 第 4 步：进入项目目录

**为什么**：Git 命令只在「仓库所在的那个文件夹」里有效。`cd` = change directory，就是"切换到某个文件夹"。

**敲**（注意引号要一起敲，路径里有中文和空格，必须加引号）：

```bash
cd "G:/STM32_Oscilloscope"
```

**验证**：

```bash
pwd
ls
```

**看到什么算成功**：`pwd` 打印出项目路径；`ls` 列出这些：

```
.gitignore   PROJECT.md   experiments/   notes/   docs/
```

> **出错了**：
> - `No such file or directory` → 路径敲错了，检查有没有漏引号、盘符是不是 `C:`、斜杠要用 `/` 不是 `\`。
> - 列出来的东西不对 → 说明进错文件夹了，重新敲一次 `cd`。

---

## 7. 第 5 步：建立本地仓库（git init）

**做什么**：把普通文件夹变成 Git 能管理的仓库，会生成一个隐藏的 `.git` 目录。

**敲**：

```bash
git init
```

**看到什么算成功**：

```
Initialized empty Git repository in G:/STM32_Oscilloscope/.git/
```

**验证**：

```bash
git status
```

应该看到类似：

```
On branch main

No commits yet

Untracked files:
  (use "git add <file>..." to include in what will be committed)
        .gitignore
        experiments/
        notes/
        docs/
        PROJECT.md

nothing added to commit but untracked files present (use "git add" to track)
```

**逐句读懂这段输出**（以后天天看）：
- `On branch main` → 当前分支叫 main（第 3 步生效了）
- `No commits yet` → 还没存过任何档
- `Untracked files` → 这些文件 Git 看见了但还没纳入管理
- `nothing added to commit` → 还没往暂存区放东西

> **出错了**：如果显示 `On branch master`，说明第 3 步没做或顺序不对。敲 `git branch -M main` 强制改名，再 `git status` 确认。

---

## 8. 第 6 步：第一次存档（add + commit）

### 8.1 把改动放进暂存区

**敲**：

```bash
git add .
```

> `.` 就是"当前目录下所有东西"。这一行**没有任何输出**，没输出就是成功。

**验证**：

```bash
git status
```

**看到什么算成功**：原来的红字 `Untracked files` 变成绿色的 `Changes to be committed`，下面列出 `new file: .gitignore`、`new file: PROJECT.md` 等。

> 为什么没看到 `Debug/`、`*.o`、`*.axf` 之类？因为 `.gitignore` 帮你挡掉了编译产物，这是正常的，也是我们要的。

### 8.2 正式存成一个版本

**敲**：

```bash
git commit -m "项目骨架：说明、笔记模板、资料索引、gitignore"
```

`-m` 后面引号里是**这次存档的说明**，写清楚"做了什么 + 结果"，以后靠它找版本。

**看到什么算成功**：

```
[main (root-commit) a1b2c3d] 项目骨架：说明、笔记模板、资料索引、gitignore
 5 files changed, 120 insertions(+)
 create mode 100644 .gitignore
 create mode 100644 PROJECT.md
 ...
```

`a1b2c3d` 是这次版本的编号（每次都不一样），记住这个概念就行。

**验证**：

```bash
git log --oneline
```

**看到什么算成功**：

```
a1b2c3d (HEAD -> main) 项目骨架：说明、笔记模板、资料索引、gitignore
```

> **出错了**：
> - `Author identity unknown` / `Please tell me who you are` → 回到第 2 步配身份。
> - `nothing to commit, working tree clean` → 说明没有改动可存，正常，不用管。
> - 提示 `LF will be replaced by CRLF` → Windows 换行符提示，**不是错误**，忽略。

---

## 9. 日常循环（以后每天就重复这四步）

改完代码（不管是在 CubeIDE 里改的，还是改了笔记），回来敲：

```bash
git status          # 1. 看看改了什么（随时可敲，最安全，不会改任何东西）
git add .           # 2. 把改动放进暂存区
git commit -m "跑通 ADC+DMA 双缓冲采集"   # 3. 存成一个版本
git log --oneline   # 4. 看看历史
```

**什么时候该 commit**：每跑通一个模块、每解决一个 bug、每天收工前。别攒一周才存一次，那样出问题没法定位。

**message 怎么写**：`修复 DMA 半传输中断里误用非 FromISR API`、`波形显示加了触发线` 这种，一眼知道干了什么。别写 `update`、`111`、`改了点东西`。

> 和PROJECT.md 第七节「踩坑记录」配合：Git 存代码快照，表格存根因和防复发规则，查问题时两边一起看。

---

## 10. 常用的查看与撤销

```bash
git diff                    看还没 add 的改动内容（按 q 退出）
git diff --staged            看已经 add 但还没 commit 的内容
git restore 文件名            撤销某个文件在工作区的改动（还没 add 时用）
git restore --staged 文件名   把文件从暂存区撤回来（add 错了时用）
git log --oneline            看所有版本的简表
git show 版本号              看某一次 commit 具体改了什么（版本号从 log 里复制前 7 位）
```

**例子**：改坏了 `notes/note_template.md`，想回到上次存档的样子：

```bash
git restore "notes/note_template.md"
```

> 想整体回到某个历史版本（进阶，先别急着用），随时问我，我陪你操作。

---

## 11. CubeIDE 里的图形界面怎么用（EGit）

命令行玩熟之后再来看这节。**菜单和命令行是同一个 Git**，你在命令行 commit 的东西，IDE 里立刻能看到。

### 11.1 先确认 Git 被 IDE 认出来

1. 打开 STM32CubeIDE
2. 菜单 `Window` → `Preferences`
3. 左侧树里展开 `Team` → `Git` → `Configuration`
4. 看 `user.name` / `user.email` 有没有值（第 2 步配过的话这里会自动显示）
5. 没有的话点 `Add Entry...`，Key 填 `user.name`，Value 填名字；再 Add 一次填 `user.email`
6. 点 `Apply and Close`

### 11.2 让工程被 Git 管理

- 如果你**已经按第 5 步 `git init` 过**：右键工程 → `Team` → `Share Project...` → 选 `Git` → 勾选已有仓库（或直接 `File → Import → Git → Projects from Git`）
- 如果**还没建仓库，想纯靠界面**：右键工程 → `Team` → `Share Project...` → 选 `Git` → 勾 `Use or create repository in parent folder of project` → 点 `Create Repository` → `Finish`

> 建议：还是用命令行 `git init`，界面这步容易把仓库建到 workspace 根上去（那是坑，见第 16 节）。

### 11.3 打开 Git Staging 视图（最常用的界面）

`Window` → `Show View` → `Other...` → 搜 `Git` → 选 `Git Staging` → `Open`。

界面分三块：
- **Unstaged Changes**：改了但没选的文件（对应工作区）
- **Staged Changes**：选中准备存的文件（对应暂存区）
- **Commit Message**：下面的输入框，写这次的说明

**操作顺序**：
1. 在 `Unstaged Changes` 里选文件 → 右键 `Add to Index`（或拖到 Staged Changes），等价于 `git add`
2. 在 `Commit Message` 里写说明
3. 点 **Commit**（只存本地）或 **Commit and Push**（存完顺便推到 GitHub）

### 11.4 菜单 ↔ 命令对照表

| 菜单 | 等价命令 |
| --- | --- |
| 右键工程 → `Team` → `Commit` | `git add .` + `git commit` |
| 右键工程 → `Team` → `Push to Upstream` / `Push...` | `git push` |
| 右键工程 → `Team` → `Pull` | `git pull` |
| 右键工程 → `Team` → `Show in History` | `git log` |
| `Git Staging` 视图 | `git status` |

> **我的建议**：头几次一定用命令行，坐实"三个区"的概念，再点按钮。界面会帮你跳过理解，出问题反而不知道卡在哪一环。

---

## 12. GitHub 部分：注册与建仓库

**先别急**：第 3～10 节本地 Git 玩一两天熟了再来这节。GitHub 不是必须的，只是备份和换电脑用。

### 12.1 注册账号

1. 浏览器打开 `https://github.com`
2. 点 `Sign up`，按提示填邮箱、密码、用户名
3. 邮箱验证一下
4. **记牢你的用户名**，后面命令里要用

### 12.2 建一个私有仓库

1. 登录后，点网页**右上角的 `+`** → `New repository`
2. 按下面填：

| 项 | 填什么 |
| --- | --- |
| Repository name | `stm32-oscilloscope`（或你喜欢的英文名，别用中文） |
| Description | 可不填 |
| **Private** | **一定选 Private**（教程配套代码有版权，别公开） |
| **Add a README file** | **不要勾** |
| **Add .gitignore** | **不要勾** |
| **Choose a license** | **不要勾** |

3. 点 `Create repository`

**看到什么算成功**：跳到一个 "Quick setup" 页面，上面有一串 `https://github.com/你的用户名/stm32-oscilloscope.git` 的地址，**把这个地址复制下来**，下一步要用。

> **为什么三个都不要勾**：勾了远程就先有了一次提交，你本地推上去会因为"两边历史不一致"被拒绝，白白多一个坑。

---

## 13. 把本地仓库推上 GitHub

### 13.1 关联远程

在项目目录的 Git Bash 里敲（把地址换成你刚复制的）：

```bash
git remote add origin https://github.com/你的用户名/stm32-oscilloscope.git
```

**这一行也没有输出**，用下面这行验证：

```bash
git remote -v
```

**看到什么算成功**：

```
origin  https://github.com/你的用户名/stm32-oscilloscope.git (fetch)
origin  https://github.com/你的用户名/stm32-oscilloscope.git (push)
```

### 13.2 推送

```bash
git push -u origin main
```

`-u` 是"记住这个对应关系"，以后直接敲 `git push` 就行。

**第一次会弹登录窗口**（Windows 上一般是 Git Credential Manager 或浏览器）：
- 选 "Sign in with your browser" / 用浏览器登录**最简单**，按提示点 Authorize 即可
- 如果是黑框里让输用户名密码：**用户名填 GitHub 用户名，密码不要填 GitHub 登录密码**，要填下面 13.3 生成的 Token

**看到什么算成功**：

```
Enumerating objects: 8, done.
Writing objects: 100% (8/8), done.
To https://github.com/你的用户名/stm32-oscilloscope.git
 * [new branch]      main -> main
Branch 'main' set up to track remote branch 'main' from 'origin'.
```

刷新 GitHub 网页，能看到你的文件列表，就彻底成了。

### 13.3 如果登录失败：生成 Personal Access Token（PAT）

GitHub 从 2021 年起**不接受账号密码推送**，必须用 Token 代替密码。

1. 打开 `https://github.com/settings/tokens`（或点头像 → `Settings` → 左侧最下 `Developer settings` → `Personal access tokens` → `Tokens (classic)`）
2. 点 `Generate new token` → `Generate new token (classic)`
3. 填：
   - **Note**：`stm32-oscilloscope`（备注，随便写）
   - **Expiration**：选 `90 days` 或 `No expiration`
   - **勾选 `repo`**（完整仓库读写权限，这一个就够了）
4. 拉到底点 `Generate token`
5. **立刻复制那串 `ghp_...` 开头的字符**，存到记事本或密码管理器。**离开这个页面就再也看不到了**，丢了只能重新生成
6. 重新敲 `git push -u origin main`，弹窗里：
   - Username：你的 GitHub 用户名
   - Password：**粘贴刚才那串 Token**（不是 GitHub 密码）
7. 想让电脑记住，不用每次输：

```bash
git config --global credential.helper manager
```

> **安全**：Token 等于密码，别贴到聊天里、别提交进仓库、别写进 `.md` 文件。

---

## 14. 有远程仓库之后的日常循环

```bash
git pull                                     # 1. 开工先拉（换电脑/多人时必做）
# 在 CubeIDE 里改代码、编译、验证
git status                                   # 2. 看改了什么
git add .                                    # 3. 放进暂存区
git commit -m "跑通触发逻辑"                   # 4. 存本地版本
git push                                     # 5. 推到 GitHub
```

一个人一台电脑时，`pull` 可以省略；但**push 之前先 pull** 是好习惯，能避免远程有改动被拒绝。

---

## 15. 换台电脑：把代码取回来

在**新电脑**上，先按第 2、3 步配好身份和默认分支，然后：

```bash
cd "你想放代码的文件夹"
git clone https://github.com/你的用户名/stm32-oscilloscope.git
```

会生成一个同名文件夹，里面就是完整代码和历史。之后在 CubeIDE 里用 `File → Import → General → Existing Projects into Workspace` 导入工程即可。

> 记得 `.ioc`、`.project`、`.cproject` 必须提交，否则导入时会报 `No project found`。这条已经记在PROJECT.md 第七节踩坑记录里了。

---

## 16. 常见报错对照表

| 报错 / 提示 | 原因 | 怎么修 |
| --- | --- | --- |
| `fatal: not a git repository` | 没进项目目录，或没 `git init` | 回第 4 步 `cd`，再 `git init` |
| `Author identity unknown` / `Please tell me who you are` | 没配身份 | 回第 2 步 |
| `error: src refspec main does not match any` | 本地分支叫 `master` | `git branch -M main`，再 push |
| `Authentication failed` | 密码填成了 GitHub 登录密码 | 用第 13.3 节的 PAT 当密码 |
| `! [rejected] ... (fetch first)` / `Updates were rejected because the remote contains work` | 建仓库时勾了 README | `git pull --rebase origin main` 后再 push；或删掉重建一个空仓库 |
| `Permission denied (publickey)` | 用了 SSH 地址（`git@github.com:...`）但没配密钥 | `git remote set-url origin https://github.com/你的用户名/仓库名.git` 改回 HTTPS |
| `warning: LF will be replaced by CRLF` | Windows 换行符提示 | **不是错误**，忽略 |
| `nothing to commit, working tree clean` | 没有改动 | 正常，不用管 |
| `No project found under ...` | `.project`/`.cproject` 没提交 | 检查 `.gitignore`，别忽略这两个文件 |
| `git status` 刷出上千行未跟踪文件 | `.gitignore` 没生效或放错位置 | 确认 `.gitignore` 在仓库根目录，文件名以点开头 |

### 几个必须记住的"别"

- **别把整个 workspace 当仓库**，仓库根目录应是**工程目录**（或这里的项目目录）
- **`.metadata/` 绝不提交**（IDE 全局状态，跨机器必打架）
- **别提交 `Debug/`、`Release/`、`*.axf`、`*.hex`**（编译产物，每次都变、体积大）
- **别把 PAT / 密码写进仓库**
- **教程配套代码别推到公开仓库**（选 Private）

---

## 17. 该提交什么 / 忽略什么（速查）

| 提交 ✅ | 忽略 ❌ |
| --- | --- |
| `.ioc`（CubeMX 配置） | `Debug/` `Release/` 编译输出 |
| `.project` `.cproject`（工程定义） | `.metadata/` |
| `*.ld` 链接脚本、`Core/` `Drivers/` 源码 | `*.o *.d *.elf *.map *.bin *.hex *.su` |
| PROJECT.md、docs/index.md、笔记 | `.settings/`、`*.launch`（个人配置） |
| `.gitignore` 本身 | `Thumbs.db`、`.DS_Store` |

---

## 18. 照着做一遍，检验你学会了

1. 打开 `notes/note_template.md`，随便加一行字，保存
2. `git status` → 应该看到它被标成 modified
3. `git diff` → 应该能看到你加的那一行（按 `q` 退出）
4. `git add .` → 再 `git status`，变成绿色
5. `git commit -m "练习：改一行笔记模板"`
6. `git log --oneline` → 应该有两个版本了
7. （已接 GitHub 的话）`git push` → 刷新网页看改动同步了没

**进阶变式**：故意改坏一个文件，用 `git restore` 撤回；再 `git add` 一个文件后用 `git restore --staged` 撤回来。体会"三个区"分别怎么退。

---

## 19. 命令速查表

```bash
git --version                  看版本
git config --global user.name "名字"      配身份（一次）
git config --global init.defaultBranch main  设默认分支（一次）
git init                       建仓库
git status                     看状态（最常用，最安全）
git add .                      放进暂存区
git commit -m "说明"            存版本
git log --oneline              看历史
git diff                       看未 add 的改动
git restore 文件                撤销工作区改动
git restore --staged 文件       从暂存区撤回
git remote add origin 地址       关联 GitHub
git remote -v                  看远程地址
git push -u origin main         首次推送
git push                       之后推送
git pull                       拉取远程改动
git clone 地址                  换电脑取回
```

---

**卡住了怎么办**：把**完整的报错输出**贴给 WorkBuddy，别只说"报错了"。同时告诉我你执行到本文档的第几步。
