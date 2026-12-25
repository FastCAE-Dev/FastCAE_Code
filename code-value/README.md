# Code Value · FastCAE 横梁设计与选型项目的 PR 审查工具

Code Value 用于审查 [FastCAE 横梁设计与选型系统](https://github.com/FastCAE-Dev/FastCAE_Code) 的 GitHub Pull Request。它读取 PR 信息、提交记录以及 .cpp、.h 和 .hpp 文件的差异，通过 ReAct Agent 核对代码上下文，生成本地 HTML 报告。组员可以在 GitHub PR 中共享审查摘要，并复核问题后提交修复。

## 安装和配置

1. 安装 Git 和 Python 3.10 或更高版本。将本工具检出到 FastCAE 项目根目录下的 code-value/，使上一级目录的 origin 指向待审查的 GitHub 仓库。
2. 在本工具目录运行下面的命令，将模型服务地址、模型名和 API 密钥填入本机 .env。接口地址通常以 /v1 结尾，填写服务商给出的根地址。
3. 若 GitHub REST 需要身份验证，在 .env 设置 GITHUB_TOKEN。将令牌限制在目标仓库，读取 PR 使用读取权限，发布摘要需要 Pull requests 读写权限。Git 拉取代码使用本机配置的 Git 凭据。

~~~powershell
python -m pip install -r requirements-github.txt
Copy-Item -LiteralPath .env.example -Destination .env
~~~

只在首次配置时复制 .env.example。使用模型时，变更范围内的文件名、差异和代码上下文会发送给配置的模型服务。团队应使用获准处理仓库代码的模型服务。

## 审查 PR

Windows 用户可以双击 [审查PR.cmd](审查PR.cmd)，输入 PR 编号。留空会选择编号最大的 PR，其中包括已合并和已关闭的记录。也可以在本工具目录执行以下命令。

~~~powershell
python review.py --list
python review.py --pr 5 --open --no-comment
python review.py --pr 5 --source api --no-ai
python review.py --pr 5 --max-calls 30 --no-comment
~~~

程序优先使用 GitHub REST，默认在 REST 无法读取时用 GitHub 的 PR 引用和合并记录获取数据。使用 --source api 可以强制取得 REST 元数据。Git 回退可能无法确认 PR 状态，或者无法完整还原某些合并方式下的比较基线。

报告位于本机的 reports/。每份报告按 PR 编号和提交号区分，包含代码差异与定位到变更行的意见。--no-ai 只生成差异概览。启用模型后的意见由组员结合代码和测试结果复核。

## 在 GitHub 共享摘要

在 .env 设置 GITHUB_COMMENT=1，或在执行完整审查时传入 --comment。工具在发布前再次核对 PR 提交和比较基线，再创建或更新当前凭据账号在该 PR 下的 Code Value 评论。审查未完成、结果过期或 GitHub 写入失败时，可在本机检查报告和评论预览。需要补发时双击 [补发PR评论.cmd](补发PR评论.cmd)，或运行下方命令。PR 有新提交时需要重新审查。

~~~powershell
python review.py --pr 5 --publish-only
~~~

## 开发和课设资料

运行 python -m unittest discover -s tests -v 执行本地测试。测试使用临时 Git 仓库、模拟的 GitHub 响应和本机测试服务。

- [工具架构](ARCHITECTURE.md)
- [软件需求与设计说明书的 LaTeX 源码](docs/01_软件需求与设计说明书/)
- .env 和 reports/ 仅用于本地运行，已加入 Git 忽略规则。
